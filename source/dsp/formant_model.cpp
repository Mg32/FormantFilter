#include "formant_model.h"

#include <algorithm>
#include <cmath>

namespace AudioPlugin {
namespace {
constexpr double kPi = 3.1415926535897932384626433832795;
constexpr double kSpeedOfSound = 340.0;
constexpr double kMinVocalTractLength = 0.08;
constexpr double kMaxVocalTractLength = 0.30;
} // namespace

std::array<double, 10>
calculateFormantFrequencies(const FormantParameters &params,
                            double sampleRate) {
  std::array<double, 10> frequencies{};
  const auto length = std::clamp(params.vocalTractLength, kMinVocalTractLength,
                                 kMaxVocalTractLength);
  const auto minFreq = 20.0;
  const auto maxFreq = std::max(minFreq, sampleRate * 0.49);

  for (size_t i = 0; i < frequencies.size(); ++i) {
    auto frequency =
        (static_cast<double>(2 * i + 1) * kSpeedOfSound) / (4.0 * length);
    if (i == 0)
      frequency *= params.f1Shift;
    else if (i == 1)
      frequency *= params.f2Shift;
    else if (i == 2)
      frequency *= params.f3Shift;
    else if (i == 3)
      frequency *= params.f4Shift;
    frequencies[i] = std::clamp(frequency, minFreq, maxFreq);
  }
  return frequencies;
}

double calculateFormantQ(double frequency, const FormantParameters &params) {
  const auto denominator = std::max(params.qBroadFreq, 1.0);
  const auto distance = frequency - params.qPeakFreq;
  const auto bandwidth = params.bwMin + distance * distance / denominator;
  const auto q = frequency / std::max(bandwidth, 1.0);
  return std::clamp(q, 0.1, 64.0);
}

BiquadCoefficients makeBiquadCoefficients(BiquadFilterType type,
                                          double frequency, double q,
                                          double sampleRate) {
  const auto safeSampleRate = std::max(sampleRate, 1000.0);
  const auto freq = std::clamp(frequency, 20.0, safeSampleRate * 0.49);
  const auto safeQ = std::max(q, 0.1);
  const auto invQ = 1.0 / safeQ;
  const auto omega = 2.0 * kPi * freq / safeSampleRate;
  const auto sinOmega = std::sin(omega);
  const auto cosOmega = std::cos(omega);
  const auto alpha = sinOmega * 0.5 * invQ;

  double rawB0 = 1.0;
  double rawB1 = 0.0;
  double rawB2 = 0.0;
  const double rawA0 = 1.0 + alpha;
  const double rawA1 = -2.0 * cosOmega;
  const double rawA2 = 1.0 - alpha;

  switch (type) {
  case BiquadFilterType::Lowpass:
    rawB0 = (1.0 - cosOmega) * invQ * 0.5;
    rawB1 = (1.0 - cosOmega) * invQ;
    rawB2 = (1.0 - cosOmega) * invQ * 0.5;
    break;
  case BiquadFilterType::Bandpass:
    rawB0 = alpha;
    rawB1 = 0.0;
    rawB2 = -alpha;
    break;
  case BiquadFilterType::Notch:
    rawB0 = 1.0;
    rawB1 = -2.0 * cosOmega;
    rawB2 = 1.0;
    break;
  }

  return {rawB0 / rawA0, rawB1 / rawA0, rawB2 / rawA0, rawA1 / rawA0,
          rawA2 / rawA0};
}

std::complex<double> evaluateBiquadResponse(const BiquadCoefficients &biquad,
                                            double frequency,
                                            double sampleRate) {
  const std::complex<double> j(0.0, 1.0);
  const auto omega = 2.0 * kPi * frequency / sampleRate;
  const auto z1 = std::exp(-j * omega);
  const auto z2 = std::exp(-j * omega * 2.0);
  return (biquad.b0 + biquad.b1 * z1 + biquad.b2 * z2) /
         (1.0 + biquad.a1 * z1 + biquad.a2 * z2);
}

double calculateNotchFrequency(const FormantParameters &params,
                               double sampleRate) {
  const auto length = std::clamp(params.vocalTractLength, kMinVocalTractLength,
                                 kMaxVocalTractLength);
  const auto uniformTubeF1 = kSpeedOfSound / (4.0 * length);
  const auto scale = 2 * params.notchShift - 1;
  const auto minFreq = 20.0;
  const auto maxFreq = std::max(minFreq, sampleRate * 0.49);
  return std::clamp(uniformTubeF1 * scale, minFreq, maxFreq);
}

std::complex<double> calculateSpectrumResponse(const FormantParameters &params,
                                               double frequency,
                                               double sampleRate) {
  const auto frequencies = calculateFormantFrequencies(params, sampleRate);
  std::complex<double> response(0.0, 0.0);

  for (size_t i = 0; i < frequencies.size(); ++i) {
    const auto type =
        i == 0 ? BiquadFilterType::Lowpass : BiquadFilterType::Bandpass;
    const auto coeffs = makeBiquadCoefficients(
        type, frequencies[i], calculateFormantQ(frequencies[i], params),
        sampleRate);
    const auto sign = (i % 2 == 1) ? -1.0 : 1.0;
    response += sign * evaluateBiquadResponse(coeffs, frequency, sampleRate);
  }

  const auto notch = makeBiquadCoefficients(
      BiquadFilterType::Notch, calculateNotchFrequency(params, sampleRate),
      kModelNotchQ, sampleRate);
  return response * evaluateBiquadResponse(notch, frequency, sampleRate);
}

double calculateSpectrumDb(const FormantParameters &params, double frequency,
                           double sampleRate) {
  const auto response =
      calculateSpectrumResponse(params, frequency, sampleRate);
  const auto magnitude = std::max(std::abs(response), 1.0e-6);
  return 20.0 * std::log10(magnitude);
}

} // namespace AudioPlugin
