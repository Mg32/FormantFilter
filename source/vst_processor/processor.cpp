#include "processor.h"
#include "../cids.h"

#include "../dsp/parameters.h"

#include "base/source/fstreamer.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

#include <algorithm>
#include <cstring>

using namespace Steinberg;

namespace AudioPlugin {
//------------------------------------------------------------------------
// FormantFilterProcessor
//------------------------------------------------------------------------
FormantFilterProcessor::FormantFilterProcessor() {
  //--- set the wanted controller for our processor
  setControllerClass(kFormantFilterControllerUID);
}

//------------------------------------------------------------------------
FormantFilterProcessor::~FormantFilterProcessor() {}

//------------------------------------------------------------------------
tresult PLUGIN_API FormantFilterProcessor::initialize(FUnknown *context) {
  // Here the Plug-in will be instantiated

  //---always initialize the parent-------
  tresult result = AudioEffect::initialize(context);
  // if everything Ok, continue
  if (result != kResultOk) {
    return result;
  }

  //--- create Audio IO ------
  addAudioInput(STR16("Stereo In"), Steinberg::Vst::SpeakerArr::kStereo);
  addAudioOutput(STR16("Stereo Out"), Steinberg::Vst::SpeakerArr::kStereo);

  /* If you don't need an event bus, you can remove the next line */
  addEventInput(STR16("Event In"), 1);

  return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API FormantFilterProcessor::terminate() {
  // Here the Plug-in will be de-instantiated, last possibility to remove some
  // memory!

  //---do not forget to call parent ------
  return AudioEffect::terminate();
}

//------------------------------------------------------------------------
tresult PLUGIN_API FormantFilterProcessor::setActive(TBool state) {
  //--- called when the Plug-in is enable/disable (On/Off) -----
  if (state)
    dsp.reset();
  return AudioEffect::setActive(state);
}

//------------------------------------------------------------------------
tresult PLUGIN_API FormantFilterProcessor::process(Vst::ProcessData &data) {
  //--- First : Read inputs parameter changes-----------

  if (data.inputParameterChanges) {
    const int32 numParamsChanged =
        data.inputParameterChanges->getParameterCount();
    for (int32 index = 0; index < numParamsChanged; index++) {
      if (auto *paramQueue =
              data.inputParameterChanges->getParameterData(index)) {
        Vst::ParamValue value = 0.0;
        int32 sampleOffset = 0;
        const int32 numPoints = paramQueue->getPointCount();
        bool hasValue = false;
        for (int32 point = 0; point < numPoints; ++point) {
          if (paramQueue->getPoint(point, sampleOffset, value) == kResultTrue) {
            hasValue = true;
          }
        }
        if (hasValue)
          setNormalizedParameter(params, paramQueue->getParameterId(), value);
      }
    }
    dsp.updateParameters(params);
  }

  if (data.numSamples > 0) {
    int32 minBus = std::min(data.numInputs, data.numOutputs);
    for (int32 i = 0; i < minBus; i++) {
      int32 minChan =
          std::min(data.inputs[i].numChannels, data.outputs[i].numChannels);
      data.outputs[i].silenceFlags = 0;
      int32 c = 0;
      if (minChan >= 2) {
        const auto *leftInput = data.inputs[i].channelBuffers32[0];
        const auto *rightInput = data.inputs[i].channelBuffers32[1];
        auto *leftOutput = data.outputs[i].channelBuffers32[0];
        auto *rightOutput = data.outputs[i].channelBuffers32[1];
        if (leftInput && rightInput && leftOutput && rightOutput) {
          for (int32 sample = 0; sample < data.numSamples; ++sample) {
            dsp.processStereoSample(leftInput[sample], rightInput[sample],
                                    leftOutput[sample], rightOutput[sample]);
          }
          c = 2;
        }
      }

      for (; c < minChan; c++) {
        const auto *input = data.inputs[i].channelBuffers32[c];
        auto *output = data.outputs[i].channelBuffers32[c];
        if (!input || !output)
          continue;
        for (int32 sample = 0; sample < data.numSamples; ++sample)
          output[sample] = dsp.processSample(input[sample], c);
      }

      for (int32 c = 0; c < minChan; c++) {
        const auto *output = data.outputs[i].channelBuffers32[c];
        if (!output)
          continue;
        bool silent = true;
        for (int32 sample = 0; sample < data.numSamples; ++sample) {
          if (output[sample] != 0.0f) {
            silent = false;
            break;
          }
        }
        if (silent)
          data.outputs[i].silenceFlags |= ((uint64)1 << c);
      }

      // clear the remaining output buffers
      for (int32 c = minChan; c < data.outputs[i].numChannels; c++) {
        // clear output buffers
        memset(data.outputs[i].channelBuffers32[c], 0,
               data.numSamples * sizeof(Vst::Sample32));

        // inform the host that this channel is silent
        data.outputs[i].silenceFlags |= ((uint64)1 << c);
      }
    }
    // clear the remaining output buffers
    for (int32 i = minBus; i < data.numOutputs; i++) {
      // clear output buffers
      for (int32 c = 0; c < data.outputs[i].numChannels; c++) {
        memset(data.outputs[i].channelBuffers32[c], 0,
               data.numSamples * sizeof(Vst::Sample32));
      }
      // inform the host that this bus is silent
      data.outputs[i].silenceFlags =
          ((uint64)1 << data.outputs[i].numChannels) - 1;
    }
  }

  return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API
FormantFilterProcessor::setupProcessing(Vst::ProcessSetup &newSetup) {
  //--- called before any processing ----
  const auto result = AudioEffect::setupProcessing(newSetup);
  if (result == kResultOk)
    dsp.setup(newSetup.sampleRate, 2);
  return result;
}

//------------------------------------------------------------------------
tresult PLUGIN_API
FormantFilterProcessor::canProcessSampleSize(int32 symbolicSampleSize) {
  // by default kSample32 is supported
  if (symbolicSampleSize == Vst::kSample32)
    return kResultTrue;

  // disable the following comment if your processing support kSample64
  /* if (symbolicSampleSize == Vst::kSample64)
          return kResultTrue; */

  return kResultFalse;
}

//------------------------------------------------------------------------
tresult PLUGIN_API FormantFilterProcessor::setState(IBStream *state) {
  // called when we load a preset, the model has to be reloaded
  if (!state)
    return kResultFalse;

  IBStreamer streamer(state, kLittleEndian);
  for (const auto &spec : parameterSpecs()) {
    double value = spec.defaultPlain;
    if (!streamer.readDouble(value))
      return kResultFalse;
    setPlainParameter(params, spec.id, value);
  }
  dsp.updateParameters(params);

  return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API FormantFilterProcessor::getState(IBStream *state) {
  // here we need to save the model
  if (!state)
    return kResultFalse;

  IBStreamer streamer(state, kLittleEndian);
  for (const auto &spec : parameterSpecs()) {
    if (!streamer.writeDouble(plainParameterRef(params, spec.id)))
      return kResultFalse;
  }

  return kResultOk;
}

//------------------------------------------------------------------------
} // namespace AudioPlugin
