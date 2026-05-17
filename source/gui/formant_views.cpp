#include "formant_views.h"

#include "../dsp/formant_model.h"

#include "vstgui/lib/cdrawcontext.h"
#include "vstgui/lib/cfont.h"
#include "vstgui/lib/events.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace AudioPlugin {
namespace {
constexpr double minDisplayFreq = 0.0;
constexpr double maxDisplayFreq = 10000.0;
constexpr double minDisplayDb = -36.0;
constexpr double maxDisplayDb = 18.0;

constexpr VSTGUI::CColor kPanelBack(11, 16, 21, 255);
constexpr VSTGUI::CColor kPanelFrame(37, 49, 58, 210);
constexpr VSTGUI::CColor kGridLine(43, 54, 62, 135);
constexpr VSTGUI::CColor kGridLineStrong(54, 65, 73, 165);
constexpr VSTGUI::CColor kTextColor(226, 232, 240, 245);
constexpr VSTGUI::CColor kSubTextColor(154, 163, 175, 235);
constexpr VSTGUI::CColor kAccentYellow(244, 180, 54, 255);
constexpr VSTGUI::CColor kCurveBlue(31, 191, 255, 255);
constexpr VSTGUI::CColor kNotchBlue(48, 176, 255, 255);
constexpr VSTGUI::CColor kHandleGrey(141, 153, 166, 235);

struct VowelMarker {
  const char *label;
  double f1Shift;
  double f2Shift;
};

constexpr std::array<VowelMarker, 5> vowelMarkers = {{
    {"a", 1.58, 0.73},
    {"i", 0.58, 1.54},
    {"u", 0.71, 0.90},
    {"e", 1.20, 1.30},
    {"o", 0.91, 0.48},
}};

double paramValue(Steinberg::Vst::EditController *controller,
                  Steinberg::Vst::ParamID id) {
  if (!controller)
    return parameterSpec(id).defaultPlain;
  return denormalizeParameter(id, controller->getParamNormalized(id));
}

void performPlainEdit(Steinberg::Vst::EditController *controller,
                      Steinberg::Vst::ParamID id, double plain) {
  if (!controller)
    return;
  const auto normalized = normalizeParameter(id, plain);
  controller->setParamNormalized(id, normalized);
  controller->performEdit(id, normalized);
}

void fillBackground(VSTGUI::CDrawContext *context, const VSTGUI::CRect &rect) {
  context->setDrawMode(VSTGUI::kAntiAliasing);
  context->setFillColor(kPanelBack);
  context->drawRect(rect, VSTGUI::kDrawFilled);
}

VSTGUI::CCoord clampCoord(VSTGUI::CCoord value, VSTGUI::CCoord min,
                          VSTGUI::CCoord max) {
  return std::max(min, std::min(max, value));
}

VSTGUI::CRect padPlotRect(const VSTGUI::CRect &rect) {
  return {rect.left + 38.0, rect.top + 8.0, rect.right - 8.0,
          rect.bottom - 30.0};
}

VSTGUI::CRect spectrumPlotRect(const VSTGUI::CRect &rect) {
  return {rect.left + 52.0, rect.top + 8.0, rect.right - 8.0,
          rect.bottom - 28.0};
}

double normalizedForSpectrumFrequency(double frequency) {
  const auto clamped = std::clamp(frequency, minDisplayFreq, maxDisplayFreq);
  return (clamped - minDisplayFreq) / (maxDisplayFreq - minDisplayFreq);
}

double spectrumFrequencyForNormalized(double normalized) {
  return minDisplayFreq +
         std::clamp(normalized, 0.0, 1.0) * (maxDisplayFreq - minDisplayFreq);
}

VSTGUI::CCoord yForDb(const VSTGUI::CRect &rect, double db) {
  const auto plot = spectrumPlotRect(rect);
  const auto clamped = std::clamp(db, minDisplayDb, maxDisplayDb);
  const auto normalized =
      (clamped - minDisplayDb) / (maxDisplayDb - minDisplayDb);
  return plot.bottom - normalized * plot.getHeight();
}

VSTGUI::CPoint pointForPadShift(const VSTGUI::CRect &rect, double f1Shift,
                                double f2Shift) {
  const auto plot = padPlotRect(rect);
  const auto f1 = normalizeParameter(kParamF1Shift, f1Shift);
  const auto f2 = normalizeParameter(kParamF2Shift, f2Shift);
  return {plot.left + f2 * plot.getWidth(),
          plot.bottom - f1 * plot.getHeight()};
}

bool isLogShiftParameter(Steinberg::Vst::ParamID id) {
  return id == kParamF1Shift || id == kParamF2Shift || id == kParamF3Shift ||
         id == kParamF4Shift;
}
} // namespace

FormantParameters
readControllerParameters(Steinberg::Vst::EditController *controller) {
  FormantParameters params;
  for (const auto &spec : parameterSpecs())
    setPlainParameter(params, spec.id, paramValue(controller, spec.id));
  return params;
}

FormantXYPadView::FormantXYPadView(const VSTGUI::CRect &size,
                                   Steinberg::Vst::EditController *controller)
    : CView(size), controller(controller) {
  setMouseEnabled(true);
}

void FormantXYPadView::draw(VSTGUI::CDrawContext *context) {
  const auto rect = getViewSize();
  const auto plot = padPlotRect(rect);
  fillBackground(context, rect);

  context->setFrameColor(kPanelFrame);
  context->setLineWidth(1.0);
  context->drawRect(plot, VSTGUI::kDrawStroked);

  context->setFrameColor(kGridLine);
  for (int i = 1; i < 4; ++i) {
    const auto x = plot.left + plot.getWidth() * i / 4.0;
    const auto y = plot.top + plot.getHeight() * i / 4.0;
    context->drawLine({x, plot.top}, {x, plot.bottom});
    context->drawLine({plot.left, y}, {plot.right, y});
  }

  context->setFont(VSTGUI::kNormalFontSmall, 10.0);
  context->setFontColor(kSubTextColor);
  context->drawString(
      "High",
      {rect.left + 2.0, plot.top - 2.0, plot.left - 8.0, plot.top + 14.0},
      VSTGUI::kRightText);
  context->drawString(
      "Low",
      {rect.left + 2.0, plot.bottom - 14.0, plot.left - 8.0, plot.bottom + 2.0},
      VSTGUI::kRightText);
  context->drawString(
      "Low",
      {plot.left - 2.0, plot.bottom + 8.0, plot.left + 34.0, rect.bottom - 2.0},
      VSTGUI::kLeftText);
  context->drawString("High",
                      {plot.right - 40.0, plot.bottom + 8.0, plot.right + 2.0,
                       rect.bottom - 2.0},
                      VSTGUI::kRightText);
  context->setFont(VSTGUI::kNormalFontSmall, 13.0);
  context->setFontColor(kCurveBlue);
  context->drawString("F1",
                      {rect.left + 2.0, plot.getCenter().y - 10.0,
                       plot.left - 8.0, plot.getCenter().y + 10.0},
                      VSTGUI::kRightText);
  context->drawString("F2",
                      {plot.getCenter().x - 18.0, plot.bottom + 8.0,
                       plot.getCenter().x + 18.0, rect.bottom - 2.0},
                      VSTGUI::kCenterText);

  context->setFont(VSTGUI::kNormalFontSmall, 12.5);
  context->setFontColor(kTextColor);
  for (const auto &vowel : vowelMarkers) {
    const auto p = pointForPadShift(rect, vowel.f1Shift, vowel.f2Shift);
    VSTGUI::CRect marker(p.x, p.y, p.x, p.y);
    marker.extend(4.0, 4.0);
    context->setFrameColor(kHandleGrey);
    context->setFillColor(kPanelBack);
    context->drawEllipse(marker, VSTGUI::kDrawFilledAndStroked);

    VSTGUI::CRect label(p.x + 6.0, p.y - 8.0, p.x + 24.0, p.y + 8.0);
    if (label.right > plot.right - 4.0)
      label.offset((plot.right - 4.0) - label.right, 0.0);
    if (label.left < plot.left + 4.0)
      label.offset((plot.left + 4.0) - label.left, 0.0);
    if (label.top < plot.top + 4.0)
      label.offset(0.0, (plot.top + 4.0) - label.top);
    if (label.bottom > plot.bottom - 4.0)
      label.offset(0.0, (plot.bottom - 4.0) - label.bottom);
    context->drawString(vowel.label, label, VSTGUI::kLeftText);
  }

  const auto f1 = controller ? controller->getParamNormalized(kParamF1Shift)
                             : normalizeParameter(kParamF1Shift, 1.0);
  const auto f2 = controller ? controller->getParamNormalized(kParamF2Shift)
                             : normalizeParameter(kParamF2Shift, 1.0);
  const auto x = plot.left + f2 * plot.getWidth();
  const auto y = plot.bottom - f1 * plot.getHeight();
  VSTGUI::CRect handle(x, y, x, y);
  handle.extend(6.0, 6.0);

  context->setFrameColor(kAccentYellow);
  context->setFillColor(kAccentYellow);
  context->drawEllipse(handle, VSTGUI::kDrawFilledAndStroked);
  setDirty(false);
}

void FormantXYPadView::beginGesture() {
  if (!controller || editing)
    return;
  controller->beginEdit(kParamF1Shift);
  controller->beginEdit(kParamF2Shift);
  editing = true;
}

void FormantXYPadView::endGesture() {
  if (!controller || !editing)
    return;
  controller->endEdit(kParamF1Shift);
  controller->endEdit(kParamF2Shift);
  editing = false;
}

void FormantXYPadView::updateFromPoint(const VSTGUI::CPoint &point) {
  const auto rect = getViewSize();
  const auto plot = padPlotRect(rect);
  const auto x = (clampCoord(point.x, plot.left, plot.right) - plot.left) /
                 std::max(1.0, plot.getWidth());
  const auto y = (plot.bottom - clampCoord(point.y, plot.top, plot.bottom)) /
                 std::max(1.0, plot.getHeight());
  performPlainEdit(controller, kParamF2Shift,
                   denormalizeParameter(kParamF2Shift, x));
  performPlainEdit(controller, kParamF1Shift,
                   denormalizeParameter(kParamF1Shift, y));
  invalid();
}

void FormantXYPadView::onMouseDownEvent(VSTGUI::MouseDownEvent &event) {
  if (event.buttonState.isLeft()) {
    beginGesture();
    updateFromPoint(event.mousePosition);
    event.consumed = true;
  }
}

void FormantXYPadView::onMouseMoveEvent(VSTGUI::MouseMoveEvent &event) {
  if (editing && event.buttonState.has(VSTGUI::MouseButton::Left)) {
    updateFromPoint(event.mousePosition);
    event.consumed = true;
  }
}

void FormantXYPadView::onMouseUpEvent(VSTGUI::MouseUpEvent &event) {
  if (editing) {
    endGesture();
    event.consumed = true;
  }
}

void FormantXYPadView::onMouseCancelEvent(VSTGUI::MouseCancelEvent &event) {
  if (editing) {
    endGesture();
    event.consumed = true;
  }
}

FormantSpectrumView::FormantSpectrumView(
    const VSTGUI::CRect &size, Steinberg::Vst::EditController *controller)
    : CView(size), controller(controller) {
  setMouseEnabled(true);
}

VSTGUI::CPoint FormantSpectrumView::pointForFrequency(double frequency,
                                                      int index) const {
  const auto rect = getViewSize();
  const auto plot = spectrumPlotRect(rect);
  const auto xNorm = normalizedForSpectrumFrequency(frequency);
  const auto yNorm = 0.5 - 0.38 * ((index % 2 == 0) ? 1.0 : -1.0);
  return {plot.left + xNorm * plot.getWidth(),
          plot.top + yNorm * plot.getHeight()};
}

VSTGUI::CPoint
FormantSpectrumView::pointForFormantHandle(const FormantParameters &params,
                                           double frequency, int index) const {
  const auto rect = getViewSize();
  return {pointForFrequency(frequency, index).x,
          yForDb(rect, calculateSpectrumDb(params, frequency,
                                           kModelSampleRateForDisplay))};
}

double FormantSpectrumView::frequencyForX(VSTGUI::CCoord x) const {
  const auto rect = getViewSize();
  const auto plot = spectrumPlotRect(rect);
  const auto xNorm = (clampCoord(x, plot.left, plot.right) - plot.left) /
                     std::max(1.0, plot.getWidth());
  return spectrumFrequencyForNormalized(xNorm);
}

void FormantSpectrumView::draw(VSTGUI::CDrawContext *context) {
  const auto rect = getViewSize();
  const auto plot = spectrumPlotRect(rect);
  fillBackground(context, rect);

  context->setFrameColor(kPanelFrame);
  context->setLineWidth(1.0);
  context->drawRect(plot, VSTGUI::kDrawStroked);

  context->setFont(VSTGUI::kNormalFontSmall, 11.0);
  context->setFontColor(kSubTextColor);
  context->setLineWidth(1.0);
  for (auto freq :
       {500.0, 1000.0, 2000.0, 4000.0, 6000.0, 8000.0, 10000.0}) {
    const auto p = pointForFrequency(freq, 0);
    context->setFrameColor(kGridLine);
    context->drawLine({p.x, plot.top}, {p.x, plot.bottom});

    char label[16] = {};
    if (freq < 1000.0)
      std::snprintf(label, sizeof(label), "%.0f Hz", freq);
    else
      std::snprintf(label, sizeof(label), "%.0fk", freq / 1000.0);
    const auto labelHalfWidth = freq < 1000.0 ? 23.0 : 16.0;
    context->drawString(label,
                        {p.x - labelHalfWidth, plot.bottom + 8.0,
                         p.x + labelHalfWidth, rect.bottom - 2.0},
                        VSTGUI::kCenterText);
  }
  for (auto db : {-12.0, 0.0, 12.0}) {
    const auto y = yForDb(rect, db);
    context->setFrameColor(db == 0.0 ? kGridLineStrong : kGridLine);
    context->drawLine({plot.left, y}, {plot.right, y});

    char label[16] = {};
    if (db > 0.0)
      std::snprintf(label, sizeof(label), "+%.0f dB", db);
    else
      std::snprintf(label, sizeof(label), "%.0f dB", db);
    context->drawString(label,
                        {rect.left + 2.0, y - 8.0, plot.left - 10.0, y + 8.0},
                        VSTGUI::kRightText);
  }

  const auto params = readControllerParameters(controller);
  const auto freqs =
      calculateFormantFrequencies(params, kModelSampleRateForDisplay);

  context->setFrameColor(kCurveBlue);
  context->setLineWidth(1.6);
  VSTGUI::CPoint previous;
  constexpr int curveSegments = 220;
  for (int i = 0; i <= curveSegments; ++i) {
    const auto xNorm = static_cast<double>(i) / curveSegments;
    const auto frequency = spectrumFrequencyForNormalized(xNorm);
    const auto db =
        calculateSpectrumDb(params, frequency, kModelSampleRateForDisplay);
    const VSTGUI::CPoint point(plot.left + xNorm * plot.getWidth(),
                               yForDb(rect, db));
    if (i > 0)
      context->drawLine(previous, point);
    previous = point;
  }

  for (size_t i = 0; i < freqs.size(); ++i) {
    const auto p = pointForFormantHandle(params, freqs[i], static_cast<int>(i));
    VSTGUI::CRect marker(p.x, p.y, p.x, p.y);
    marker.extend(i < 4 ? 5.5 : 3.5, i < 4 ? 5.5 : 3.5);
    context->setFillColor(i < 4 ? kAccentYellow : kHandleGrey);
    context->setFrameColor(kPanelBack);
    context->drawEllipse(marker, VSTGUI::kDrawFilledAndStroked);
  }

  const auto notchFrequency =
      calculateNotchFrequency(params, kModelSampleRateForDisplay);
  const auto notchPoint = VSTGUI::CPoint(
      pointForFrequency(notchFrequency, 0).x,
      yForDb(rect, calculateSpectrumDb(params, notchFrequency,
                                       kModelSampleRateForDisplay)));
  VSTGUI::CRect notchMarker(notchPoint.x, notchPoint.y, notchPoint.x,
                            notchPoint.y);
  notchMarker.extend(4.5, 4.5);
  context->setFillColor(kNotchBlue);
  context->setFrameColor(kPanelBack);
  context->drawEllipse(notchMarker, VSTGUI::kDrawFilledAndStroked);

  setDirty(false);
}

void FormantSpectrumView::beginGesture(int formantIndex) {
  if (!controller || activeFormant >= 0 || formantIndex < 0 || formantIndex > 3)
    return;
  activeFormant = formantIndex;
  controller->beginEdit(
      static_cast<Steinberg::Vst::ParamID>(kParamF1Shift + formantIndex));
}

void FormantSpectrumView::endGesture() {
  if (!controller || activeFormant < 0)
    return;
  controller->endEdit(
      static_cast<Steinberg::Vst::ParamID>(kParamF1Shift + activeFormant));
  activeFormant = -1;
}

void FormantSpectrumView::updateFromPoint(const VSTGUI::CPoint &point) {
  if (activeFormant < 0)
    return;
  const auto params = readControllerParameters(controller);
  auto baseParams = params;
  baseParams.f1Shift = 1.0;
  baseParams.f2Shift = 1.0;
  baseParams.f3Shift = 1.0;
  baseParams.f4Shift = 1.0;
  const auto baseFreqs =
      calculateFormantFrequencies(baseParams, kModelSampleRateForDisplay);
  const auto target = frequencyForX(point.x);
  const auto shift = target / baseFreqs[static_cast<size_t>(activeFormant)];
  performPlainEdit(
      controller,
      static_cast<Steinberg::Vst::ParamID>(kParamF1Shift + activeFormant),
      shift);
  invalid();
}

void FormantSpectrumView::onMouseDownEvent(VSTGUI::MouseDownEvent &event) {
  if (!event.buttonState.isLeft())
    return;

  const auto params = readControllerParameters(controller);
  const auto freqs =
      calculateFormantFrequencies(params, kModelSampleRateForDisplay);
  int closest = -1;
  auto closestDistance = 20.0;
  for (int i = 0; i < 4; ++i) {
    const auto p =
        pointForFormantHandle(params, freqs[static_cast<size_t>(i)], i);
    const auto dx = p.x - event.mousePosition.x;
    const auto dy = p.y - event.mousePosition.y;
    const auto distance = std::sqrt(dx * dx + dy * dy);
    if (distance < closestDistance) {
      closest = i;
      closestDistance = distance;
    }
  }
  if (closest >= 0) {
    beginGesture(closest);
    updateFromPoint(event.mousePosition);
    event.consumed = true;
  }
}

void FormantSpectrumView::onMouseMoveEvent(VSTGUI::MouseMoveEvent &event) {
  if (activeFormant >= 0 && event.buttonState.has(VSTGUI::MouseButton::Left)) {
    updateFromPoint(event.mousePosition);
    event.consumed = true;
  }
}

void FormantSpectrumView::onMouseUpEvent(VSTGUI::MouseUpEvent &event) {
  if (activeFormant >= 0) {
    endGesture();
    event.consumed = true;
  }
}

void FormantSpectrumView::onMouseCancelEvent(VSTGUI::MouseCancelEvent &event) {
  if (activeFormant >= 0) {
    endGesture();
    event.consumed = true;
  }
}

FormantFrequencyLabelView::FormantFrequencyLabelView(
    const VSTGUI::CRect &size, Steinberg::Vst::EditController *controller,
    int formantIndex)
    : CView(size), controller(controller), formantIndex(formantIndex) {
  setMouseEnabled(false);
}

void FormantFrequencyLabelView::draw(VSTGUI::CDrawContext *context) {
  const auto rect = getViewSize();
  const auto params = readControllerParameters(controller);
  double frequency = 0.0;
  if (formantIndex >= 0 && formantIndex < 4) {
    const auto freqs =
        calculateFormantFrequencies(params, kModelSampleRateForDisplay);
    frequency = freqs[static_cast<size_t>(formantIndex)];
  } else {
    frequency = calculateNotchFrequency(params, kModelSampleRateForDisplay);
  }

  char text[32] = {};
  std::snprintf(text, sizeof(text), "%.0f Hz", frequency);
  context->setFont(VSTGUI::kNormalFontSmall, 10.0);
  context->setFontColor(VSTGUI::CColor(158, 166, 176, 255));
  context->drawString(text, rect, VSTGUI::kLeftText);
  setDirty(false);
}

FormantParameterSliderView::FormantParameterSliderView(
    const VSTGUI::CRect &size, Steinberg::Vst::EditController *controller,
    Steinberg::Vst::ParamID paramID)
    : CView(size), controller(controller), paramID(paramID) {
  setMouseEnabled(true);
}

double FormantParameterSliderView::sliderPositionForPlain(double plain) const {
  const auto &spec = parameterSpec(paramID);
  if (!isLogShiftParameter(paramID)) {
    if (paramID == kParamNoiseAmount)
      return std::sqrt(normalizeParameter(paramID, plain));
    return normalizeParameter(paramID, plain);
  }

  const auto minLog = std::log2(spec.minPlain);
  const auto maxLog = std::log2(spec.maxPlain);
  const auto plainLog =
      std::log2(std::clamp(plain, spec.minPlain, spec.maxPlain));
  return std::clamp((plainLog - minLog) / (maxLog - minLog), 0.0, 1.0);
}

double
FormantParameterSliderView::plainForSliderPosition(double position) const {
  const auto &spec = parameterSpec(paramID);
  const auto clamped = std::clamp(position, 0.0, 1.0);
  if (!isLogShiftParameter(paramID)) {
    if (paramID == kParamNoiseAmount)
      return denormalizeParameter(paramID, clamped * clamped);
    return denormalizeParameter(paramID, clamped);
  }

  const auto minLog = std::log2(spec.minPlain);
  const auto maxLog = std::log2(spec.maxPlain);
  return std::pow(2.0, minLog + clamped * (maxLog - minLog));
}

void FormantParameterSliderView::draw(VSTGUI::CDrawContext *context) {
  const auto rect = getViewSize();
  const auto plain = paramValue(controller, paramID);
  const auto position = sliderPositionForPlain(plain);
  const auto trackLeft = rect.left + 6.0;
  const auto trackRight = rect.right - 6.0;
  const auto trackY = rect.top + rect.getHeight() * 0.5;
  const auto valueX = trackLeft + position * (trackRight - trackLeft);

  context->setDrawMode(VSTGUI::kAntiAliasing);
  context->setLineWidth(3.0);
  context->setFrameColor(kPanelFrame);
  context->drawLine({trackLeft, trackY}, {trackRight, trackY});
  context->setFrameColor(kAccentYellow);
  context->drawLine({trackLeft, trackY}, {valueX, trackY});

  std::array<double, 2> tickValues{};
  size_t tickCount = 0;
  if (paramID == kParamVocalTractLength) {
    tickValues = {0.12, 0.17};
    tickCount = 2;
  } else if (paramID == kParamF1Shift || paramID == kParamF2Shift ||
             paramID == kParamF3Shift || paramID == kParamF4Shift ||
             paramID == kParamNotchShift || paramID == kParamNoiseCrossover ||
             paramID == kParamNoiseAmount) {
    tickValues[0] = parameterSpec(paramID).defaultPlain;
    tickCount = 1;
  }

  context->setLineWidth(1.0);
  context->setFrameColor(kSubTextColor);
  for (size_t i = 0; i < tickCount; ++i) {
    const auto tickX = trackLeft + sliderPositionForPlain(tickValues[i]) *
                                       (trackRight - trackLeft);
    context->drawLine({tickX, trackY - 5.0}, {tickX, trackY + 5.0});
  }

  VSTGUI::CRect handle(valueX, trackY, valueX, trackY);
  handle.extend(4.8, 4.8);
  context->setFillColor(VSTGUI::CColor(204, 213, 229, 255));
  context->setFrameColor(kPanelBack);
  context->drawEllipse(handle, VSTGUI::kDrawFilledAndStroked);
  setDirty(false);
}

void FormantParameterSliderView::beginGesture() {
  if (!controller || editing)
    return;
  controller->beginEdit(paramID);
  editing = true;
}

void FormantParameterSliderView::endGesture() {
  if (!controller || !editing)
    return;
  controller->endEdit(paramID);
  editing = false;
}

void FormantParameterSliderView::updateFromPoint(const VSTGUI::CPoint &point) {
  const auto rect = getViewSize();
  const auto trackLeft = rect.left + 6.0;
  const auto trackRight = rect.right - 6.0;
  const auto position =
      (clampCoord(point.x, trackLeft, trackRight) - trackLeft) /
      std::max(1.0, trackRight - trackLeft);
  performPlainEdit(controller, paramID, plainForSliderPosition(position));
  invalid();
}

void FormantParameterSliderView::onMouseDownEvent(
    VSTGUI::MouseDownEvent &event) {
  if (!event.buttonState.isLeft())
    return;
  beginGesture();
  updateFromPoint(event.mousePosition);
  event.consumed = true;
}

void FormantParameterSliderView::onMouseMoveEvent(
    VSTGUI::MouseMoveEvent &event) {
  if (editing && event.buttonState.has(VSTGUI::MouseButton::Left)) {
    updateFromPoint(event.mousePosition);
    event.consumed = true;
  }
}

void FormantParameterSliderView::onMouseUpEvent(VSTGUI::MouseUpEvent &event) {
  if (editing) {
    endGesture();
    event.consumed = true;
  }
}

void FormantParameterSliderView::onMouseCancelEvent(
    VSTGUI::MouseCancelEvent &event) {
  if (editing) {
    endGesture();
    event.consumed = true;
  }
}

} // namespace AudioPlugin
