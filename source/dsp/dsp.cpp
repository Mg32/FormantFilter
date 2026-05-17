#include "dsp.h"

#include <algorithm>
#include <cmath>

namespace AudioPlugin {
namespace {
constexpr double kFormantOutputAmp = 3.0;

std::array<double, kNoiseBandCount>
calculateNoiseBandCenters(double crossoverFrequency, double sampleRate) {
  std::array<double, kNoiseBandCount> centers{};
  const auto nyquist = std::max(1000.0, sampleRate * 0.5);
  const auto low = std::clamp(crossoverFrequency * 1.15, 80.0, nyquist * 0.7);
  const auto high = std::max(low * 1.05, nyquist * 0.88);
  const auto logLow = std::log(low);
  const auto logHigh = std::log(high);

  for (size_t i = 0; i < centers.size(); ++i) {
    const auto t = centers.size() == 1
                       ? 0.0
                       : static_cast<double>(i) / (centers.size() - 1);
    centers[i] = std::exp(logLow + t * (logHigh - logLow));
  }
  return centers;
}
} // namespace

void DSP::Biquad::reset() {
  z1 = 0.0;
  z2 = 0.0;
}

double DSP::Biquad::process(double input) {
  const auto output = b0 * input + z1;
  z1 = b1 * input - a1 * output + z2;
  z2 = b2 * input - a2 * output;
  return output;
}

void DSP::Biquad::set(const BiquadCoefficients &coefficients) {
  b0 = coefficients.b0;
  b1 = coefficients.b1;
  b2 = coefficients.b2;
  a1 = coefficients.a1;
  a2 = coefficients.a2;
}

void DSP::setup(double newSampleRate, int32_t channelCount) {
  sampleRate = std::max(newSampleRate, 1000.0);
  channels.resize(static_cast<size_t>(std::max(channelCount, int32_t{1})));
  for (size_t i = 0; i < channels.size(); ++i)
    channels[i].noiseState = static_cast<uint32_t>(0x1234abcdU + i * 7919U);
  reset();
  updateCoefficients();
}

void DSP::reset() {
  for (auto &channel : channels) {
    for (auto &formant : channel.formants)
      formant.reset();
    channel.notch.reset();
    channel.crossoverLowpass.reset();
    for (auto &band : channel.noiseAnalysisBands)
      band.reset();
    for (auto &band : channel.noiseSynthesisBands)
      band.reset();
    channel.noiseEnvelopes.fill(0.0);
  }
}

void DSP::updateParameters(const FormantParameters &newParameters) {
  parameters = newParameters;
  updateCoefficients();
}

void DSP::updateCoefficients() {
  frequencies = calculateFormantFrequencies(parameters, sampleRate);

  for (auto &channel : channels) {
    for (size_t i = 0; i < channel.formants.size(); ++i) {
      const auto type =
          i == 0 ? BiquadFilterType::Lowpass : BiquadFilterType::Bandpass;
      channel.formants[i].set(makeBiquadCoefficients(
          type, frequencies[i], calculateFormantQ(frequencies[i], parameters),
          sampleRate));
    }
    channel.notch.set(
        makeBiquadCoefficients(BiquadFilterType::Notch,
                               calculateNotchFrequency(parameters, sampleRate),
                               kModelNotchQ, sampleRate));
    channel.crossoverLowpass.set(
        makeBiquadCoefficients(BiquadFilterType::Lowpass,
                               parameters.noiseCrossover, 0.707, sampleRate));
    const auto bandCenters =
        calculateNoiseBandCenters(parameters.noiseCrossover, sampleRate);
    for (size_t i = 0; i < bandCenters.size(); ++i) {
      const auto coefficients = makeBiquadCoefficients(
          BiquadFilterType::Bandpass, bandCenters[i], 1.2, sampleRate);
      channel.noiseAnalysisBands[i].set(coefficients);
      channel.noiseSynthesisBands[i].set(coefficients);
    }
  }
}

double DSP::nextNoise(ChannelState &channel) {
  channel.noiseState =
      channel.noiseState * uint32_t{1664525} + uint32_t{1013904223};
  const auto normalized =
      static_cast<double>(channel.noiseState) / 4294967295.0;
  return normalized * 2.0 - 1.0;
}

double DSP::processNoiseCrossover(double input, ChannelState &channel) {
  const auto amount = std::clamp(parameters.noiseAmount, 0.0, 1.0);
  const auto low = channel.crossoverLowpass.process(input);
  if (amount <= 0.0)
    return input;

  const auto high = input - low;
  const auto noise = processSpectralNoise(high, channel);
  return low + high * (1.0 - amount) + noise * amount;
}

void DSP::processStereoNoiseCrossover(double leftInput, double rightInput,
                                      double &leftOutput, double &rightOutput) {
  if (channels.size() < 2) {
    leftOutput = leftInput;
    rightOutput = rightInput;
    return;
  }

  const auto amount = std::clamp(parameters.noiseAmount, 0.0, 1.0);
  const auto leftLow = channels[0].crossoverLowpass.process(leftInput);
  const auto rightLow = channels[1].crossoverLowpass.process(rightInput);
  if (amount <= 0.0) {
    leftOutput = leftInput;
    rightOutput = rightInput;
    return;
  }

  const auto leftHigh = leftInput - leftLow;
  const auto rightHigh = rightInput - rightLow;
  const auto midHigh = (leftHigh + rightHigh) * 0.5;
  const auto sideHigh = (leftHigh - rightHigh) * 0.5;

  const auto midNoise = processSpectralNoise(midHigh, channels[0]);
  const auto sideNoise = processSpectralNoise(sideHigh, channels[1]);
  const auto leftNoise = midNoise + sideNoise;
  const auto rightNoise = midNoise - sideNoise;

  leftOutput = leftLow + leftHigh * (1.0 - amount) + leftNoise * amount;
  rightOutput = rightLow + rightHigh * (1.0 - amount) + rightNoise * amount;
}

double DSP::processFormants(double input, ChannelState &channel) {
  double output = 0.0;
  for (size_t i = 0; i < channel.formants.size(); ++i) {
    const auto sign = (i % 2 == 1) ? -1.0 : 1.0;
    output += sign * channel.formants[i].process(input);
  }

  output = channel.notch.process(output);
  output *= kFormantOutputAmp;
  return output;
}

double DSP::processSpectralNoise(double input, ChannelState &channel) {
  const auto attack = std::exp(-1.0 / (std::max(sampleRate, 1000.0) * 0.004));
  const auto release = std::exp(-1.0 / (std::max(sampleRate, 1000.0) * 0.050));
  constexpr auto uniformNoiseRmsCompensation = 1.7320508075688772;
  double output = 0.0;

  for (size_t i = 0; i < kNoiseBandCount; ++i) {
    const auto bandInput = channel.noiseAnalysisBands[i].process(input);
    const auto target = std::abs(bandInput);
    const auto coeff = target > channel.noiseEnvelopes[i] ? attack : release;
    channel.noiseEnvelopes[i] =
        coeff * channel.noiseEnvelopes[i] + (1.0 - coeff) * target;

    const auto rawNoise = nextNoise(channel) * uniformNoiseRmsCompensation;
    const auto bandNoise = channel.noiseSynthesisBands[i].process(rawNoise);
    output += bandNoise * channel.noiseEnvelopes[i];
  }

  return output;
}

float DSP::processSample(float input, int32_t channelIndex) {
  if (channels.empty())
    return input;

  auto &channel = channels[static_cast<size_t>(channelIndex) % channels.size()];
  const auto source = processNoiseCrossover(input, channel);
  const auto output = processFormants(source, channel);

  return static_cast<float>(output);
}

void DSP::processStereoSample(float leftInput, float rightInput,
                              float &leftOutput, float &rightOutput) {
  if (channels.size() < 2) {
    leftOutput = processSample(leftInput, 0);
    rightOutput = processSample(rightInput, 1);
    return;
  }

  double leftSource = 0.0;
  double rightSource = 0.0;
  processStereoNoiseCrossover(leftInput, rightInput, leftSource, rightSource);
  leftOutput = static_cast<float>(processFormants(leftSource, channels[0]));
  rightOutput = static_cast<float>(processFormants(rightSource, channels[1]));
}

} // namespace AudioPlugin
