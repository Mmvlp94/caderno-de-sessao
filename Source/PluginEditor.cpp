#include "PluginEditor.h"

using namespace mn;

static juce::String utf8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

//==============================================================================
NoteRow::NoteRow (CadernoEditor& e) : editor (e)
{
    text.setEditable (false, true, false);
    text.setFont (body (14.5f));
    text.setColour (juce::Label::textColourId, colours::cream);
    text.setColour (juce::Label::textWhenEditingColourId, colours::cream);
    text.setColour (juce::Label::backgroundWhenEditingColourId, colours::panel.brighter (0.1f));
    text.setColour (juce::Label::outlineWhenEditingColourId, colours::gold);
    text.setInterceptsMouseClicks (true, false);
    text.onTextChange = [this]
    {
        if (text.getText().trim().isEmpty())
            editor.proc.removeNote (note.id);
        else
            editor.proc.setText (note.id, text.getText());
    };
    addAndMakeVisible (text);
    setRepaintsOnMouseActivity (true);
}

void NoteRow::setNote (const Note& n, bool isNow)
{
    const bool changed = n.id != note.id || n.text != note.text || n.done != note.done
                      || n.timeSec != note.timeSec || isNow != now;
    note = n;
    now = isNow;
    if (! text.isBeingEdited())
        text.setText (note.text, juce::dontSendNotification);
    text.setColour (juce::Label::textColourId, note.done ? colours::cream.withAlpha (0.38f) : colours::cream);
    if (changed) repaint();
}

void NoteRow::paint (juce::Graphics& g)
{
    using namespace colours;
    auto r = getLocalBounds().toFloat().reduced (0.0f, 3.0f);
    const bool hover = isMouseOver (true);

    g.setColour (now ? gold.withAlpha (0.12f) : (hover ? panel.brighter (0.08f) : panel));
    g.fillRoundedRectangle (r, 8.0f);
    if (now)
    {
        g.setColour (gold);
        g.fillRoundedRectangle (r.withWidth (3.0f), 1.5f);
    }

    // checkbox redondo
    auto c = checkArea.toFloat().withSizeKeepingCentre (20.0f, 20.0f);
    if (note.done)
    {
        g.setColour (gold);
        g.fillEllipse (c);
        juce::Path tick;
        tick.startNewSubPath (c.getX() + 5.5f, c.getCentreY() + 0.5f);
        tick.lineTo (c.getX() + 8.8f, c.getCentreY() + 3.8f);
        tick.lineTo (c.getRight() - 5.0f, c.getY() + 6.5f);
        g.setColour (dark);
        g.strokePath (tick, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    else
    {
        g.setColour (gold.withAlpha (0.7f));
        g.drawEllipse (c.reduced (0.75f), 1.5f);
    }

    // tempo
    auto chip = timeArea.toFloat().withSizeKeepingCentre ((float) timeArea.getWidth() - 8.0f, 24.0f);
    g.setColour (note.timeSec >= 0 ? gold.withAlpha (note.done ? 0.08f : 0.16f) : track);
    g.fillRoundedRectangle (chip, 12.0f);
    g.setColour (note.timeSec >= 0 ? gold.withAlpha (note.done ? 0.5f : 1.0f) : cream.withAlpha (0.4f));
    g.setFont (bodySemi (13.0f));
    g.drawText (notes::formatTime (note.timeSec), chip, juce::Justification::centred);

    // apagar (aparece no hover)
    if (hover)
    {
        auto d = deleteArea.toFloat().withSizeKeepingCentre (12.0f, 12.0f);
        g.setColour (cream.withAlpha (0.55f));
        g.drawLine ({ d.getTopLeft(), d.getBottomRight() }, 1.6f);
        g.drawLine ({ d.getTopRight(), d.getBottomLeft() }, 1.6f);
    }
}

void NoteRow::resized()
{
    auto r = getLocalBounds().reduced (10, 3);
    checkArea = r.removeFromLeft (30);
    timeArea = r.removeFromLeft (78);
    deleteArea = r.removeFromRight (32);
    text.setBounds (r.reduced (6, 4));
}

void NoteRow::mouseUp (const juce::MouseEvent& e)
{
    if (checkArea.contains (e.getPosition()))
        editor.proc.setDone (note.id, ! note.done);
    else if (deleteArea.contains (e.getPosition()))
        editor.proc.removeNote (note.id);
}

//==============================================================================
CadernoEditor::CadernoEditor (CadernoProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    auto styleField = [] (juce::TextEditor& t, const juce::String& hint, float size)
    {
        t.setFont (body (size));
        t.setTextToShowWhenEmpty (hint, colours::cream.withAlpha (0.35f));
        t.setIndents (12, (int) ((34 - size) * 0.5f));
        t.setJustification (juce::Justification::centredLeft);
    };

    styleField (projectField, utf8 ("Cliente / m\xc3\xbasica"), 15.0f);
    projectField.setText (proc.getProjectName(), false);
    projectField.onTextChange = [this] { proc.setProjectName (projectField.getText()); };
    addAndMakeVisible (projectField);

    styleField (input, utf8 ("Escreva o coment\xc3\xa1rio do cliente e aperte Enter"), 15.0f);
    input.onReturnKey = [this] { addFromInput(); };
    addAndMakeVisible (input);

    addButton.onClick = [this] { addFromInput(); };
    addAndMakeVisible (addButton);

    for (auto* b : { &filterAll, &filterOpen, &filterDone })
        addAndMakeVisible (b);
    filterAll.onClick  = [this] { setFilter (0); };
    filterOpen.onClick = [this] { setFilter (1); };
    filterDone.onClick = [this] { setFilter (2); };

    clearDone.onClick = [this]
    {
        proc.clearDone();
        showStatus ("Notas feitas removidas");
    };
    addAndMakeVisible (clearDone);

    copyButton.onClick = [this]
    {
        juce::SystemClipboard::copyTextToClipboard (notes::toText (proc.getProjectName(), proc.getNotes()));
        showStatus (utf8 ("Lista copiada. \xc3\x89 s\xc3\xb3 colar no WhatsApp do cliente."));
    };
    addAndMakeVisible (copyButton);

    pasteButton.onClick = [this]
    {
        auto parsed = notes::parsePasted (juce::SystemClipboard::getTextFromClipboard());
        if (parsed.empty())
        {
            showStatus (utf8 ("Nada para colar. Copie a mensagem do cliente primeiro."));
            return;
        }
        int withTime = 0;
        for (auto& n : parsed) if (n.timeSec >= 0) ++withTime;
        proc.addNotes (parsed);
        showStatus (juce::String ((int) parsed.size()) + utf8 (" notas coladas (") + juce::String (withTime) + " com tempo)");
    };
    addAndMakeVisible (pasteButton);

    list.setRowHeight (50);
    list.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    list.setOutlineThickness (0);
    addAndMakeVisible (list);

    proc.addChangeListener (this);
    setFilter (0);
    reload();

    setSize (840, 620);
    startTimerHz (15);
}

CadernoEditor::~CadernoEditor()
{
    stopTimer();
    proc.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

void CadernoEditor::setFilter (int f)
{
    filter = f;
    filterAll.setToggleState (f == 0, juce::dontSendNotification);
    filterOpen.setToggleState (f == 1, juce::dontSendNotification);
    filterDone.setToggleState (f == 2, juce::dontSendNotification);
    reload();
}

void CadernoEditor::reload()
{
    all = proc.getNotes();
    visible.clear();
    for (auto& n : all)
        if (filter == 0 || (filter == 1 && ! n.done) || (filter == 2 && n.done))
            visible.push_back (n);

    if (! projectField.hasKeyboardFocus (true) && projectField.getText() != proc.getProjectName())
        projectField.setText (proc.getProjectName(), false);

    list.updateContent();
    list.repaint();
    repaint (counterArea);
    repaint (listArea);
}

void CadernoEditor::addFromInput()
{
    const auto txt = input.getText().trim();
    if (txt.isEmpty()) return;
    const double t = proc.hasPlayhead.load() ? proc.playheadSec.load() : -1.0;
    proc.addNote (t, txt);
    input.clear();
    showStatus (utf8 ("Nota adicionada em ") + notes::formatTime (t));
}

void CadernoEditor::showStatus (const juce::String& s)
{
    status = s;
    statusTime = juce::Time::getMillisecondCounter();
    repaint (statusArea);
}

bool CadernoEditor::isNow (const Note& n) const
{
    if (! proc.isPlaying.load() || n.timeSec < 0) return false;
    const double t = proc.playheadSec.load();
    return t >= n.timeSec - 0.5 && t <= n.timeSec + 4.0;
}

juce::Component* CadernoEditor::refreshComponentForRow (int row, bool, juce::Component* existing)
{
    auto* r = dynamic_cast<NoteRow*> (existing);
    if (row < 0 || row >= (int) visible.size())
    {
        delete existing;
        return nullptr;
    }
    if (r == nullptr)
    {
        delete existing;
        r = new NoteRow (*this);
    }
    r->setNote (visible[(size_t) row], isNow (visible[(size_t) row]));
    return r;
}

void CadernoEditor::timerCallback()
{
    repaint (clockArea);
    repaint (inputChip);

    // destaca as notas do trecho que esta tocando
    for (int i = 0; i < (int) visible.size(); ++i)
        if (auto* r = dynamic_cast<NoteRow*> (list.getComponentForRowNumber (i)))
            r->setNote (visible[(size_t) i], isNow (visible[(size_t) i]));

    if (status.isNotEmpty() && juce::Time::getMillisecondCounter() - statusTime > 4000)
    {
        status.clear();
        repaint (statusArea);
    }
}

void CadernoEditor::paint (juce::Graphics& g)
{
    using namespace colours;
    drawBackground (g, getLocalBounds());
    drawHeader (g, getLocalBounds().removeFromTop (78), utf8 ("CADERNO DE SESS\xc3\x83O"), "v1.0");

    // relogio
    drawPanel (g, clockArea.toFloat());
    {
        auto r = clockArea.reduced (18, 10);
        const bool playing = proc.isPlaying.load();
        const double t = proc.hasPlayhead.load() ? proc.playheadSec.load() : -1.0;
        g.setColour (gold);
        g.setFont (title (58.0f));
        g.drawText (notes::formatTime (t), r.removeFromTop (60), juce::Justification::centredLeft);
        auto st = r.removeFromTop (20);
        g.setColour (playing ? gold : cream.withAlpha (0.35f));
        g.fillEllipse ((float) st.getX() + 1.0f, (float) st.getCentreY() - 4.0f, 8.0f, 8.0f);
        drawCaption (g, st.withTrimmedLeft (16), playing ? "TOCANDO" : "PARADO", juce::Justification::centredLeft);
    }

    // progresso
    {
        int done = 0;
        for (auto& n : all) if (n.done) ++done;
        auto r = counterArea;
        drawCaption (g, r.removeFromTop (16), "PROGRESSO", juce::Justification::centredLeft);
        g.setColour (cream);
        g.setFont (bodySemi (15.0f));
        g.drawText (juce::String (done) + " de " + juce::String ((int) all.size()) + utf8 (" feitas"),
                    r.removeFromTop (24), juce::Justification::centredLeft);
        auto bar = r.removeFromTop (6).toFloat().withTrimmedTop (2.0f);
        g.setColour (track);
        g.fillRoundedRectangle (bar, 2.0f);
        if (! all.empty())
        {
            g.setColour (gold);
            g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (float) done / (float) all.size()), 2.0f);
        }
    }

    // tempo que a nova nota vai receber
    {
        auto chip = inputChip.toFloat().reduced (0.0f, 4.0f);
        g.setColour (gold.withAlpha (0.16f));
        g.fillRoundedRectangle (chip, chip.getHeight() * 0.5f);
        g.setColour (gold);
        g.setFont (bodySemi (14.0f));
        g.drawText (notes::formatTime (proc.hasPlayhead.load() ? proc.playheadSec.load() : -1.0), chip, juce::Justification::centred);
    }

    // estado vazio
    if (visible.empty())
    {
        g.setColour (cream.withAlpha (0.4f));
        g.setFont (body (14.0f));
        const auto msg = all.empty()
            ? utf8 ("Nenhuma nota ainda. Toque a m\xc3\xbasica, escreva o coment\xc3\xa1rio e aperte Enter.\nOu copie a mensagem do cliente e clique em COLAR DO WHATSAPP.")
            : utf8 ("Nenhuma nota neste filtro.");
        g.drawFittedText (msg, listArea.reduced (20), juce::Justification::centred, 3);
    }

    // mensagem de status
    if (status.isNotEmpty())
    {
        g.setColour (gold);
        g.setFont (body (13.0f));
        g.drawText (status, statusArea, juce::Justification::centredLeft);
    }
}

void CadernoEditor::resized()
{
    auto area = getLocalBounds().withTrimmedTop (102).withTrimmedBottom (20).reduced (28, 0);

    // topo: relogio | projeto + progresso
    auto top = area.removeFromTop (104);
    clockArea = top.removeFromLeft (230);
    top.removeFromLeft (20);
    auto right = top.reduced (0, 4);
    projectField.setBounds (right.removeFromTop (38));
    right.removeFromTop (10);
    counterArea = right;

    area.removeFromTop (18);

    // entrada de nota
    auto inputRow = area.removeFromTop (42);
    inputChip = inputRow.removeFromLeft (78);
    inputRow.removeFromLeft (10);
    addButton.setBounds (inputRow.removeFromRight (130));
    inputRow.removeFromRight (10);
    input.setBounds (inputRow);

    area.removeFromTop (16);

    // filtros
    auto filters = area.removeFromTop (32);
    for (auto* b : { &filterAll, &filterOpen, &filterDone })
    {
        b->setBounds (filters.removeFromLeft (110));
        filters.removeFromLeft (8);
    }
    clearDone.setBounds (filters.removeFromRight (140));

    area.removeFromTop (10);

    // rodape
    auto bottom = area.removeFromBottom (40);
    pasteButton.setBounds (bottom.removeFromRight (190));
    bottom.removeFromRight (10);
    copyButton.setBounds (bottom.removeFromRight (150));
    statusArea = bottom;

    area.removeFromBottom (12);
    listArea = area;
    list.setBounds (area);
}
