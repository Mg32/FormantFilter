#pragma once

#include "parameters.h"

#include <array>
#include <complex>

namespace AudioPlugin {

constexpr double kModelSampleRateForDisplay = 44100.0;
constexpr double kModelNotchQ = 8.0;

enum class BiquadFilterType { Lowpass, Bandpass, Notch };

struct BiquadCoefficients {
  double b0 = 1.0;
  double b1 = 0.0;
  double b2 = 0.0;
  double a1 = 0.0;
  double a2 = 0.0;
};

std::array<double, 10>
calculateFormantFrequencies(const FormantParameters &params, double sampleRate);
double calculateFormantQ(double frequency, const FormantParameters &params);
BiquadCoefficients makeBiquadCoefficients(BiquadFilterType type,
                                          double frequency, double q,
                                          double sampleRate);
std::complex<double> evaluateBiquadResponse(const BiquadCoefficients &biquad,
                                            double frequency,
                                            double sampleRate);
double calculateNotchFrequency(const FormantParameters &params,
                               double sampleRate);
std::complex<double> calculateSpectrumResponse(const FormantParameters &params,
                                               double frequency,
                                               double sampleRate);
double calculateSpectrumDb(const FormantParameters &params, double frequency,
                           double sampleRate);

} // namespace AudioPlugin
