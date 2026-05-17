#pragma once

#include "formant_model.h"
#include "parameters.h"

#include <array>
#include <cstdint>
#include <vector>

namespace AudioPlugin {

constexpr size_t kNoiseBandCount = 6;

class DSP {
public:
  void setup(double newSampleRate, int32_t channelCount);
  void reset();
  void updateParameters(const FormantParameters &newParameters);
  float processSample(float input, int32_t channelIndex);
  void processStereoSample(float leftInput, float rightInput, float &leftOutput,
                           float &rightOutput);

private:
  struct Biquad {
    double b0 = 1.0;
    double b1 = 0.0;
    double b2 = 0.0;
    double a1 = 0.0;
    double a2 = 0.0;
    double z1 = 0.0;
    double z2 = 0.0;

    void reset();
    double process(double input);
    void set(const BiquadCoefficients &coefficients);
  };

  struct ChannelState {
    std::array<Biquad, 10> formants;
    Biquad notch;
    Biquad crossoverLowpass;
    std::array<Biquad, kNoiseBandCount> noiseAnalysisBands;
    std::array<Biquad, kNoiseBandCount> noiseSynthesisBands;
    std::array<double, kNoiseBandCount> noiseEnvelopes{};
    uint32_t noiseState = 1;
  };

  void updateCoefficients();
  double processNoiseCrossover(double input, ChannelState &channel);
  void processStereoNoiseCrossover(double leftInput, double rightInput,
                                   double &leftOutput, double &rightOutput);
  double processFormants(double input, ChannelState &channel);
  double processSpectralNoise(double input, ChannelState &channel);
  double nextNoise(ChannelState &channel);

  double sampleRate = 44100.0;
  FormantParameters parameters;
  std::array<double, 10> frequencies{};
  std::vector<ChannelState> channels;
};

} // namespace AudioPlugin
