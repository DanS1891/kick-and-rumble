#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

enum Kind { kicks, tops, rumbles, numKinds };
inline int kindOf (int slot) { return slot == kickSlot ? kicks : slot == rumbleSlot ? rumbles : tops; }

// The user's sample folders, scanned in the background and shared by every copy of the plugin.
class Library : public juce::ChangeBroadcaster, private juce::Thread
{
public:
    struct Item { juce::String path, name, folder, search; bool kind[numKinds]; };
    struct Words { juce::String want, never; };
    Library() : Thread ("Sample folder scan")
    {
        juce::PropertiesFile::Options o; o.applicationName = "Kick and Rumble"; o.filenameSuffix = "settings"; o.folderName = "Kick and Rumble"; o.osxLibrarySubFolder = "Application Support";
        props = std::make_unique<juce::PropertiesFile> (o);
        folders.addLines (props->getValue ("folders")); folders.removeEmptyStrings(); banned.addLines (props->getValue ("banned")); banned.removeEmptyStrings();
        for (int k = 0; k < numKinds; ++k) { words[k] = defaults (k); words[k].want = props->getValue ("want" + juce::String (k), words[k].want); words[k].never = props->getValue ("never" + juce::String (k), words[k].never); }
        rescan();
    }
    ~Library() override { stopThread (4000); }
    void addFolder (const juce::File& f) { if (f.isDirectory()) { folders.addIfNotAlreadyThere (f.getFullPathName()); save(); } }
    void removeFolder (int i) { folders.remove (i); save(); }
    void rescan() { stopThread (4000); if (folders.isEmpty()) { const juce::ScopedLock l (lock); items = std::make_shared<std::vector<Item>>(); sendChangeMessage(); } else startThread(); }
    std::shared_ptr<const std::vector<Item>> get() const { const juce::ScopedLock l (lock); return items; }
    bool scanning() const { return isThreadRunning(); }
    const juce::StringArray& getFolders() const { return folders; }
    juce::PropertiesFile& settings() { return *props; }

    // ---- name filters
    static Words defaults (int k)
    {
        if (k == kicks)   return { "kick, kik, bd, bassdrum, bass drum", "loop, fill, roll, rumble, no kick, nokick, kickless, without, snare, clap, hat, perc, tom, vocal, vox, fx, synth, stab, bassline, midi, stem, full, mix" };
        if (k == rumbles) return { "rumble, sub loop, low end", "kick only, snare, clap, hat, vocal, vox, fx, synth, riser, midi" };
        return { "click, clap, hat, perc, snare, rim, top, tops, crash, ride, cymbal, shaker, noise, distort, hh, ch, oh, layer, attack, transient, tom", "kick, rumble, vocal, vox, bassline, synth, riser, downlifter, uplifter, chord, pad, lead, midi, stem, full, mix" };
    }
    Words get (int k) const { return words[k]; }
    void setWords (const Words (&w)[numKinds])
    {
        for (int k = 0; k < numKinds; ++k) { words[k] = w[k]; props->setValue ("want" + juce::String (k), w[k].want); props->setValue ("never" + juce::String (k), w[k].never); }
        props->saveIfNeeded(); rescan();
    }
    void ban (const juce::String& path) { banned.addIfNotAlreadyThere (path); props->setValue ("banned", banned.joinIntoString ("\n")); props->saveIfNeeded(); rescan(); }
    int bannedCount() const { return banned.size(); }
    void unbanAll() { banned.clear(); props->setValue ("banned", ""); props->saveIfNeeded(); rescan(); }

    // Short words have to match a whole word ("ch" must not find "church"); longer ones can be part of one
    static bool matches (const juce::String& tokens, const juce::String& list)
    {
        for (auto w : juce::StringArray::fromTokens (list.toLowerCase(), ",", ""))
        {
            w = w.trim(); if (w.isEmpty()) continue;
            if (tokens.contains (w.length() <= 3 ? " " + w + " " : w)) return true;
        }
        return false;
    }
    static juce::String tokens (const juce::String& s) { juce::String o (" "); for (auto c : s.toLowerCase()) o << (juce::CharacterFunctions::isLetter (c) ? juce::String::charToString (c) : juce::String (" ")); return o.replace ("  ", " ").replace ("  ", " ") + " "; }
    static void classify (Item& it, const Words (&w)[numKinds])
    {
        const auto n = tokens (it.name), d = tokens (it.folder);     // only the folder the file sits in, so a pack's own name doesn't count
        bool byName[numKinds], any = false;
        for (int k = 0; k < numKinds; ++k) { byName[k] = matches (n, w[k].want); any = any || byName[k]; }
        for (int k = 0; k < numKinds; ++k) it.kind[k] = (byName[k] || (! any && matches (d, w[k].want))) && ! matches (n, w[k].never)
                         && ! ((! byName[k] || k == kicks) && matches (d, w[k].never));      // a snare in a Kicks folder is still a snare
    }

    // A random sample that suits the slot
    juce::String pick (int slot, juce::Random& r, const juce::StringArray& notThese) const
    {
        auto all = get(); std::vector<const Item*> fit; const int k = kindOf (slot);
        for (auto& i : *all) if (i.kind[k] && ! notThese.contains (i.path)) fit.push_back (&i);
        for (int tries = 0; tries < 40 && ! fit.empty(); ++tries)
        {
            auto* i = fit[(size_t) r.nextInt ((int) fit.size())]; const double secs = length (i->path);
            if (secs > .02 && secs < (k == kicks ? 2.5 : k == tops ? 17 : 35)) return i->path;    // a "kick" that runs for ten seconds isn't one
        }
        return {};
    }
    static double length (const juce::String& path)
    {
        juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (juce::File (path)));
        return r == nullptr || r->sampleRate < 1 ? 0 : (double) r->lengthInSamples / r->sampleRate;
    }
    static bool isAudio (const juce::String& f) { return juce::File::createFileWithoutCheckingPath (f).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg"); }
private:
    void save() { props->setValue ("folders", folders.joinIntoString ("\n")); props->saveIfNeeded(); rescan(); }
    void run() override
    {
        auto v = std::make_shared<std::vector<Item>>(); const auto f = folders, no = banned; Words w[numKinds]; for (int k = 0; k < numKinds; ++k) w[k] = words[k];
        for (auto& root : f)
            for (const auto& e : juce::RangedDirectoryIterator (juce::File (root), true, "*", juce::File::findFiles | juce::File::ignoreHiddenFiles))
            {
                if (threadShouldExit()) return;
                auto file = e.getFile();
                if (! isAudio (file.getFileName()) || e.getFileSize() > 25 * 1024 * 1024 || file.getFileName().startsWith ("._") || no.contains (file.getFullPathName())) continue;
                Item it { file.getFullPathName(), file.getFileNameWithoutExtension(), file.getParentDirectory().getFileName(), {}, {} };
                it.search = (it.path.fromFirstOccurrenceOf (root, false, true)).toLowerCase(); classify (it, w);
                v->push_back (std::move (it)); if (v->size() >= 50000) break;
            }
        std::sort (v->begin(), v->end(), [] (auto& a, auto& b) { return a.name.compareNatural (b.name) < 0; });
        { const juce::ScopedLock l (lock); items = v; }
        sendChangeMessage();
    }
    juce::CriticalSection lock; std::shared_ptr<const std::vector<Item>> items = std::make_shared<std::vector<Item>>();
    juce::StringArray folders, banned; Words words[numKinds]; std::unique_ptr<juce::PropertiesFile> props;
};
