#pragma once

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/vst/vsttypes.h"

namespace AudioPlugin {
//------------------------------------------------------------------------
static const Steinberg::FUID kFormantFilterProcessorUID(0x95CA603D, 0x44A357C6,
                                                        0x982D5E57, 0x06B76F8A);
static const Steinberg::FUID
    kFormantFilterControllerUID(0x0EC14B33, 0xD10A5412, 0xAB60F1C4, 0xA2EA9557);

#define FormantFilterVST3Category "Fx|Filter"

//------------------------------------------------------------------------
} // namespace AudioPlugin
