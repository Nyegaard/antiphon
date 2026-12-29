# Antiphon

Two choirs in one plugin. [Evensong](https://github.com/Nyegaard/evensong) and [Throng](https://github.com/Nyegaard/throng), whole, with one text for both of them: they breathe in together and their vowels land on the same beat, or they take turns and answer each other from opposite sides of the church.

The name is the old word for just that: two halves of a choir that sing at each other.

**[Listen to it](https://nyegaard.github.io/antiphon/)**, and fade from one choir to the other while it plays. **[Download it](https://github.com/Nyegaard/antiphon/releases)** for Windows.

![The window: a nave with candles on both sides, the words, and the knobs](docs/antiphon.png)

It is young. Windows 10 or 11, 64 bit, as a VST3 or a program of its own, and it needs a graphics card with DirectX 12, because Throng lives on one. So far it has run on one computer, with an RTX 4070, which it keeps busy for about 60 % of the time. If you try it, please [say how it went](https://github.com/Nyegaard/antiphon/issues).

## What it does

* **One text.** You type into Evensong's box, and Throng is told every syllable the moment Evensong has decided on it. Latin and English, the four verses, "Keep words" and "Follow song" work as they do in Evensong.
* **Sing ahead**, on by default. Both choirs know the notes a third of a second early, so the consonants come before the beat and the vowels of both arrive on it. Your program makes up for the delay. Switch it off to play by hand: then Throng sings vowels only and leaves the consonants to Evensong.
* **Who sings.** Everybody; in turns, chord by chord, word by word, or handing over at every rest; or high and low, each with a part of the keyboard. The words go on, whoever sings them.
* **Who you hear** goes from one choir to the other, **Apart** moves Evensong to your left and Throng to your right.
* The two other pages are Evensong's window and Throng's window, complete. Every knob in them can also be automated from the host, as "Evensong: ..." and "Throng: ...".

## Building

```
git clone --recurse-submodules https://github.com/Nyegaard/antiphon
cd antiphon
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target Antiphon_VST3
```

You need Visual Studio 2022 (the free Build Tools will do) and the Windows SDK. JUCE is fetched by itself; `-DFETCHCONTENT_SOURCE_DIR_JUCE=<folder>` uses a copy you have. Then copy `build/Antiphon_artefacts/Release/VST3/Antiphon.vst3` to `C:\Program Files\Common Files\VST3`. `Antiphon_Standalone` is the program without a host.

Every change is also built [on GitHub](https://github.com/Nyegaard/antiphon/actions). A run keeps its finished files for a while, if you are signed in there.

## Taking over what is new in the two choirs

Neither of them is copied. They are submodules in `parts/`, each pinned to one commit, and nothing in there is edited.

```
./update.sh            what is new in either of them
./update.sh evensong   take it over
```

Then build, run the checks below, and commit the new pin.

`antiphon/Peek.h` reaches into a few private members of Evensong's processor (which syllable, which verse). If one is renamed there it won't compile here, and that file is the only place to mend.

## Checks

```
build/Together_artefacts/Release/Together.exe words            does everybody get the right syllable, in every way of taking turns
                                              saved            projects come back the same
                                              stops            silent after a stop; a kept take is what was heard
                                              stems out 0      both choirs, apart and together, for tools/measure.py
                                              load 0           how busy the card and the processor are
                                              levels           loudness of every preset
                                              pages out        pictures of the window
python tools/measure.py out 0                                  when every vowel begins, against its note
python demos/make.py                                           plays the presets for the page in docs
```

`AntiphonHost.exe` is the check program that all of Throng's family share: `state typed after knobs extras mishaps wavs`.

## Licence

AGPL-3.0-or-later, as both of them are. [Whose work is in it](NOTICE.md).
