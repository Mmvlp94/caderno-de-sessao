#pragma once
#include <JuceHeader.h>

// Uma nota do cliente presa ao tempo da musica
struct Note
{
    juce::int64 id = 0;
    double timeSec = -1.0;   // -1 = sem tempo
    juce::String text;
    bool done = false;
};

namespace notes
{
    // "0:45", "1:02:10"
    inline juce::String formatTime (double t)
    {
        if (t < 0.0) return "--:--";
        const int total = (int) std::floor (t + 0.0001);
        const int h = total / 3600, m = (total / 60) % 60, s = total % 60;
        if (h > 0) return juce::String (h) + ":" + juce::String (m).paddedLeft ('0', 2) + ":" + juce::String (s).paddedLeft ('0', 2);
        return juce::String (m) + ":" + juce::String (s).paddedLeft ('0', 2);
    }

    // Le o tempo no inicio de uma linha: "0:45 texto", "[1:02] texto", "01:02:10 - texto", "1m20s texto"
    // Retorna o tempo em segundos (ou -1) e o texto restante.
    inline double parseLeadingTime (const juce::String& line, juce::String& rest)
    {
        auto s = line.trim();
        // remove marcadores comuns do inicio: "-", "*", "•", numeracao "1)" "1."
        while (s.startsWithChar ('-') || s.startsWithChar ('*') || s.startsWith (juce::String (juce::CharPointer_UTF8 ("\xe2\x80\xa2"))))
            s = s.substring (s.startsWithChar ('-') || s.startsWithChar ('*') ? 1 : 1).trimStart();

        auto stripPunct = [] (juce::String r)
        {
            r = r.trimStart();
            while (r.startsWithChar ('-') || r.startsWithChar (':') || r.startsWithChar (']') || r.startsWithChar (')')
                   || r.startsWith (juce::String (juce::CharPointer_UTF8 ("\xe2\x80\x93"))) || r.startsWith (juce::String (juce::CharPointer_UTF8 ("\xe2\x80\x94"))))
                r = r.substring (1).trimStart();
            return r;
        };

        int i = 0;
        if (s.startsWithChar ('[') || s.startsWithChar ('(')) i = 1;

        // formato h:mm:ss ou m:ss
        int parts[3] = { 0, 0, 0 };
        int numParts = 0, j = i;
        while (numParts < 3)
        {
            int start = j;
            while (j < s.length() && juce::CharacterFunctions::isDigit (s[j])) ++j;
            if (j == start || j - start > 2) break;
            parts[numParts++] = s.substring (start, j).getIntValue();
            if (j < s.length() && s[j] == ':') { ++j; continue; }
            break;
        }

        if (numParts >= 2 && (j >= s.length() || ! juce::CharacterFunctions::isDigit (s[j])))
        {
            double t = numParts == 2 ? parts[0] * 60.0 + parts[1]
                                     : parts[0] * 3600.0 + parts[1] * 60.0 + parts[2];
            rest = stripPunct (s.substring (j));
            return t;
        }

        // formato 1m20s / 1m / 45s
        {
            int k = i, mins = -1, secs = -1;
            int start = k;
            while (k < s.length() && juce::CharacterFunctions::isDigit (s[k])) ++k;
            if (k > start && k < s.length() && (s[k] == 'm' || s[k] == 'M'))
            {
                mins = s.substring (start, k).getIntValue(); ++k;
                int st2 = k;
                while (k < s.length() && juce::CharacterFunctions::isDigit (s[k])) ++k;
                if (k > st2 && k < s.length() && (s[k] == 's' || s[k] == 'S')) { secs = s.substring (st2, k).getIntValue(); ++k; }
                else k = st2;
            }
            else if (k > start && k < s.length() && (s[k] == 's' || s[k] == 'S'))
            {
                secs = s.substring (start, k).getIntValue(); ++k;
            }
            if ((mins >= 0 || secs >= 0) && (k >= s.length() || ! juce::CharacterFunctions::isLetterOrDigit (s[k])))
            {
                rest = stripPunct (s.substring (k));
                return juce::jmax (0, mins) * 60.0 + juce::jmax (0, secs);
            }
        }

        rest = s;
        return -1.0;
    }

    // Converte um texto colado (WhatsApp, e-mail) em notas: uma por linha nao vazia
    inline std::vector<Note> parsePasted (const juce::String& text)
    {
        std::vector<Note> out;
        juce::StringArray lines;
        lines.addLines (text);
        for (auto& l : lines)
        {
            // ignora cabecalho de mensagem do WhatsApp: "[18/12 00:10] Fulano: ..."
            auto line = l.trim();
            if (line.startsWithChar ('[') && line.containsChar ('/') && line.indexOfChar (']') > 0 && line.indexOfChar (']') < 25)
            {
                auto after = line.substring (line.indexOfChar (']') + 1).trim();
                if (after.indexOfChar (':') > 0 && after.indexOfChar (':') < 30)
                    line = after.substring (after.indexOfChar (':') + 1).trim();
            }
            if (line.isEmpty()) continue;

            Note n;
            juce::String rest;
            n.timeSec = parseLeadingTime (line, rest);
            n.text = rest.isNotEmpty() ? rest : line;
            out.push_back (n);
        }
        return out;
    }

    inline juce::String toText (const juce::String& projectName, const std::vector<Note>& list)
    {
        juce::String s;
        if (projectName.isNotEmpty()) s << projectName << "\n";
        for (auto& n : list)
            s << (n.done ? juce::String (juce::CharPointer_UTF8 ("\xe2\x9c\x85 ")) : juce::String (juce::CharPointer_UTF8 ("\xe2\xac\x9c ")))
              << (n.timeSec >= 0 ? formatTime (n.timeSec) + " - " : juce::String()) << n.text << "\n";
        return s.trimEnd();
    }
}
