<img src="docs/logo-128.png" width="96" align="left" alt="Totality" />

# Totality

A generator of hypnotic Berlin techno: tracks of 32-bar plateaus and whole DJ sets, composed from a seed and
synthesised while they play -- a kick that hands its phase to the rumble under it, a twelve-lane kit, the ping, a
bass and a 303 through circuit-modelled filters, the dub chord in its echoes and springs, and a DJ who mixes the
tracks into one long recomposition. Everything is synthesised; nothing is played back from a recording.

**VST3 plugin and standalone application** (on macOS also an Audio Unit, on Linux an LV2) for Windows (x64), macOS (Apple Silicon) and Linux (x86-64), a command-line renderer, and a native app for **Meta
Quest**. Licence: AGPL-3.0.

<br clear="left" />

![The Patterns page: the Eclipse -- the kick a dark disc, every part a ring of beads around it](docs/screenshot.png)

## Download

**[Totality-1.6.0-Setup.exe](https://github.com/reneweller-coding/Totality/releases/download/v1.6.0/Totality-1.6.0-Setup.exe)**
installs the standalone, the VST3, the offline renderer and the manual. Nothing else has to be installed: the runtime
is linked in. There is a
**[portable zip](https://github.com/reneweller-coding/Totality/releases/download/v1.6.0/Totality-1.6.0-portable.zip)**
for anyone who would rather not run an installer, the
**[Quest app](https://github.com/reneweller-coding/Totality/releases/download/v1.6.0/TotalityQuest-1.6.0.apk)**
(installed with `adb install -r`, developer mode; not yet run on a headset), and the
**[manual](https://github.com/reneweller-coding/Totality/releases/download/v1.6.0/Totality-Manual.pdf)** -- every
page of the panel as a picture and what each control does.

**[macOS zip](https://github.com/reneweller-coding/Totality/releases/download/v1.6.0/Totality-1.6.0-macOS.zip)** for Apple Silicon (macOS 12 or newer): the standalone,
the VST3 and the Audio Unit, built on GitHub's runners and attached to the release within the hour after it; signed ad hoc,
not notarized (README-macOS.txt inside says how to open it), and not yet tried on a real Mac.

**[Linux archive](https://github.com/reneweller-coding/Totality/releases/download/v1.6.0/Totality-1.6.0-linux-x86_64.tar.gz)** for x86-64 (glibc 2.35 or newer: Ubuntu 22.04, Debian 12,
Fedora 36 and later): the standalone, the VST3, the LV2 and the renderer, built and tested on GitHub's Ubuntu runners
and tried under WSL; README-Linux.txt inside says where everything goes.

Requirements: Windows 10 or 11, a 64-bit processor with AVX2 (every x86-64 since 2013), and a VST3 host if you want
the plugin; Meta Quest 2 or later for the app. The installer is not code-signed: Windows' SmartScreen may warn once.

## Demos

[![Totality, the Ostgut demo, with pictures by KaleidoscopeEnhanced (click for the video)](docs/demo.jpg)](https://github.com/reneweller-coding/Totality/releases/download/demos/ostgut.mp4)

A track per style, rendered by `tot_render` and nothing else: [Hypnotic](https://github.com/reneweller-coding/Totality/releases/download/demos/hypnotic.mp3), [Ostgut](https://github.com/reneweller-coding/Totality/releases/download/demos/ostgut.mp3), [Dub](https://github.com/reneweller-coding/Totality/releases/download/demos/dub.mp3), [Raw Peak](https://github.com/reneweller-coding/Totality/releases/download/demos/rawpeak.mp3) (MP3). The video is the Ostgut demo with pictures by
[KaleidoscopeEnhanced](https://github.com/reneweller-coding/KaleidoscopeEnhanced), its cuts placed by the
track's own score cues (the bars, the sections, the drops). `Tools/demo/make_demos.py` renders them all again; they live on the release
[demos](https://github.com/reneweller-coding/Totality/releases/tag/demos).

## How it is put together

![The signal flow](docs/flow.png)

## The composer

* **Tracks in three forms** -- the Arc (the DJ tool: intro, a body that builds its full groove, outro), the Peak (a
  long kick-out and the densest block after it), the Endless (full from the first bar, changing by exchange) -- from
  four style profiles, **Hypnotic, Ostgut, Dub and Raw Peak**, which morph into each other, or a style of your own. A
  track is a seed: the same seed gives the same track, sample for sample.
* **One operation per 32-bar block**, events on the 8-bar lines, automation by two hands; eight candidates per block,
  the one chosen that keeps the bar similarity inside a corridor fitted to thirty reference tracks.
* **A figure and waves.** Every track has a voice it is remembered by -- a dub stab, a bass riff, a 303 line, now and then
  a ping --, and its body runs in waves of 32 or 64 bars that build towards a landing, drop something away just
  before it and breathe in between.
* **Kinds.** Every track is a Tool, Roller, Stab, Acid, Bleep, Dub Chord or Tribal, drawn by its style; a set never
  plays two of a kind in a row. The thumbs rate what plays, and with Favor Ratings the liked kinds and sounds come more
  often.
* **One swing for everything but the kick**, between 51 and 58 per cent by style, accents that come round with the
  pattern, and loops of 3, 5, 6, 7, 12, 13 and 15 steps that move against the bar.
* **Reroll any part on its own** -- form, harmony, rack, layers, blocks, events, hands, sounds, figure -- and keep
  the result as a small `.totset` file.

## Sets

* **512 sets to begin with:** the Sets button opens the factory's DJ sets -- each of the four styles through the seven
  arcs, from a warm-up of an hour to a night of twelve, and in ten characters, from three decks to quick changes, from
  nothing but tools to chords all night -- and your own; the one taken is composed and plays.
* **One long recomposition**, up to twelve hours: seven dramaturgies of tempo and energy, tracks in neighbouring
  Camelot keys, the tempo drifting by at most 1 BPM a track, about twenty tracks an hour.
* **Five ways from one track to the next:** the long blend below, the new track's voice first, its bass first, over the old
  one's tail, or a cut; each style mixes with its own weights, and keys far apart meet only over a tail or at a cut.
* **Blends as a Berlin DJ mixes:** the highs first, the mids over the last 16 bars, the bass swapped hard on a 32-bar
  line through the isolator where the incoming track's figure lands; a third deck that borrows (the last track's hats
  carried on, the next one's figure teased in, a loop of the one before layered under); the DJ's hand on the EQs,
  filter and echo between the blends.

## The sound

* **The low end as one system:** a kick of three engines (Sweep, Resonator, 909) with a 909 top layer; the rumble,
  which continues the kick's phase under its hall and swells back between the kicks, fitted to each track's kick; a sub
  bass whose notes start in the kick's phase.
* **A twelve-lane kit** with the 909's metal oscillators, noise, modal, tone and FM voices; **the ping**, FM through a
  low-pass gate; **a bass synth and a 303 line** through ten filters solved as their circuits (Moog ladder, Prophet,
  Juno, Oberheim SEM, Xpander, diode ladder, Korg35, Polivoks, EDP Wasp, comb); **the dub chord** with its tape echo,
  springs and plate; drone, texture and a granular cloud. Behind chord and drone a second layer of fifteen soft spectra,
  from strings and monks to glass and nebula, with nine motions.
* **19,904 factory presets**, 1,536 to 2,496 per synth in groups of sixty-four, each measured and evened out in
  loudness; the composer chooses one per synth and per kit lane for every track, by its style, and the knobs show them
  while the track plays.
* **The mix:** multiband ducking triggered by the kick's events, a track bus with tilt and parallel glue, a DJ mixer
  with isolators, a master with a resonance suppressor, a clipper at four times the rate and a true-peak limiter at
  -2 dBTP (a loud master that survives AAC and Opus), and a leveler that sets every part against the kick and brings
  every track's loudest part to its style's loudness -- balance, width and loudness fitted to 30 measured reference
  recordings (only their statistics are kept).
* **Mastering that knows the score.** Before a track plays, the leveler renders its loudest part, reads its spectrum
  the way the references were read and fits the smallest broad equaliser that brings every band into the range of the
  style's records -- least squares through the filters' exact response, set for the whole track instead of chasing
  the arrangement. The resonance suppressor finds narrow peaks the layers build together and takes them down while
  they last, with moving bells and no latency.

## Playing and export

* **In a DAW** Totality follows the host's transport and tempo. The **Perform** page is a mixer: seven mutes, a
  master filter, an echo throw, isolator kills and faders per deck, every control learnable from MIDI.
* **Play it yourself:** a MIDI keyboard plays a voice -- the kit, the bass, the 303, the ping, the chord, the drone, or
  each on its channel -- with the sound its page has; Replace leaves that voice's generated notes out, Layer plays over
  them, and with the composer off only what you play sounds, through the mix as composed.
* **Out:** a 24-bit WAV with cue markers, the cues as JSON and as a rekordbox collection, MIDI with the tempo map, stems
  that sum exactly to the mix, seamless 4- and 8-bar DJ loops, and OSC cues for a visualiser while it plays.

## The pages

| | |
|---|---|
| ![Arrange](docs/screenshots/tab_01.png) | ![A set](docs/screenshots/set.png) |
| The track: its blocks, the rerolls and the automation | A 40-minute DJ mix, track by track |
| ![303](docs/screenshots/tab_09.png) | ![Mixer](docs/screenshots/tab_16.png) |
| The 303: oscillator, a circuit filter, envelopes, sends | The mixer: a strip per voice, the composer's mix on the faders |

The panel is the family's -- [Phosphene](https://github.com/reneweller-coding/Phosphene) (psytrance),
[Ephemeris](https://github.com/reneweller-coding/Ephemeris) (Berlin School),
[Parhelion](https://github.com/reneweller-coding/Parhelion) (trance) and, in part,
[Noctuary](https://github.com/reneweller-coding/Noctuary) (ambient): the same header, the same order of the tabs, the
same keys (Space, Ctrl+Z / Ctrl+Y, F1, F11), the same controllers (74 the master filter, 11 the echo throw) and the
same hands on a Meta Quest -- whose controls show only while a headset sends them.

The plan, in German, with the state of every phase: [docs/PLAN.md](docs/PLAN.md). The research it rests on:
[docs/research](docs/research). The manual is built out of the program itself
([docs/manual](docs/manual/Totality-Manual.pdf)).

**Sound out:** the standalone starts at 48 kHz and, on Windows, through ASIO: Voicemeeter's output if it runs, else the ASIO
driver of the device Windows plays through, else Windows' own output. Options > Audio/MIDI Settings changes it for good.

**Around the panel** (15.10.2026): Ctrl+K searches any knob, preset, page or action; an info line says what the control under the mouse is; every synth's presets in a browser, with your own and a star while the sound has moved; the first steps on the first start; the standalone's window comes back where it was left, and its audio settings offer ASIO (Windows).

## With a DAW and other apps

In a DAW Totality sends what it plays as MIDI -- every part on a channel of its own, as in the MIDI export -- and has a
stereo output per stem besides the main one, off until the host switches them on, so a part can be recorded as
notes or mixed on a channel of its own. The standalone joins an **Ableton Link** session (Settings > Ableton
Link): the session's tempo, its bars, its start and stop. A MIDI keyboard can be split between two voices,
locked to the scale and given a velocity curve (the Keyboard group). The manual has the details (With a DAW and other apps).

**The family jam** (Settings > Family jam): the five instruments play as one band on the local network. One leads, the
others follow -- its key (the root at their next bar line, the mode with their next track), the energy of its
sections, its breaks and drops --, on the bars Ableton Link or the DAW gives them all.
[KaleidoscopeEnhanced](https://github.com/reneweller-coding/KaleidoscopeEnhanced) cuts its pictures to the score cues
of all five.

## Build

The same in every instrument of the family (`build.ps1`, `CMakePresets.json`, `cmake/Family.cmake`):

```powershell
.\build.ps1               # Visual Studio's compiler, Release: build\msvc (the solution), the programs in bin\msvc
.\build.ps1 icx           # Intel's oneAPI compiler: build\icx, the programs in bin\icx
.\build.ps1 msvc -Test    # and the tests (ctest)
.\build.ps1 icx -Run      # and start the standalone
.\build.ps1 quest         # the Meta Quest app: bin\quest\TotalityQuest.apk
```

| Folder | What is in it |
|---|---|
| `bin\msvc`, `bin\icx` | what can be started: the standalone, the VST3, the renderer (and the files they read) |
| `build\<preset>` | the build trees -- `build\msvc\Totality.slnx` for Visual Studio |
| `dist\` | the release: setup, portable zip, checksums (`Deploy\build_release.ps1`, from `build\release`) |
| `work\` | local data, renders and logs, never in git |

Without the script: `cmake --preset msvc`, `cmake --build --preset msvc`, `ctest --preset msvc`; the icx presets need
Visual Studio's and oneAPI's environment, which `build.ps1` sets up.

JUCE comes from `ThirdParty/JUCE`, else from the sibling Phosphene's checkout, else it is fetched (tag 9.0.1).
`TOT_BUILD_PLUGIN=OFF` builds the core, the renderer and the tests alone. The release (tests, pluginval, manual,
installer, into `dist\`): `powershell -ExecutionPolicy Bypass -File Deploy\build_release.ps1`. The Quest app: see
[Quest/README.md](Quest/README.md). `TOT_MUTE=1` starts the standalone or the plugin muted; every automated run uses
it.

## Render

```
bin/msvc/tot_render.exe --seed 7 --out track.wav --midi track.mid --stems stems --loops loops
bin/msvc/tot_render.exe --seed 7 --set "compose.style=Dub" --form peak --out dub.wav
bin/msvc/tot_render.exe --seed 2026 --set-minutes 120 --set "set.dramaturgy=Peak" --out set.wav
bin/msvc/tot_render.exe --seed 7 --reroll block4 --reroll rack.ch --save-set track.totset --plan
```

**Totality Sets** (`TotalitySets.exe`, in the Start menu) does the same with a small window of its own: the four
styles, the factory's 512 DJ sets and the sets you saved (`.totset` in Documents/Totality), each listed with the length
of its rendering, as a track
or a DJ set of half an hour to three hours, written as WAV or FLAC (24 bit), Ogg Vorbis or MP3 (320 kbit/s), faster than
real time; `TotalitySets --render Dub --what "DJ set, 1 hour" --format flac` without the window.

A track's tempo, key, scale and low end are drawn from its style (`compose.auto`); `--bpm`, `--low` and `--form` fix
them. Before it renders, `tot_render` measures every track -- its parts against the kick (printed as `balance`), its
loudest part's level against the style's target; `--bench` skips that and the loudness meter (`--quality quest`: the
headset's level), `--plan` renders nothing. The WAV carries cue markers (bass in, kick-outs, returns, outro; in a set
every track, swap and loop), also written beside it as JSON. `--loops dir` writes seamless 4- and 8-bar loops of the
loudest block with kick, hats and perc alone; `--stems dir` a WAV per element, their sum the mix before the master;
`--decks dir` a set's decks after their channels; `--score-json` the score for the evaluation. `--reroll unit` draws
one part again (`form`, `harmony`, `rack`, `rack.<layer>`, `layers`, `blocks`, `block<n>`, `events`, `hands`,
`sounds`, `figure`; in a set `track<n>` and `track<n>.<unit>`), leaving everything else as it was; `--save-set` and
`--load-set` keep it.

`--list` prints every parameter, `--dump-params f.json` describes them; `--set "key=value; ..."` changes them;
`--patterns` prints the layers in Tidal mini-notation, `--stats` how often each part repeats its bar.

## Measure

```
python Tools/fetch_refs.py                 # the reference audio, outside the repository
python Tools/analyze_ref.py                # statistics of the references into Tools/ref_stats.json
python Tools/analyze_ref.py track.wav      # a render, measured the same way
python Tools/eval_report.py --score track.json --wav track.wav --out report.md   # the evaluation (PLAN 13.5)
```

## The family

Totality is one of five instruments that share their build, their panel and the hands of a Meta Quest: [Noctuary](https://github.com/reneweller-coding/Noctuary) (ambient), [Phosphene](https://github.com/reneweller-coding/Phosphene) (psytrance), [Ephemeris](https://github.com/reneweller-coding/Ephemeris) (Berlin School), [Totality](https://github.com/reneweller-coding/Totality) (techno) and [Parhelion](https://github.com/reneweller-coding/Parhelion) (trance).
All five, with their demos, on one page: **[reneweller-coding.github.io/VRAudio](https://reneweller-coding.github.io/VRAudio/)**.

## Licence

AGPL-3.0, like the siblings (see LICENSE).
