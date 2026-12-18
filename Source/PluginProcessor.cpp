#include "PluginProcessor.h"
#include "PluginEditor.h"

CadernoProcessor::CadernoProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

bool CadernoProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void CadernoProcessor::processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&)
{
    // O audio passa intacto (nenhuma amostra e alterada). So lemos o tempo da DAW.
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto t = pos->getTimeInSeconds())
            {
                playheadSec.store (juce::jmax (0.0, *t));
                hasPlayhead.store (true);
            }
            isPlaying.store (pos->getIsPlaying());
        }
    }
}

//==============================================================================
void CadernoProcessor::changed()
{
    // avisa a interface (sempre na thread de mensagens)
    if (juce::MessageManager::getInstanceWithoutCreating() != nullptr)
        sendChangeMessage();
}

std::vector<Note> CadernoProcessor::getNotes() const
{
    std::vector<Note> copy;
    {
        const juce::ScopedLock sl (lock);
        copy = notesList;
    }
    std::stable_sort (copy.begin(), copy.end(), [] (const Note& a, const Note& b)
    {
        if (a.timeSec < 0.0 && b.timeSec >= 0.0) return false;
        if (b.timeSec < 0.0 && a.timeSec >= 0.0) return true;
        return a.timeSec < b.timeSec;
    });
    return copy;
}

void CadernoProcessor::addNote (double timeSec, const juce::String& text)
{
    if (text.trim().isEmpty()) return;
    {
        const juce::ScopedLock sl (lock);
        Note n;
        n.id = nextId++;
        n.timeSec = timeSec;
        n.text = text.trim();
        notesList.push_back (n);
    }
    changed();
}

void CadernoProcessor::addNotes (const std::vector<Note>& list)
{
    {
        const juce::ScopedLock sl (lock);
        for (auto n : list)
        {
            if (n.text.trim().isEmpty()) continue;
            n.id = nextId++;
            notesList.push_back (n);
        }
    }
    changed();
}

void CadernoProcessor::setDone (juce::int64 id, bool done)
{
    {
        const juce::ScopedLock sl (lock);
        for (auto& n : notesList) if (n.id == id) n.done = done;
    }
    changed();
}

void CadernoProcessor::setText (juce::int64 id, const juce::String& text)
{
    {
        const juce::ScopedLock sl (lock);
        for (auto& n : notesList) if (n.id == id) n.text = text.trim();
    }
    changed();
}

void CadernoProcessor::setTime (juce::int64 id, double timeSec)
{
    {
        const juce::ScopedLock sl (lock);
        for (auto& n : notesList) if (n.id == id) n.timeSec = timeSec;
    }
    changed();
}

void CadernoProcessor::removeNote (juce::int64 id)
{
    {
        const juce::ScopedLock sl (lock);
        notesList.erase (std::remove_if (notesList.begin(), notesList.end(),
                                         [id] (const Note& n) { return n.id == id; }), notesList.end());
    }
    changed();
}

void CadernoProcessor::clearDone()
{
    {
        const juce::ScopedLock sl (lock);
        notesList.erase (std::remove_if (notesList.begin(), notesList.end(),
                                         [] (const Note& n) { return n.done; }), notesList.end());
    }
    changed();
}

juce::String CadernoProcessor::getProjectName() const
{
    const juce::ScopedLock sl (lock);
    return projectName;
}

void CadernoProcessor::setProjectName (const juce::String& name)
{
    const juce::ScopedLock sl (lock);
    projectName = name;
}

//==============================================================================
// As notas ficam salvas DENTRO do projeto da DAW
void CadernoProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement root ("CADERNO");
    root.setAttribute ("version", 1);
    {
        const juce::ScopedLock sl (lock);
        root.setAttribute ("project", projectName);
        for (auto& n : notesList)
        {
            auto* e = root.createNewChildElement ("NOTE");
            e->setAttribute ("time", n.timeSec);
            e->setAttribute ("done", n.done ? 1 : 0);
            e->setAttribute ("text", n.text);
        }
    }
    copyXmlToBinary (root, destData);
}

void CadernoProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName ("CADERNO"))
        return;

    {
        const juce::ScopedLock sl (lock);
        notesList.clear();
        projectName = xml->getStringAttribute ("project");
        for (auto* e : xml->getChildWithTagNameIterator ("NOTE"))
        {
            Note n;
            n.id = nextId++;
            n.timeSec = e->getDoubleAttribute ("time", -1.0);
            n.done = e->getIntAttribute ("done") != 0;
            n.text = e->getStringAttribute ("text");
            notesList.push_back (n);
        }
    }
    juce::MessageManager::callAsync ([safe = juce::WeakReference<CadernoProcessor> (this)]
    {
        if (safe != nullptr) safe->sendChangeMessage();
    });
}

juce::AudioProcessorEditor* CadernoProcessor::createEditor()
{
    return new CadernoEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CadernoProcessor();
}
