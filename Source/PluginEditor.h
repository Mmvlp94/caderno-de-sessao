#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../MNKit/MNKit.h"

class CadernoEditor;

// Uma linha da lista de notas
class NoteRow : public juce::Component
{
public:
    explicit NoteRow (CadernoEditor& e);
    void setNote (const Note& n, bool isNow);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { repaint(); }

private:
    CadernoEditor& editor;
    Note note;
    bool now = false;
    juce::Label text;
    juce::Rectangle<int> checkArea, timeArea, deleteArea;
};

class CadernoEditor : public juce::AudioProcessorEditor,
                      private juce::ListBoxModel,
                      private juce::ChangeListener,
                      private juce::Timer
{
public:
    explicit CadernoEditor (CadernoProcessor&);
    ~CadernoEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    CadernoProcessor& proc;

private:
    friend class NoteRow;

    // ListBoxModel
    int getNumRows() override { return (int) visible.size(); }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override {}
    juce::Component* refreshComponentForRow (int row, bool, juce::Component* existing) override;

    void changeListenerCallback (juce::ChangeBroadcaster*) override { reload(); }
    void timerCallback() override;

    void reload();
    void addFromInput();
    void setFilter (int f);
    void showStatus (const juce::String& s);
    bool isNow (const Note& n) const;

    mn::LookAndFeel lnf;

    juce::TextEditor projectField, input;
    juce::TextButton addButton { "ADICIONAR" };
    juce::TextButton filterAll { "TODAS" }, filterOpen { "PENDENTES" }, filterDone { "FEITAS" };
    juce::TextButton clearDone { "LIMPAR FEITAS" };
    juce::TextButton copyButton { "COPIAR LISTA" };
    juce::TextButton pasteButton { "COLAR DO WHATSAPP" };
    juce::ListBox list { "notes", this };

    std::vector<Note> all, visible;
    int filter = 0;
    juce::String status;
    juce::uint32 statusTime = 0;

    juce::Rectangle<int> clockArea, counterArea, listArea, statusArea, inputChip;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CadernoEditor)
};
