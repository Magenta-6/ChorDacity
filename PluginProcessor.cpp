#include "PluginProcessor.h"
#include "PluginEditor.h"

ChordaCityAudioProcessor::ChordaCityAudioProcessor()
    : AudioProcessor(BusesProperties()) // Pure MIDI Effect VST3 (no audio buses)
{
}

void ChordaCityAudioProcessor::prepareToPlay(double, int)
{
    stopAllNotes();
}

void ChordaCityAudioProcessor::releaseResources()
{
    stopAllNotes();
}

void ChordaCityAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    buffer.clear();
    std::lock_guard<std::mutex> lock(midiMutex);

    for (const auto& msg : pendingMidiMessages)
    {
        midiMessages.addEvent(msg, 0);
    }
    pendingMidiMessages.clear();
}

void ChordaCityAudioProcessor::triggerChordNotes(const std::vector<int>& notes, uint8_t velocity)
{
    std::lock_guard<std::mutex> lock(midiMutex);

    for (int note : activeNotes)
    {
        pendingMidiMessages.push_back(juce::MidiMessage::noteOff(1, note, (uint8_t)0));
    }
    activeNotes.clear();

    for (int note : notes)
    {
        pendingMidiMessages.push_back(juce::MidiMessage::noteOn(1, note, velocity));
        activeNotes.push_back(note);
    }
}

void ChordaCityAudioProcessor::stopAllNotes()
{
    std::lock_guard<std::mutex> lock(midiMutex);
    for (int note : activeNotes)
    {
        pendingMidiMessages.push_back(juce::MidiMessage::noteOff(1, note, (uint8_t)0));
    }
    activeNotes.clear();
}

void ChordaCityAudioProcessor::getStateInformation(juce::MemoryBlock&) {}
void ChordaCityAudioProcessor::setStateInformation(const void*, int) {}

juce::AudioProcessorEditor* ChordaCityAudioProcessor::createEditor()
{
    return new ChordaCityAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChordaCityAudioProcessor();
}
