/*
    What the processor uses of foleys_gui_magic, for module.wasm, which has no editor: the real classes bring JUCE's GUI with
    them. The editor has the real ones, its keyboard and scope show what this side has collected (module.cpp). chowdsp::PluginBase
    doesn't know that they are here (JUCE_MODULE_AVAILABLE_foleys_gui_magic is off), so ChowKick has the MagicProcessorState itself.
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <memory>
#include <vector>

namespace foleys
{
/** Keeps the last samples for the editor. */
class MagicOscilloscope
{
public:
    void prepareToPlay (double sampleRateToUse, int)
    {
        sampleRate = sampleRateToUse;
    }

    /** Audio thread: the average of all channels, as the original's. */
    void pushSamples (const juce::AudioBuffer<float>& buffer) noexcept
    {
        const auto gain = 1.0f / (float) buffer.getNumChannels();
        auto position = writePosition.load (std::memory_order_relaxed);

        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            auto sum = 0.0f;
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                sum += buffer.getReadPointer (ch)[i] * gain;
            samples[position++ % size].store (sum, std::memory_order_relaxed);
        }

        writePosition.store (position, std::memory_order_release);
    }

    /** Main thread: what came since `position`, at most the last half of the buffer. */
    void read (juce::uint32& position, std::vector<float>& destination) const
    {
        const auto end = writePosition.load (std::memory_order_acquire);
        if (end - position > size / 2)
            position = end - size / 2;

        destination.clear();
        while (position != end)
            destination.push_back (samples[position++ % size].load (std::memory_order_relaxed));
    }

    juce::uint32 getPosition() const noexcept { return writePosition.load (std::memory_order_acquire); }
    double getSampleRate() const noexcept { return sampleRate.load(); }

private:
    static constexpr juce::uint32 size = 1 << 15; // a power of two: the position overflows
    std::vector<std::atomic<float>> samples = std::vector<std::atomic<float>> (size);
    std::atomic<juce::uint32> writePosition { 0 };
    std::atomic<double> sampleRate { 0.0 };
};

class MagicProcessorState final
{
public:
    MagicProcessorState (juce::AudioProcessor&, juce::AudioProcessorValueTreeState& stateToUse) : state (stateToUse) {}

    template <typename Object>
    Object* createAndAddObject (const juce::Identifier&)
    {
        auto object = std::make_shared<Object>();
        objects.push_back (object);
        return object.get();
    }

    void processMidiBuffer (juce::MidiBuffer& buffer, int numSamples, bool injectIndirectEvents = true)
    {
        getKeyboardState().processNextMidiBuffer (buffer, 0, numSamples, injectIndirectEvents);
    }

    juce::MidiKeyboardState& getKeyboardState() { return keyboardState; }

    /** Part of the state, with the names of the original's. */
    void setLastEditorSize (int width, int height)
    {
        auto node = state.state.getOrCreateChildWithName ("last-size", nullptr);
        node.setProperty ("width", width, nullptr);
        node.setProperty ("height", height, nullptr);
    }

private:
    juce::AudioProcessorValueTreeState& state;
    juce::MidiKeyboardState keyboardState;
    std::vector<std::shared_ptr<void>> objects;
};
} // namespace foleys
