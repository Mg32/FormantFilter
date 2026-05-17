#pragma once

#include "public.sdk/source/vst/vsteditcontroller.h"
#include "vstgui/lib/iviewlistener.h"
#include "vstgui/plugin-bindings/vst3editor.h"

#include <vector>

namespace AudioPlugin {

//------------------------------------------------------------------------
//  FormantFilterController
//------------------------------------------------------------------------
class FormantFilterController : public Steinberg::Vst::EditControllerEx1,
                                public VSTGUI::VST3EditorDelegate,
                                public VSTGUI::ViewListenerAdapter {
public:
  //------------------------------------------------------------------------
  FormantFilterController() = default;
  ~FormantFilterController() SMTG_OVERRIDE = default;

  // Create function
  static Steinberg::FUnknown *createInstance(void * /*context*/) {
    return (Steinberg::Vst::IEditController *)new FormantFilterController;
  }

  //--- from IPluginBase -----------------------------------------------
  Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown *context)
      SMTG_OVERRIDE;
  Steinberg::tresult PLUGIN_API terminate() SMTG_OVERRIDE;

  //--- from EditController --------------------------------------------
  Steinberg::tresult PLUGIN_API setComponentState(Steinberg::IBStream *state)
      SMTG_OVERRIDE;
  Steinberg::IPlugView *PLUGIN_API createView(Steinberg::FIDString name)
      SMTG_OVERRIDE;
  Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream *state)
      SMTG_OVERRIDE;
  Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream *state)
      SMTG_OVERRIDE;
  Steinberg::tresult PLUGIN_API
  setParamNormalized(Steinberg::Vst::ParamID tag,
                     Steinberg::Vst::ParamValue value) SMTG_OVERRIDE;

  VSTGUI::CView *createCustomView(VSTGUI::UTF8StringPtr name,
                                  const VSTGUI::UIAttributes &attributes,
                                  const VSTGUI::IUIDescription *description,
                                  VSTGUI::VST3Editor *editor) override;
  void viewWillDelete(VSTGUI::CView *view) override;

  //---Interface---------
  DEFINE_INTERFACES
  // Here you can add more supported VST3 interfaces
  // DEF_INTERFACE (Vst::IXXX)
  END_DEFINE_INTERFACES(EditController)
  DELEGATE_REFCOUNT(EditController)

private:
  void registerCustomView(VSTGUI::CView *view);
  void invalidateCustomViews();

  std::vector<VSTGUI::CView *> customViews;
};

//------------------------------------------------------------------------
} // namespace AudioPlugin
