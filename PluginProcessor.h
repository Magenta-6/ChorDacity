#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <mutex>

class ChordaCityAudioProcessor : public juce::AudioProcessor
{
public:
    ChordaCityAudioProcessor();
    ~ChordaCityAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ChordaCity-VST3"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // UI Triggered Live Audition
    void triggerChordNotes(const std::vector<int>& notes, uint8_t velocity = 100);
    void stopAllNotes();

private:
    std::mutex midiMutex;
    std::vector<juce::MidiMessage> pendingMidiMessages;
    std::vector<int> activeNotes;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordaCityAudioProcessor)
};
