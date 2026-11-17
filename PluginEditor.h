#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "ChordData.h"

class ChordaCityAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       public juce::DragAndDropContainer
{
public:
    explicit ChordaCityAudioProcessorEditor(ChordaCityAudioProcessor&);
    ~ChordaCityAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;

private:
    ChordaCityAudioProcessor& audioProcessor;

    int selectedRootIndex = 0;   // D (Drop D) default
    int selectedInversion = 0;   // Root default
    bool isDraggingFile = false;

    juce::ComboBox rootSelector;
    juce::ComboBox inversionSelector;
    juce::ComboBox presetSelector;

    juce::TextButton loadPresetButton { "Audition Preset" };
    juce::TextButton dragPresetButton { "Drag Progression to MuLab" };
    juce::TextButton stopButton { "All Notes Off" };

    struct ChordPadButton : public juce::TextButton
    {
        std::vector<int> notes;
        std::string chordTitle;
    };

    std::vector<std::unique_ptr<ChordPadButton>> standardPadButtons;
    std::vector<std::unique_ptr<ChordPadButton>> complexPadButtons;

    void updateChordPads();
    juce::File createTempMidiFile(const std::vector<int>& notes, const juce::String& name);
    juce::File createTempSequenceMidiFile(const ChordaCity::SequencePreset& seq);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordaCityAudioProcessorEditor)
};
