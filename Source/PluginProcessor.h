#pragma once
#include <JuceHeader.h>
#include "Notes.h"

class CadernoProcessor : public juce::AudioProcessor,
                         public juce::ChangeBroadcaster
{
public:
    CadernoProcessor();
    ~CadernoProcessor() override = default;

    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- notas (todas as funcoes sao seguras entre threads) ---
    std::vector<Note> getNotes() const;               // ordenadas por tempo
    void addNote (double timeSec, const juce::String& text);
    void addNotes (const std::vector<Note>& list);
    void setDone (juce::int64 id, bool done);
    void setText (juce::int64 id, const juce::String& text);
    void setTime (juce::int64 id, double timeSec);
    void removeNote (juce::int64 id);
    void clearDone();

    juce::String getProjectName() const;
    void setProjectName (const juce::String& name);

    // tempo atual da DAW
    std::atomic<double> playheadSec { 0.0 };
    std::atomic<bool> isPlaying { false };
    std::atomic<bool> hasPlayhead { false };

private:
    void changed();

    mutable juce::CriticalSection lock;
    std::vector<Note> notesList;
    juce::String projectName;
    juce::int64 nextId = 1;

    JUCE_DECLARE_WEAK_REFERENCEABLE (CadernoProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CadernoProcessor)
};
