<h1 align="center">TAWA for Massette et Pointerolle -> [soundcloud]</h1>
<p align="center"><b>A generative free party techno machine for the M-VAVE FM-1.</b><br>LIVE MUSIC · TEUF · TEKNO · ACID</p>

Press PLAY and it plays: a hard kick four to the floor, a **rolling bass** written against it, a **303 acid line**,
hats and claps, all of it from a seed, and all of it moving on its own: every 8 bars a few notes change, the acid's
filter drifts over 32 bars, and the **autopilot**, when you turn it on, builds and drops every 32, 64 or 128 bars. You steer with
four knobs and sixteen one-button tweaks; your friends can pick it up in a minute.

Mode d'emploi en français : [MANUAL.md](MANUAL.md).

> **Early.** Version 0.1: the engine is tested on a computer (the FM-1's own code, run in fm1-base's simulator) and
> built for the FM-1 by CI. Try it, keep M-VAVE's firmware at hand ([docs/FLASHING.md](docs/FLASHING.md)).

## Play in one minute

| | |
| --- | --- |
| **PLAY** | It starts: kick, hats, clap, bass, acid. The header says `TAWA D 2026`: the key and the seed |
| **K1 ENERGY** | Thin to full: the bass from offbeat to gallop to rolling 16ths, the hats, the claps, the drive |
| **K2 ACID** | The 303 from muffled to screaming (cutoff, resonance, envelope together) |
| **K3 FILTER** | A DJ filter on the bass and the acid (left low-pass, right high-pass) |
| **K4 DRUM FLT** | The same on the drums |
| **HOME** | PERFORM, GENERATOR, then **SYNTH**: the acid and the bass sculpted, and an LFO on the clock |
| **White key 16** | **DROP**: a build from the next beat, made of what plays, then the drop, 1.4 to 4.1 s later at 175 BPM; held: it builds till you let go |
| **White key 1** | **NEW TRACK**: a new teuf track from the next bar line (no drop: that's DROP's) |

## The sixteen white keys (on HOME)

| Key | Tweak | |
| --- | --- | --- |
| 1 | NEW TRACK | a new track drawn: acid or none, the bass's groove, hats, snare and clap, the knobs, the key |
| 2 | NEW ACID | another acid line, the rest kept |
| 3 | NEW BASS | another bass line |
| 4 | NEW DRUMS | other hats and claps |
| 5 | ACID | on / off (lit: on) |
| 6 | BASS | on / off |
| 7 | HATS | on / off |
| 8 | CLAP | the clap and the snare on / off |
| 9 | ACID +12 | held: the acid an octave up |
| 10 | SQUELCH | held: every note accented, the acid's filter swept from low, screaming |
| 11 | SLIDE | held: every acid note slides into the next, at full level |
| 12 | FILL | held: a snare roll, the hats rolling; let go, the drums as they were |
| 13 | KICK VAR | tapped: the kick varied once, a strong one of the track's own kind, in this bar (past its half: the next); held: every other bar |
| 14 | LOCK | lit: the music held as it is (no variation) |
| 15 | BREAKDOWN | held: the kick and the bass out, the acid and the hats on |
| 16 | DROP | the build, then the drop |

**NEW TRACK** draws a whole new teuf track around a new seed: the acid in or out, the bass's groove (rolling,
offbeat, gallop, bounce), the hats (by the energy, the open one alone, tss-ts, rolling), the snare (fills, tribal 3-3-2,
the pickups), the clap (none, on 2 and 4, on 4), ENERGY, ACID, BASS, MUTATION and the key. Playing, it comes in on the next bar
line, with no drop of its own (in a build: on its drop). A drop brings the same sound back; only PARTY makes every other drop a new track (LOCK: never).

**The look: "La chair qui danse".** Dried blood bordeaux, rotten wood, red bark, a relic behind each page (the lips,
the Buddha, the hands, the OM, the starburst, the rose, the waves), the words painted and dripping. Nothing moves
unless you ask: SYSTEM › SETUP K1 **BOUNCE** makes the ground breathe on the kick. The top of HOME shows what plays:
the key, the groove, the acid's sound, the pattern and track, and a roll of the kick, hats, clap, bass and acid.

**SYNTH** (HOME's third page, ALGORITHM for its tabs): **ACID** CUTOFF, RESO, ENV MOD, DECAY; **BASS** CUTOFF, PUNCH,
DECAY, DRIVE; **MOD** an LFO on the clock (RATE 1/16 to 32 bars, DEPTH, DEST acid cutoff, resonance, envelope or bass
cutoff, SHAPE sine, triangle, saws, square, random). They sit over the macros, the middle changes nothing. NEW TRACK
draws them with the rest; NEW ACID and NEW BASS keep the sound; a kept track and SAVE keep them.

**VOICE** (HOME's fourth page): eight voices of your own over the music, cut and sent from the TAWA sets page (14.6 s in
all): keys 1-8 play them, R8 R16 R32 held repeat the last one in time, REC writes them on steps kept with the track.

**Your sets on a computer.** The **TAWA sets** page (`app/site/sets.html`, on the site as `sets.html`; Chrome or Edge,
the FM-1 on USB) keeps the sounds you capture, named, with their BPM, in playlists, and sends them to the FM-1 at the
next bar line or on a DROP (its name shown on HOME), or onto GENERATOR's keys. A sound is 28 bytes: the same seed
plays the same music.

**The drops.** SONG › BUILD, K1: AUTO (the one that fits what plays), **ROLL** (from the kick's own rhythm, tighter and
tighter; CLAP off: the kick rolls), **ACID** (its riff opens, then rises an octave), **STUTTER**, **FILTER**,
**SILENCE**, **TAPE**. The energy sets the roll's density and the gap, the riser ends on the key. SONG › DROP BANK keeps
eight drops.

**Compositions.** AKUSTISCHE INTOXIKATION (Massette pointerolle, CC BY-NC 4.0, 155 BPM, the BOUNCE F# kick) and
Candy from the lost and found (Massette pointerolle, CC BY-NC 4.0 a strudel.cc track, 150 BPM) come on GENERATOR's last free keys (15, 14) at the first power on. 
WAITING FOR YOU(Candy from the lost and found): its saw bass in octaves on C Bb F Eb, its pushed kick with the clap, its screaming acid. NEW BASS, ACID
or DRUMS swap that part for a generated one; deleted, it doesn't come back.

**Sampled kicks, and other oscillators.** The kicks, in KICK's PRESET (and SEL + PRESETS on HOME): HARDTEK, TEKNO A, KICKBASS
D#, BOUNCE F# (the kicks with a key follow the track's), then the synth's 909 and 909 DRIVE. ALGORITHM on GENERATOR
the bass's sound, SYNTH, REESE (two saws beating), FM BASS; SEL + ALGORITHM on HOME, the acid's: 303, RAVE FOLD, FM LEAD, SUPERSAW. Drum PRESETS added: TEK RIM, TRIBE TOM, TEK SMACK, WAREHOUSE, TEK CLAP, RAVE CLAP, FREE CLAP, TEK HAT, TRIBE SHAKER. A saved track keeps its kick and bass. EDIT on a sampled kick: DRIVE (a soft clip), DISTO (a hard one), TAIL (its length,
all of it from the knob's middle up), P DROP (its pitch, an octave either way); picked, they start neutral.
(`tools/make_samples.py` makes `app/samples_data.h` from the WAV files.)

**GENERATOR's white keys: your tracks.** Keys 1-15: a click on an empty key keeps the track playing there, a click
on a kept one plays it (from the next bar line), held 2 s puts the playing track there over the old one, a double
click deletes it (the key goes dark); kept in the FM-1 at the next stop. Key 16: **BACK**, the track before (four of them). SONG › DROP's K3 **AUTO DROP** on
**PARTY**: a drop every 64 bars, every other one a new track, a new track at every power on: press PLAY and let it run.

**HOME again: GENERATOR.** K1 **MUTATION** (how much changes every 8 bars, and how far the acid's filter drifts), K2
**BASS** (its filter and punch), K3 **KEY**, K4 **KICK VAR** (off, or every 8, 4 or 2 bars
kicks added at the end of the phrase, on its last beat, two at most: one or two, a roll of four on the 16th bar; the four
beats stay, the rest of the bar plays as it was, the bass silent under the added kicks; off a tribal snare's hits, off the
beat over a BOUNCE; LOCK stops it, a kick written in SEQ is left alone). **ALGORITHM** on HOME: the bass's groove (AUTO by the energy, ROLL, OFFBEAT, GALLOP, BOUNCE).

**The black keys** (LOAF BREAKER's live layout): R8 R16 R32 roll the kick, DUB (the dub echo over the bass, the
acid, the hats and the clap, under the kick; let go, it rings on for about 3 seconds), two ARP keys (sixteen effects
over everything, the ARP page), TRI X4 X2 (the kick in triplets, on every 16th, doubled), FLT (a filter thrown on the bass
and the acid), KIL (the kicks quiet while held).

Everything else is LOAF BREAKER's and still there: the KICK menu (EDIT: twenty kicks, DISTO, TERROR, the KICK LAB),
the drums, the 64-step sequencer, the FX chain, the MIXER (SYNTH is the bass and acid's fader), SONG's builds and
drops (ENV), SAVE.

**The drums and SEQ.** The generator writes its hats, claps and snares into the pattern playing (an empty pattern gets
them as soon as it plays). Change a drum in SEQ and those drums are yours: the variations, the drops and the knobs
leave them alone, until you press NEW DRUMS or NEW TRACK. The kick is never touched: four to the floor only in a
pattern that has none.

## Install

Take `tawa-X.Y.Z.fwsc` from the latest release (or the artifact of the last CI run) and install it with fm1-base's
web installer ([Chrome or Edge, the FM-1 plugged in] https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/ ), or:

```
python3 base/tools/fm1_install.py tawa-X.Y.Z.fwsc
```

Installing is at your own risk; M-VAVE's firmware goes back the same way, and an FM-1 that fails to start twice comes
up in a safe mode the installer can still reach ([docs/FLASHING.md](docs/FLASHING.md)).

## Build

```
scripts/bootstrap.sh    # once: fm1-base (submodule), JieLi toolchain, AC79 SDK files, Python packages
./build.sh test         # the engine's tests, plain cc, no toolchain needed
./build.sh              # app/build/tawa.fwsc
./build.sh --host       # the host simulator: app/build/host/tawa_host tests/scenarios/teuf.txt OUTDIR
sh tests/scenarios.sh   # every scenario on the simulator
```

| Path | What |
| --- | --- |
| `app/dsp/teuf.c` | The rolling bass, the 303 acid and the generator (platform-free, tested in `tests/engine`) |
| `app/ui/teuf.c` | Its glue: settings, the variations on the bars, the autopilot, the white keys, HOME's knobs |
| `app/app.c`, `app/ui/*.c` | The firmware (LOAF BREAKER's, TAWA's changes marked "TAWA") |
| `MANUAL.md` | The manual, in French |
| `app/site/` | The installer's look (`theme.css`, `theme.html`), its pictures, the SETS page (`sets.html`) |
| `tools/make_tawa_art.py` | The look ("La chair qui danse"): palette, textures, relics, painted words, splash (`app/art_data.h`) |
| `.github/workflows/teuf.yml` | CI: engine tests, the FM-1 build and its size, every scenario, sanitizers, a soak |

## ALL NIGHTER (the second firmware)

`allnighter/` is a firmware of its own in this repository: **ALL NIGHTER**, "Nuit d'extase". Since 2.0 the FM-1 is
a full controller for [Strudel](https://strudel.cc): the computer makes the sound (your own samples, no limit), the
FM-1 mixes and plays it, Digitakt-like: eight tracks (a Strudel orbit each) with mutes, solos, a DJ filter, echo and
reverb sends and four macros, eight variations per track switched at the bar line, 16 scenes and a morph between two,
rolls, tape stop, kills and a blackout on the black keys, 16 pads, and a screen that shows what plays. The kit,
`allnighter/strudel/fm1ctl.js` (on the site as `fm1ctl.js`), loads with one line at the top of the Strudel code and
puts a console strip on each orbit, so the controls act at once on the sound already playing (3 to 17 ms measured,
against 250 ms to 1.3 s through Strudel's scheduler). The installer page offers TAWA or ALL NIGHTER; each keeps its
own saves.

The manual (French): [allnighter/MANUAL.md](allnighter/MANUAL.md). Strudel templates: `allnighter/strudel/`.

```
./build.sh allnighter           # allnighter/build/allnighter.fwsc
./build.sh allnighter --host    # allnighter/build/host/allnighter_host allnighter/tests/basic.txt OUTDIR
python3 tools/make_allnighter_art.py      # its pictures (allnighter/art: the photos, Anton) into allnighter/art_data.h
python3 tools/soak_allnighter.py --minutes 10 --seed 7 > soak.txt   # random play, for the simulator
```

## Licence and credits

MPL-2.0 ([LICENSE](LICENSE)). TAWA's bass, acid, generator, SYNTH page, drops and look are its own. Under them it
stands on other people's work:

- [LOAF BREAKER](https://github.com/FLEXOR-R/loaf-breaker) by FLEXOR: the kick synth, the drums, the sequencer, the
  effects, the builds and drops, the pages TAWA kept;
- [CHOPPAH](https://github.com/profikid/fm1-break-choppah) by Laurens Profittlich, which LOAF BREAKER is built on;
- [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal and felucca-bsp, from Felucca by Leo
  Kuroshita (Hügelton Instruments): the platform, the simulator, the installer;
- the font [Rubik Wet Paint](https://fonts.google.com/specimen/Rubik+Wet+Paint) (SIL OFL 1.1, `tools/fonts/`).

M-VAVE and FM-1 are trademarks of their owners; TAWA is not affiliated with M-VAVE, FLEXOR or Laurens Profittlich.
