// What juce_generate_juce_header writes for ChowKick: the modules it links. module.wasm has no editor and leaves out what only
// that needs; its foleys_gui_magic is the small one in shim/headless.

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <foleys_gui_magic/foleys_gui_magic.h>
#include <chowdsp_filters/chowdsp_filters.h>
#include <chowdsp_sources/chowdsp_sources.h>
#include <chowdsp_presets/chowdsp_presets.h>
#include <chowdsp_plugin_base/chowdsp_plugin_base.h>

#if ! CHOWKICK_HEADLESS
// ModSliderItem asks for this property, ffAudio's module has no name for it. ChowKick's gui.xml doesn't set it
namespace foleys::IDs
{
inline const juce::Identifier defaultHeight ("default-height");
}

#include <chowdsp_plugin_utils/chowdsp_plugin_utils.h>
#include <chowdsp_foleys/chowdsp_foleys.h>
#endif

#include "BinaryData.h"

using namespace juce;
