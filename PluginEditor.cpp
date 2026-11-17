#include "PluginEditor.h"

ChordaCityAudioProcessorEditor::ChordaCityAudioProcessorEditor(ChordaCityAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{

    // Setup Root Selector
    for (size_t i = 0; i < ChordaCity::KEY_ROOTS.size(); ++i)
        rootSelector.addItem(ChordaCity::KEY_ROOTS[i].name, (int)i + 1);
    rootSelector.setSelectedId(1);
    rootSelector.onChange = [this]() {
        selectedRootIndex = rootSelector.getSelectedId() - 1;
        updateChordPads();
        setSize(720, 520);
    };
    addAndMakeVisible(rootSelector);

    // Setup Inversion Selector
    inversionSelector.addItem("Root Position", 1);
    inversionSelector.addItem("1st Inversion", 2);
    inversionSelector.addItem("2nd Inversion", 3);
    inversionSelector.addItem("3rd Inversion", 4);
    inversionSelector.setSelectedId(1);
    inversionSelector.onChange = [this]() {
        selectedInversion = inversionSelector.getSelectedId() - 1;
        updateChordPads();
    };
    addAndMakeVisible(inversionSelector);

    // Setup Progression Presets Dropdown with Genre Headers
    const auto& presets = ChordaCity::getPresetLibrary();
    std::string lastGenre = "";

    for (size_t i = 0; i < presets.size(); ++i)
    {
        // Add a bold non-selectable genre header whenever the category changes
        if (presets[i].category != lastGenre)
        {
            lastGenre = presets[i].category;
            presetSelector.getRootMenu()->addSectionHeader(lastGenre);
        }

        // Add the preset item (ID = index + 1)
        presetSelector.addItem(presets[i].title, (int)i + 1);
    }

    presetSelector.setSelectedId(1);
    addAndMakeVisible(presetSelector);

    // Preset Actions
    loadPresetButton.onClick = [this]() {
        int idx = presetSelector.getSelectedId() - 1;
        const auto& allPresets = ChordaCity::getPresetLibrary();
        if (idx >= 0 && idx < (int)allPresets.size() && !allPresets[idx].chords.empty())
            audioProcessor.triggerChordNotes(allPresets[idx].chords[0].midiNotes);
    };
    addAndMakeVisible(loadPresetButton);

    // Drag Preset Button
    dragPresetButton.addMouseListener(this, false);
    addAndMakeVisible(dragPresetButton);

    stopButton.onClick = [this]() { audioProcessor.stopAllNotes(); };
    addAndMakeVisible(stopButton);

    // Generate Bank 1 (Standard) Buttons
    for (const auto& formula : ChordaCity::STANDARD_CHORDS)
    {
        auto btn = std::make_unique<ChordPadButton>();
        btn->setButtonText(formula.symbol);
        btn->addMouseListener(this, true);
        addAndMakeVisible(btn.get());
        standardPadButtons.push_back(std::move(btn));
    }

    // Generate Bank 2 (Complex) Buttons
    for (const auto& formula : ChordaCity::COMPLEX_CHORDS)
    {
        auto btn = std::make_unique<ChordPadButton>();
        btn->setButtonText(formula.symbol);
        btn->addMouseListener(this, true);
        addAndMakeVisible(btn.get());
        complexPadButtons.push_back(std::move(btn));
    }

    updateChordPads();
}

ChordaCityAudioProcessorEditor::~ChordaCityAudioProcessorEditor()
{
    audioProcessor.stopAllNotes();
}

void ChordaCityAudioProcessorEditor::mouseDown(const juce::MouseEvent& event)
{
    isDraggingFile = false;

    if (auto* pad = dynamic_cast<ChordPadButton*>(event.eventComponent))
    {
        audioProcessor.triggerChordNotes(pad->notes);
    }
}

void ChordaCityAudioProcessorEditor::mouseDrag(const juce::MouseEvent& event)
{
    if (isDraggingFile || event.getDistanceFromDragStart() < 6)
        return;

    if (auto* pad = dynamic_cast<ChordPadButton*>(event.eventComponent))
    {
        isDraggingFile = true;
        juce::File midiFile = createTempMidiFile(pad->notes, pad->chordTitle);
        if (midiFile.existsAsFile())
            performExternalDragDropOfFiles({ midiFile.getFullPathName() }, false);
    }
    else if (event.eventComponent == &dragPresetButton)
    {
        isDraggingFile = true;
        int idx = presetSelector.getSelectedId() - 1;
        const auto& allPresets = ChordaCity::getPresetLibrary();
        if (idx >= 0 && idx < (int)allPresets.size())
        {
            juce::File midiFile = createTempSequenceMidiFile(allPresets[idx]);
            if (midiFile.existsAsFile())
                performExternalDragDropOfFiles({ midiFile.getFullPathName() }, false);
        }
    }
}

void ChordaCityAudioProcessorEditor::updateChordPads()
{
    int rootMidi = ChordaCity::KEY_ROOTS[selectedRootIndex].rootMidi;

    for (size_t i = 0; i < standardPadButtons.size(); ++i)
    {
        const auto& formula = ChordaCity::STANDARD_CHORDS[i];
        std::vector<int> notes;
        for (int semi : formula.semitones) notes.push_back(rootMidi + semi);
        notes = ChordaCity::applyInversion(notes, selectedInversion);

        standardPadButtons[i]->notes = notes;
        standardPadButtons[i]->chordTitle = ChordaCity::KEY_ROOTS[selectedRootIndex].name + " " + formula.symbol;
        standardPadButtons[i]->setTooltip(formula.name + " (" + formula.description + ")");
    }

    for (size_t i = 0; i < complexPadButtons.size(); ++i)
    {
        const auto& formula = ChordaCity::COMPLEX_CHORDS[i];
        std::vector<int> notes;
        for (int semi : formula.semitones) notes.push_back(rootMidi + semi);
        notes = ChordaCity::applyInversion(notes, selectedInversion);

        complexPadButtons[i]->notes = notes;
        complexPadButtons[i]->chordTitle = ChordaCity::KEY_ROOTS[selectedRootIndex].name + " " + formula.symbol;
        complexPadButtons[i]->setTooltip(formula.name + " (" + formula.description + ")");
    }
}

juce::File ChordaCityAudioProcessorEditor::createTempMidiFile(const std::vector<int>& notes, const juce::String& name)
{
    juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory);
    juce::String safeName = juce::File::createLegalFileName(name.replaceCharacter(' ', '_')) + ".mid";
    juce::File midiFile = tempDir.getChildFile(safeName);
    midiFile.deleteFile();

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote(480);

    juce::MidiMessageSequence track;
    for (int note : notes)
    {
        track.addEvent(juce::MidiMessage::noteOn(1, note, (uint8_t)100), 0);
        track.addEvent(juce::MidiMessage::noteOff(1, note, (uint8_t)0), 480 * 4);
    }
    track.updateMatchedPairs();
    mf.addTrack(track);

    juce::FileOutputStream fos(midiFile);
    if (fos.openedOk())
    {
        mf.writeTo(fos);
        fos.flush();
    }
    return midiFile;
}

juce::File ChordaCityAudioProcessorEditor::createTempSequenceMidiFile(const ChordaCity::SequencePreset& seq)
{
    juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory);
    juce::File midiFile = tempDir.getChildFile(juce::File::createLegalFileName(seq.title) + ".mid");
    midiFile.deleteFile();

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote(480);

    juce::MidiMessageSequence track;
    double currentTick = 0;

    for (const auto& chord : seq.chords)
    {
        double lengthTicks = chord.durationBeats * 480.0;
        for (int note : chord.midiNotes)
        {
            track.addEvent(juce::MidiMessage::noteOn(1, note, (uint8_t)100), currentTick);
            track.addEvent(juce::MidiMessage::noteOff(1, note, (uint8_t)0), currentTick + lengthTicks - 10);
        }
        currentTick += lengthTicks;
    }
    track.updateMatchedPairs();
    mf.addTrack(track);

    juce::FileOutputStream fos(midiFile);
    if (fos.openedOk())
    {
        mf.writeTo(fos);
        fos.flush();
    }
    return midiFile;
}

void ChordaCityAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0b1120));

    g.setColour(juce::Colour(0xff38bdf8));
    g.setFont(juce::Font(18.0f, juce::Font::bold));
    g.drawText("ChordaCity VST3  |  MuLab 10 Chord & Sequence Dropper", 16, 12, 600, 24, juce::Justification::left);

    g.setFont(juce::Font(11.0f, juce::Font::plain));
    g.setColour(juce::Colours::lightgrey);
    g.drawText("Left-Click = Audition via MuLab synth  |  Click-and-Drag = Drop MIDI onto Piano Roll / Track", 16, 36, 680, 18, juce::Justification::left);

    g.setFont(juce::Font(12.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xff94a3b8));
    g.drawText("BANK 1: STANDARD CHORDS", 16, 130, 320, 20, juce::Justification::left);
    g.drawText("BANK 2: COMPLEX & EXTENSIONS", 368, 130, 320, 20, juce::Justification::left);
}

void ChordaCityAudioProcessorEditor::resized()
{
    int top = 65;
    rootSelector.setBounds(16, top, 140, 28);
    inversionSelector.setBounds(164, top, 120, 28);
    presetSelector.setBounds(294, top, 210, 28);
    loadPresetButton.setBounds(510, top, 90, 28);
    stopButton.setBounds(608, top, 96, 28);

    dragPresetButton.setBounds(294, top + 34, 210, 24);

    int padTop = 155;
    int padW = 78;
    int padH = 46;
    int gap = 6;

    for (size_t i = 0; i < standardPadButtons.size(); ++i)
    {
        int col = (int)i % 4;
        int row = (int)i / 4;
        standardPadButtons[i]->setBounds(16 + col * (padW + gap), padTop + row * (padH + gap), padW, padH);
    }

    for (size_t i = 0; i < complexPadButtons.size(); ++i)
    {
        int col = (int)i % 4;
        int row = (int)i / 4;
        complexPadButtons[i]->setBounds(368 + col * (padW + gap), padTop + row * (padH + gap), padW, padH);
    }
}
