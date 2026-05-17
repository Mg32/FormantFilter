#include "controller.h"
#include "../cids.h"

#include "../dsp/parameters.h"
#include "../gui/formant_views.h"

#include "vstgui/plugin-bindings/vst3editor.h"
#include "vstgui/uidescription/uiattributes.h"
#include "vstgui/uidescription/uidescription.h"

#include "base/source/fstreamer.h"
#include "public.sdk/source/vst/vstparameters.h"

#include <algorithm>
#include <cstring>

using namespace Steinberg;

namespace AudioPlugin {

//------------------------------------------------------------------------
// FormantFilterController Implementation
//------------------------------------------------------------------------
tresult PLUGIN_API FormantFilterController::initialize(FUnknown *context) {
  // Here the Plug-in will be instantiated

  //---do not forget to call parent ------
  tresult result = EditControllerEx1::initialize(context);
  if (result != kResultOk) {
    return result;
  }

  for (const auto &spec : parameterSpecs()) {
    Vst::RangeParameter *parameter = nullptr;
    if (spec.id == kParamVocalTractLength) {
      parameter = new Vst::RangeParameter(
          spec.title, spec.id, STR16("cm"), spec.minPlain * 100.0,
          spec.maxPlain * 100.0, spec.defaultPlain * 100.0, 0,
          Vst::ParameterInfo::kCanAutomate);
      parameter->setPrecision(2);
    } else {
      parameter = new Vst::RangeParameter(
          spec.title, spec.id, spec.units, spec.minPlain, spec.maxPlain,
          spec.defaultPlain, 0, Vst::ParameterInfo::kCanAutomate);
      parameter->setPrecision(
          spec.id == kParamBWPeakFreq || spec.id == kParamBWBroadFreq ||
                  spec.id == kParamBWMin || spec.id == kParamNoiseCrossover
              ? 1
              : 3);
    }
    parameters.addParameter(parameter);
  }

  return result;
}

//------------------------------------------------------------------------
tresult PLUGIN_API FormantFilterController::terminate() {
  // Here the Plug-in will be de-instantiated, last possibility to remove some
  // memory!

  //---do not forget to call parent ------
  return EditControllerEx1::terminate();
}

//------------------------------------------------------------------------
tresult PLUGIN_API FormantFilterController::setComponentState(IBStream *state) {
  // Here you get the state of the component (Processor part)
  if (!state)
    return kResultFalse;

  IBStreamer streamer(state, kLittleEndian);
  for (const auto &spec : parameterSpecs()) {
    double plain = spec.defaultPlain;
    if (!streamer.readDouble(plain))
      return kResultFalse;
    setParamNormalized(spec.id, normalizeParameter(spec.id, plain));
  }
  invalidateCustomViews();

  return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API FormantFilterController::setState(IBStream *state) {
  // Here you get the state of the controller
  if (!state)
    return kResultFalse;

  IBStreamer streamer(state, kLittleEndian);
  for (const auto &spec : parameterSpecs()) {
    double plain = spec.defaultPlain;
    if (!streamer.readDouble(plain))
      return kResultFalse;
    setParamNormalized(spec.id, normalizeParameter(spec.id, plain));
  }
  invalidateCustomViews();

  return kResultTrue;
}

//------------------------------------------------------------------------
tresult PLUGIN_API FormantFilterController::getState(IBStream *state) {
  // Here you are asked to deliver the state of the controller (if needed)
  // Note: the real state of your plug-in is saved in the processor
  if (!state)
    return kResultFalse;

  IBStreamer streamer(state, kLittleEndian);
  for (const auto &spec : parameterSpecs()) {
    const auto plain =
        denormalizeParameter(spec.id, getParamNormalized(spec.id));
    if (!streamer.writeDouble(plain))
      return kResultFalse;
  }

  return kResultTrue;
}

//------------------------------------------------------------------------
tresult PLUGIN_API FormantFilterController::setParamNormalized(
    Vst::ParamID tag, Vst::ParamValue value) {
  const auto result = EditControllerEx1::setParamNormalized(tag, value);
  if (result == kResultTrue)
    invalidateCustomViews();
  return result;
}

//------------------------------------------------------------------------
IPlugView *PLUGIN_API FormantFilterController::createView(FIDString name) {
  // Here the Host wants to open your editor (if you have one)
  if (FIDStringsEqual(name, Vst::ViewType::kEditor)) {
    // create your editor here and return a IPlugView ptr of it
    auto *view = new VSTGUI::VST3Editor(this, "view", "editor.uidesc");
    return view;
  }
  return nullptr;
}

//------------------------------------------------------------------------
VSTGUI::CView *FormantFilterController::createCustomView(
    VSTGUI::UTF8StringPtr name, const VSTGUI::UIAttributes &attributes,
    const VSTGUI::IUIDescription *description, VSTGUI::VST3Editor *editor) {
  VSTGUI::CRect size(0, 0, 100, 100);
  attributes.getRectAttribute("size", size);
  if (std::strcmp(name, "FormantXYPad") == 0) {
    auto *view = new FormantXYPadView(size, this);
    registerCustomView(view);
    return view;
  }
  if (std::strcmp(name, "FormantSpectrum") == 0) {
    auto *view = new FormantSpectrumView(size, this);
    registerCustomView(view);
    return view;
  }
  if (std::strcmp(name, "F1Frequency") == 0 ||
      std::strcmp(name, "F2Frequency") == 0 ||
      std::strcmp(name, "F3Frequency") == 0 ||
      std::strcmp(name, "F4Frequency") == 0 ||
      std::strcmp(name, "NotchFrequency") == 0) {
    auto index = -1;
    if (std::strcmp(name, "F1Frequency") == 0)
      index = 0;
    else if (std::strcmp(name, "F2Frequency") == 0)
      index = 1;
    else if (std::strcmp(name, "F3Frequency") == 0)
      index = 2;
    else if (std::strcmp(name, "F4Frequency") == 0)
      index = 3;
    auto *view = new FormantFrequencyLabelView(size, this, index);
    registerCustomView(view);
    return view;
  }
  if (std::strcmp(name, "VocalTractLengthSlider") == 0 ||
      std::strcmp(name, "F1ShiftSlider") == 0 ||
      std::strcmp(name, "F2ShiftSlider") == 0 ||
      std::strcmp(name, "F3ShiftSlider") == 0 ||
      std::strcmp(name, "F4ShiftSlider") == 0 ||
      std::strcmp(name, "NotchShiftSlider") == 0 ||
      std::strcmp(name, "NoiseCrossoverSlider") == 0 ||
      std::strcmp(name, "NoiseAmountSlider") == 0) {
    auto paramID = static_cast<Vst::ParamID>(kParamVocalTractLength);
    if (std::strcmp(name, "F1ShiftSlider") == 0)
      paramID = kParamF1Shift;
    else if (std::strcmp(name, "F2ShiftSlider") == 0)
      paramID = kParamF2Shift;
    else if (std::strcmp(name, "F3ShiftSlider") == 0)
      paramID = kParamF3Shift;
    else if (std::strcmp(name, "F4ShiftSlider") == 0)
      paramID = kParamF4Shift;
    else if (std::strcmp(name, "NotchShiftSlider") == 0)
      paramID = kParamNotchShift;
    else if (std::strcmp(name, "NoiseCrossoverSlider") == 0)
      paramID = kParamNoiseCrossover;
    else if (std::strcmp(name, "NoiseAmountSlider") == 0)
      paramID = kParamNoiseAmount;

    auto *view = new FormantParameterSliderView(size, this, paramID);
    registerCustomView(view);
    return view;
  }
  return VSTGUI::VST3EditorDelegate::createCustomView(name, attributes,
                                                      description, editor);
}

//------------------------------------------------------------------------
void FormantFilterController::registerCustomView(VSTGUI::CView *view) {
  if (!view)
    return;
  customViews.push_back(view);
  view->registerViewListener(this);
}

//------------------------------------------------------------------------
void FormantFilterController::invalidateCustomViews() {
  for (auto *view : customViews) {
    if (view)
      view->invalid();
  }
}

//------------------------------------------------------------------------
void FormantFilterController::viewWillDelete(VSTGUI::CView *view) {
  if (view)
    view->unregisterViewListener(this);
  customViews.erase(std::remove(customViews.begin(), customViews.end(), view),
                    customViews.end());
}

//------------------------------------------------------------------------
} // namespace AudioPlugin
