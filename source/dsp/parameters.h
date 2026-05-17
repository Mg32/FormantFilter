#pragma once

#include "pluginterfaces/vst/vsttypes.h"

#include <algorithm>
#include <array>

namespace AudioPlugin {

enum ParamID : Steinberg::Vst::ParamID {
  kParamVocalTractLength = 0,
  kParamF1Shift,
  kParamF2Shift,
  kParamF3Shift,
  kParamF4Shift,
  kParamNotchShift,
  kParamNoiseCrossover,
  kParamNoiseAmount,
  kParamBWPeakFreq,
  kParamBWBroadFreq,
  kParamBWMin,
  kParamCount
};

struct ParameterSpec {
  Steinberg::Vst::ParamID id;
  const Steinberg::tchar *title;
  const Steinberg::tchar *units;
  double minPlain;
  double maxPlain;
  double defaultPlain;
};

inline const std::array<ParameterSpec, kParamCount> &parameterSpecs() {
  static const std::array<ParameterSpec, kParamCount> specs = {{
      {kParamVocalTractLength, STR16("Vocal Tract Length"), STR16("m"), 0.08,
       0.30, 0.17},
      {kParamF1Shift, STR16("F1 Shift"), STR16("x"), 0.4, 2.5, 1.0},
      {kParamF2Shift, STR16("F2 Shift"), STR16("x"), 0.4, 2.5, 1.0},
      {kParamF3Shift, STR16("F3 Shift"), STR16("x"), 0.4, 2.5, 1.0},
      {kParamF4Shift, STR16("F4 Shift"), STR16("x"), 0.4, 2.5, 1.0},
      {kParamNotchShift, STR16("Notch Shift"), STR16("x"), 4.0, 8.0, 6.0},
      {kParamNoiseCrossover, STR16("Noise Crossover"), STR16("Hz"), 1000.0,
       12000.0, 4500.0},
      {kParamNoiseAmount, STR16("Noise Amount"), STR16(""), 0.0, 1.0, 0.08},
      {kParamBWMin, STR16("BW Min"), STR16("Hz"), 10.0, 200.0, 50.0},
      {kParamBWPeakFreq, STR16("BW Peak Freq"), STR16("Hz"), 100.0, 8000.0,
       2000.0},
      {kParamBWBroadFreq, STR16("BW Broad Freq"), STR16("Hz"), 10000.0, 80000.0,
       40000.0},
  }};
  return specs;
}

inline const ParameterSpec &parameterSpec(Steinberg::Vst::ParamID id) {
  const auto &specs = parameterSpecs();
  const auto it =
      std::find_if(specs.begin(), specs.end(),
                   [id](const ParameterSpec &spec) { return spec.id == id; });
  return it != specs.end() ? *it : specs.front();
}

inline double normalizeParameter(Steinberg::Vst::ParamID id, double plain) {
  const auto &spec = parameterSpec(id);
  const auto clamped = std::clamp(plain, spec.minPlain, spec.maxPlain);
  return (clamped - spec.minPlain) / (spec.maxPlain - spec.minPlain);
}

inline double denormalizeParameter(Steinberg::Vst::ParamID id, double value) {
  const auto &spec = parameterSpec(id);
  const auto clamped = std::clamp(value, 0.0, 1.0);
  return spec.minPlain + clamped * (spec.maxPlain - spec.minPlain);
}

struct FormantParameters {
  double vocalTractLength = parameterSpec(kParamVocalTractLength).defaultPlain;
  double f1Shift = parameterSpec(kParamF1Shift).defaultPlain;
  double f2Shift = parameterSpec(kParamF2Shift).defaultPlain;
  double f3Shift = parameterSpec(kParamF3Shift).defaultPlain;
  double f4Shift = parameterSpec(kParamF4Shift).defaultPlain;
  double qPeakFreq = parameterSpec(kParamBWPeakFreq).defaultPlain;
  double qBroadFreq = parameterSpec(kParamBWBroadFreq).defaultPlain;
  double bwMin = parameterSpec(kParamBWMin).defaultPlain;
  double notchShift = parameterSpec(kParamNotchShift).defaultPlain;
  double noiseCrossover = parameterSpec(kParamNoiseCrossover).defaultPlain;
  double noiseAmount = parameterSpec(kParamNoiseAmount).defaultPlain;
};

inline double &plainParameterRef(FormantParameters &params,
                                 Steinberg::Vst::ParamID id) {
  switch (id) {
  case kParamVocalTractLength:
    return params.vocalTractLength;
  case kParamF1Shift:
    return params.f1Shift;
  case kParamF2Shift:
    return params.f2Shift;
  case kParamF3Shift:
    return params.f3Shift;
  case kParamF4Shift:
    return params.f4Shift;
  case kParamBWPeakFreq:
    return params.qPeakFreq;
  case kParamBWBroadFreq:
    return params.qBroadFreq;
  case kParamBWMin:
    return params.bwMin;
  case kParamNotchShift:
    return params.notchShift;
  case kParamNoiseCrossover:
    return params.noiseCrossover;
  case kParamNoiseAmount:
    return params.noiseAmount;
  default:
    return params.vocalTractLength;
  }
}

inline void setPlainParameter(FormantParameters &params,
                              Steinberg::Vst::ParamID id, double plain) {
  plainParameterRef(params, id) =
      std::clamp(plain, parameterSpec(id).minPlain, parameterSpec(id).maxPlain);
}

inline void setNormalizedParameter(FormantParameters &params,
                                   Steinberg::Vst::ParamID id,
                                   double normalized) {
  setPlainParameter(params, id, denormalizeParameter(id, normalized));
}
} // namespace AudioPlugin
