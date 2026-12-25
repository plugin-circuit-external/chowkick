/*
    ChowKick as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. CHOWKICK_HEADLESS leaves out the editor,
    which is ui.wasm (editor.cpp). sync.h lists what the two exchange beside parameters and states.
*/

#include "sync.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

namespace
{
using namespace chowkick_sync;

/** Runs on the main thread, while the audio thread may be processing. */
struct Page final : wclap_juce::PageExtension
{
    void receive (juce::AudioProcessor& processor, std::uint8_t type, const void* payload, std::size_t size) override
    {
        if (type == kFile)
            files.receive (payload, size);
        else if (Size s {}; type == kSize && read (payload, size, s) && s.width >= 10 && s.width <= 10000 && s.height >= 10 && s.height <= 10000)
            static_cast<ChowKick&> (processor).getMagicState().setLastEditorSize (s.width, s.height);
    }

    void opened() override
    {
        files.forget();
        justOpened = sendingFiles = true;
    }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        auto& p = static_cast<ChowKick&> (processor);

        if (sendingFiles && files.sendChanges ([&] (const auto& frame)
                                               { send (kFile, frame.data(), frame.size()); },
                                               1 << 20))
        {
            sendingFiles = false;
            send (kFiles, nullptr, 0);
        }

        if (justOpened)
            scopePosition = p.getScope().getPosition();

        Notes notes {};
        for (int note = 0; note < 128; ++note)
            if (p.getMagicState().getKeyboardState().isNoteOnForChannels (0xffff, note))
                notes.bits[note / 32] |= 1u << (note % 32);
        if (std::exchange (justOpened, false) || std::memcmp (&notes, &sentNotes, sizeof (notes)) != 0)
        {
            sentNotes = notes;
            send (kNotes, &notes, sizeof (notes));
        }

        p.getScope().read (scopePosition, samples);
        if (! samples.empty())
        {
            samples.insert (samples.begin(), (float) p.getScope().getSampleRate());
            send (kScope, samples.data(), samples.size() * sizeof (float));
        }
    }

private:
    wclap_juce::FileSync files { getPresetFolder() };
    std::vector<float> samples;
    Notes sentNotes {};
    juce::uint32 scopePosition = 0;
    bool justOpened = false, sendingFiles = false;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_INSTRUMENT, CLAP_PLUGIN_FEATURE_DRUM, nullptr }; // the original's

    static const PluginInfo info {
        "org.chowdsp.ChowKick",
        "ChowKick",
        "chowdsp",
        "https://github.com/Chowdhury-DSP/ChowKick",
        JucePlugin_VersionString,
        "Kick drum synthesizer based on old-school drum machine circuits",
        features,
        "/ui/index.html",
        850,
        600
    };

    return info;
}
