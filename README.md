# Kick and Rumble

[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20me%20a%20coffee-dan189-FFDD00?logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/dan189)

The low end of a schranz track in one Ableton instrument, made from your own samples.

**[Download for Windows or Mac](../../releases/latest)** · [Patch notes](CHANGELOG.md)

![The Kick and Rumble window](docs/preview.png)

- **Your samples.** Add your folders and browse them, or drop files on a slot. Name filters keep odd ones out.
- **Kick, rumble and up to three layers,** each with its own EQ, dice, reset, undo and lock.
- **Loops follow your tempo.** They are warped, keep their pitch and stay locked to the bar.
- **Rumble that stays out of the way.** Use your own, or make one from your kick. Choose when it starts, then shape it with the built-in sidechain, compressor and LFO, and see what each one does.
- **In key.** It finds the note of your kick and rumble and tunes them to your track. Not sure of the key? Give it your melody.
- **Solid low end.** Mono for any slot, or for everything below a frequency you choose.
- **Dice everywhere.** Randomise one slider, pull a random sample from your folders, or change everything.
- **Grit and Drive** for that torn schranz edge.
- **Rolling, triplet and broken patterns** to drag onto your track as MIDI clips.

No samples are included. This is an early version, and the Mac version hasn't been tried in Ableton on a Mac yet.

If it helps your tracks, you can support it at **[buymeacoffee.com/dan189](https://buymeacoffee.com/dan189)**. Thank you!

## Building

`cmake -S . -B build && cmake --build build` downloads [JUCE](https://juce.com) and builds the plugin. Pushing a tag such as `v0.3.0` makes GitHub Actions build, check and publish both versions. Add `-DKR_TESTS=ON` for the offline tests.

Font: Geist (SIL Open Font License, see `Fonts/OFL.txt`).
