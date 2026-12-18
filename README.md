# Kick and Rumble

[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20me%20a%20coffee-dan189-FFDD00?logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/dan189)

The low end of a schranz track in one Ableton instrument, made from your own samples.

**[Download for Windows or Mac](../../releases/latest)** · [Patch notes](CHANGELOG.md)

![The Kick and Rumble window](docs/preview.png)

- **Your samples.** Add your folders and browse them, or drop files on the Kick, Layer and Rumble slots.
- **Rumble that stays out of the way.** Use your own, or make one from your kick. It ducks under every kick, with no sidechain to set up.
- **Shape the rumble.** Choose when it starts, then use the built-in sidechain, compressor and tempo-locked LFO.
- **In key.** It finds the note of your kick and rumble and tunes them to your track.
- **Dice everywhere.** Randomise one slider, pull a random sample from your folders, or change everything. Lock what you like, and undo the rest.
- **Grit and Drive** for that torn schranz edge.
- **Rolling, triplet and broken patterns** to drag onto your track as MIDI clips.

No samples are included. This is an early version, and the Mac version hasn't been tried in Ableton on a Mac yet.

If it helps your tracks, you can support it at **[buymeacoffee.com/dan189](https://buymeacoffee.com/dan189)**. Thank you!

## Building

`cmake -S . -B build && cmake --build build` downloads [JUCE](https://juce.com) and builds the plugin. Pushing a tag such as `v0.2.0` makes GitHub Actions build, check and publish both versions. Add `-DKR_TESTS=ON` for the offline tests.

Font: Geist (SIL Open Font License, see `Fonts/OFL.txt`).
