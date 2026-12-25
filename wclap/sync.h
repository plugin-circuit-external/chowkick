/*
    What the editor (ui.wasm) and the engine (module.wasm) exchange beside parameters, states and played notes. Both sides hold
    a ChowKick. The editor's never plays: it is what the editor edits and shows.

        file     both           a preset of the user, see wclap_juce/file_sync.h. To the module when one is saved, loaded from a
                                file or deleted; back when a page opens
        files    module -> UI   empty: those were all of them
        size     UI -> module   Size of the editor, part of the state
        notes    module -> UI   Notes that are held, for the keyboard
        scope    module -> UI   f32 sample rate, then the output's samples since the last frame

    Everything here runs on the main thread.
*/

#pragma once

#include "ChowKick.h"

#include <wclap_juce/file_sync.h>
#include <wclap_juce/protocol.h>

#include <cstring>

namespace chowkick_sync
{
enum Frame : uint8_t
{
    kFile = juce::webclap::protocol::firstPluginType,
    kFiles,
    kSize,
    kNotes,
    kScope
};

struct Size
{
    int32_t width, height;
};

struct Notes
{
    uint32_t bits[4];
};

/** False if the frame is damaged. */
template <typename T>
bool read (const void* data, size_t size, T& value)
{
    static_assert (std::is_trivially_copyable_v<T>);
    if (size != sizeof (T))
        return false;
    std::memcpy (&value, data, sizeof (T));
    return true;
}

/** The folder PresetManager makes for the presets of the user. */
inline juce::File getPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("ChowdhuryDSP/ChowKick/Presets");
}
} // namespace chowkick_sync
