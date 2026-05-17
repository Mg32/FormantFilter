#pragma once

#include "../dsp/parameters.h"

#include "public.sdk/source/vst/vsteditcontroller.h"
#include "vstgui/lib/cview.h"

namespace AudioPlugin {

class FormantXYPadView final : public VSTGUI::CView {
public:
  FormantXYPadView(const VSTGUI::CRect &size,
                   Steinberg::Vst::EditController *controller);

  void draw(VSTGUI::CDrawContext *context) override;
  void onMouseDownEvent(VSTGUI::MouseDownEvent &event) override;
  void onMouseMoveEvent(VSTGUI::MouseMoveEvent &event) override;
  void onMouseUpEvent(VSTGUI::MouseUpEvent &event) override;
  void onMouseCancelEvent(VSTGUI::MouseCancelEvent &event) override;

private:
  void updateFromPoint(const VSTGUI::CPoint &point);
  void beginGesture();
  void endGesture();

  Steinberg::Vst::EditController *controller = nullptr;
  bool editing = false;
};

class FormantSpectrumView final : public VSTGUI::CView {
public:
  FormantSpectrumView(const VSTGUI::CRect &size,
                      Steinberg::Vst::EditController *controller);

  void draw(VSTGUI::CDrawContext *context) override;
  void onMouseDownEvent(VSTGUI::MouseDownEvent &event) override;
  void onMouseMoveEvent(VSTGUI::MouseMoveEvent &event) override;
  void onMouseUpEvent(VSTGUI::MouseUpEvent &event) override;
  void onMouseCancelEvent(VSTGUI::MouseCancelEvent &event) override;

private:
  VSTGUI::CPoint pointForFrequency(double frequency, int index) const;
  VSTGUI::CPoint pointForFormantHandle(const FormantParameters &params,
                                       double frequency, int index) const;
  double frequencyForX(VSTGUI::CCoord x) const;
  void updateFromPoint(const VSTGUI::CPoint &point);
  void beginGesture(int formantIndex);
  void endGesture();

  Steinberg::Vst::EditController *controller = nullptr;
  int activeFormant = -1;
};

class FormantFrequencyLabelView final : public VSTGUI::CView {
public:
  FormantFrequencyLabelView(const VSTGUI::CRect &size,
                            Steinberg::Vst::EditController *controller,
                            int formantIndex);

  void draw(VSTGUI::CDrawContext *context) override;

private:
  Steinberg::Vst::EditController *controller = nullptr;
  int formantIndex = 0;
};

class FormantParameterSliderView final : public VSTGUI::CView {
public:
  FormantParameterSliderView(const VSTGUI::CRect &size,
                             Steinberg::Vst::EditController *controller,
                             Steinberg::Vst::ParamID paramID);

  void draw(VSTGUI::CDrawContext *context) override;
  void onMouseDownEvent(VSTGUI::MouseDownEvent &event) override;
  void onMouseMoveEvent(VSTGUI::MouseMoveEvent &event) override;
  void onMouseUpEvent(VSTGUI::MouseUpEvent &event) override;
  void onMouseCancelEvent(VSTGUI::MouseCancelEvent &event) override;

private:
  double sliderPositionForPlain(double plain) const;
  double plainForSliderPosition(double position) const;
  void beginGesture();
  void endGesture();
  void updateFromPoint(const VSTGUI::CPoint &point);

  Steinberg::Vst::EditController *controller = nullptr;
  Steinberg::Vst::ParamID paramID = 0;
  bool editing = false;
};

FormantParameters
readControllerParameters(Steinberg::Vst::EditController *controller);

} // namespace AudioPlugin
