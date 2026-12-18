KICK AND RUMBLE v0.2 (Mac)

INSTALL
In Finder, use Go > Go to Folder... and paste each path.
1. Close Ableton.
2. Copy "Kick and Rumble.component" into  ~/Library/Audio/Plug-Ins/Components
   and "Kick and Rumble.vst3" into        ~/Library/Audio/Plug-Ins/VST3
3. This plugin isn't notarised by Apple, so macOS blocks it at first.
   If you trust it, open Terminal, paste this one line and press Enter:

   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Kick and Rumble.component" ~/Library/Audio/Plug-Ins/VST3/"Kick and Rumble.vst3"

4. Open Ableton. In Settings > Plug-Ins turn on Audio Units v2 or VST3, then Rescan.
5. Drag Kick and Rumble onto an empty MIDI track.

USE
1. Add folder: choose where your samples are. They are sorted into kicks, layers and rumbles by file and folder name.
2. Click a sample to hear it, then press Use. Or drop a file straight onto a slot.
3. Set the key of your track (top right).
4. Press Play to hear the pattern. Drag "Drag to track" onto the MIDI track to get the clip.
5. Use the dice. Padlocks protect a slot from Randomise all. Undo goes back.

RUMBLE
"From kick" builds a rumble out of your kick. "New one" makes a different version.
For a rumble loop of your own, change "Each kick" to "Each bar".

SHAPING THE RUMBLE
Rumble timing: when it starts after the kick, in sixteenths, and how softly.
Sidechain: how far it drops under the kick (Duck) and how long it takes to come back (Recover).
Compressor: evens it out so it stays loud between kicks.
LFO: moves its volume or tone in time with the track. T means triplet.
The curved arrows put a slider, a slot or a section back to normal.

RUMBLE ON ITS OWN CHANNEL
Tick "Rumble on own output". Add an audio track and set Audio From to this track, then choose the Rumble output. Set Monitor to In.

Samples up to 4 MB are saved inside your Ableton set. Bigger ones are loaded from where they were.
The font is Geist, used under the SIL Open Font License.

Built with JUCE.
Support: https://buymeacoffee.com/dan189
