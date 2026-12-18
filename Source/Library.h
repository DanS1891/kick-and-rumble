#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

// The user's sample folders, scanned in the background and shared by every copy of the plugin.
class Library : public juce::ChangeBroadcaster, private juce::Thread
{
public:
    struct Item { juce::String path, name, search; bool kind[numSlots]; };
    Library() : Thread ("Sample folder scan")
    {
        juce::PropertiesFile::Options o; o.applicationName = "Kick and Rumble"; o.filenameSuffix = "settings"; o.folderName = "Kick and Rumble"; o.osxLibrarySubFolder = "Application Support";
        props = std::make_unique<juce::PropertiesFile> (o);
        folders.addLines (props->getValue ("folders")); folders.removeEmptyStrings(); rescan();
    }
    ~Library() override { stopThread (4000); }
    void addFolder (const juce::File& f) { if (f.isDirectory()) { folders.addIfNotAlreadyThere (f.getFullPathName()); save(); } }
    void removeFolder (int i) { folders.remove (i); save(); }
    void rescan() { stopThread (4000); if (folders.isEmpty()) { const juce::ScopedLock l (lock); items = std::make_shared<std::vector<Item>>(); sendChangeMessage(); } else startThread(); }
    std::shared_ptr<const std::vector<Item>> get() const { const juce::ScopedLock l (lock); return items; }
    bool scanning() const { return isThreadRunning(); }
    const juce::StringArray& getFolders() const { return folders; }
    bool guideSeen() const { return props->getBoolValue ("guideSeen"); }
    void setGuideSeen() { props->setValue ("guideSeen", true); props->saveIfNeeded(); }

    // A random sample that suits the slot; falls back to any short-looking one for kicks
    juce::String pick (int slot, juce::Random& r, const juce::String& notThis) const
    {
        auto all = get(); std::vector<const Item*> fit;
        for (auto& i : *all) if (i.kind[slot] && i.path != notThis) fit.push_back (&i);
        if (fit.empty() && slot == kickSlot) for (auto& i : *all) if (i.path != notThis) fit.push_back (&i);
        return fit.empty() ? juce::String() : fit[(size_t) r.nextInt ((int) fit.size())]->path;
    }
    static bool isAudio (const juce::String& f) { return juce::File::createFileWithoutCheckingPath (f).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg"); }
    static void classify (Item& it, const juce::String& folderPart)
    {
        auto tokens = [] (const juce::String& s) { juce::String o (" "); for (auto c : s.toLowerCase()) o << (juce::CharacterFunctions::isLetter (c) ? juce::String::charToString (c) : juce::String (" ")); return o + " "; };
        auto n = tokens (it.name), d = tokens (folderPart);
        auto any = [] (const juce::String& s, const char* words) { for (auto& w : juce::StringArray::fromTokens (words, ",", "")) if (s.contains (w)) return true; return false; };
        const char *K = "kick, bd , bds ,bassdrum,bass drum", *R = "rumble", *L = "click,clap,hat,perc,snare,rim, top , tops ,crash,ride,cymbal,shaker,noise,distort, hh , ch , oh ,layer,attack,transient";
        const bool loop = any (n, "loop") || any (d, "loop");
        bool r = any (n, R), k = any (n, K) && ! r, l = any (n, L) && ! r && ! k;
        if (! r && ! k && ! l) { r = any (d, R); k = ! r && any (d, K); l = ! r && ! k && any (d, L); }
        it.kind[kickSlot] = k && ! loop; it.kind[layerSlot] = l && ! loop; it.kind[rumbleSlot] = r;
    }
private:
    void save() { props->setValue ("folders", folders.joinIntoString ("\n")); props->saveIfNeeded(); rescan(); }
    void run() override
    {
        auto v = std::make_shared<std::vector<Item>>(); juce::StringArray f;
        { f = folders; }
        for (auto& root : f)
            for (const auto& e : juce::RangedDirectoryIterator (juce::File (root), true, "*", juce::File::findFiles | juce::File::ignoreHiddenFiles))
            {
                if (threadShouldExit()) return;
                auto file = e.getFile();
                if (! isAudio (file.getFileName()) || e.getFileSize() > 25 * 1024 * 1024 || file.getFileName().startsWith ("._")) continue;
                auto rel = file.getParentDirectory().getFullPathName().fromFirstOccurrenceOf (root, false, true);
                Item it { file.getFullPathName(), file.getFileNameWithoutExtension(), {}, {} };
                it.search = (rel + " " + it.name).toLowerCase(); classify (it, juce::File (root).getFileName() + " " + rel);
                v->push_back (std::move (it)); if (v->size() >= 50000) break;
            }
        std::sort (v->begin(), v->end(), [] (auto& a, auto& b) { return a.name.compareNatural (b.name) < 0; });
        { const juce::ScopedLock l (lock); items = v; }
        sendChangeMessage();
    }
    juce::CriticalSection lock; std::shared_ptr<const std::vector<Item>> items = std::make_shared<std::vector<Item>>();
    juce::StringArray folders; std::unique_ptr<juce::PropertiesFile> props;
};
