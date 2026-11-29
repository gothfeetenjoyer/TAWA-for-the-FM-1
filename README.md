<h1 align="center">TAWA</h1>
<p align="center"><b>A generative free party techno machine for the M-VAVE FM-1.</b><br>HARDTEK · TRIBE · TEKNO · ACID</p>

Press PLAY and it plays: a hard kick four to the floor, a **rolling bass** written against it, a **303 acid line**,
hats and claps, all of it from a seed, and all of it moving on its own: every 8 bars a few notes change, the acid's
filter drifts over 32 bars, and every 64 bars the **autopilot** builds and drops into a new section. You steer with
four knobs and sixteen one-button tweaks; your friends can pick it up in a minute.

TAWA is built on [LOAF BREAKER](https://github.com/FLEXOR-R/loaf-breaker) by FLEXOR (its kick synth, drums, effects,
builds and drops), itself built on [CHOPPAH](https://github.com/profikid/fm1-break-choppah) by Laurens Profittlich
and [fm1-base](https://github.com/charlesvestal/fm1-base). The breaks are gone: the sound is generated.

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
| **White key 16** | **DROP**: a build from the next bar (snare roll, the filter rising), then the drop |
| **White key 1** | **NEW TRACK**: a build, then a new track on the drop (stopped: at once) |

## The sixteen white keys (on HOME)

| Key | Tweak | |
| --- | --- | --- |
| 1 | NEW TRACK | a build into a new track (in a style: drawn in it, its tempo gliding there) |
| 2 | NEW ACID | another acid line, the rest kept |
| 3 | NEW BASS | another bass line |
| 4 | NEW DRUMS | other hats and claps |
| 5 | ACID | on / off (lit: on) |
| 6 | BASS | on / off |
| 7 | HATS | on / off |
| 8 | CLAP | the clap and the snare on / off |
| 9 | ACID +12 | held: the acid an octave up |
| 10 | SQUELCH | held: the acid's filter wide open, screaming |
| 11 | SLIDE | held: every acid note slides into the next |
| 12 | KEY UP | the key a fourth up (round the twelve) |
| 13 | ECHO | held: the dub echo |
| 14 | LOCK | lit: the music held as it is (no variation, no new section at a drop) |
| 15 | BREAKDOWN | held: the kick and the bass out, the acid and the hats on |
| 16 | DROP | the build, then the drop |

**HOME again: GENERATOR.** K1 **MUTATION** (how much changes every 8 bars, and how far the acid's filter drifts), K2
**BASS** (its filter and punch), K3 **KEY**, K4 **AUTO DROP** (off, every 32, 64 or 128 bars). **ALGORITHM** on GENERATOR:
the bass's groove (AUTO by the energy, ROLL, OFFBEAT, GALLOP, BOUNCE).

**ALGORITHM on HOME: the STYLE.** LIBRE (the knobs as they are), HARDTEK (175-185 BPM), TRIBE (160-170), ACID TECHNO
(135-145), ACID HARD (148-155), GABBER (180-200, the kick is the bass), TAWA (the free party: another style at every
new track). In a style, every new track is drawn in it: its tempo, kick, energy, acid, bass, groove and key; it comes
in on the next drop, the tempo gliding over the build; the autopilot makes every other drop a new track. The header
shows the track's style.

**The black keys** (LOAF BREAKER's live layout): R8 R16 R32 roll the kick, DUB, two ARP keys (sixteen effects over
everything, the ARP page), TRI X4 X2 (the kick in triplets, on every 16th, doubled), FLT (a filter thrown on the bass
and the acid), KIL (the kicks quiet while held).

Everything else is LOAF BREAKER's and still there: the KICK menu (EDIT: twenty kicks, DISTO, TERROR, the KICK LAB),
the drums, the 64-step sequencer, the FX chain, the MIXER (LFO: BREAK is the bass and acid's fader), SONG's builds and
drops (ENV), SAVE.

**The drums and SEQ.** The generator writes its hats, claps and snares into the pattern playing (an empty pattern gets
them as soon as it plays). Change a drum in SEQ and those drums are yours: the variations, the drops and the knobs
leave them alone, until you press NEW DRUMS or NEW TRACK. The kick is never touched: four to the floor only in a
pattern that has none.

## Install

Take `tawa-X.Y.Z.fwsc` from the latest release (or the artifact of the last CI run) and install it with fm1-base's
web installer (Chrome or Edge, the FM-1 plugged in), or:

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
| `tools/make_teuf_art.py` | The splash, the title and the record's label, drawn from code |
| `.github/workflows/teuf.yml` | CI: engine tests, the FM-1 build and its size, every scenario, sanitizers, a soak |

## Licence and credits

MPL-2.0 ([LICENSE](LICENSE)), as LOAF BREAKER, CHOPPAH and fm1-base. TAWA is built on LOAF BREAKER by FLEXOR, on CHOPPAH
by Laurens Profittlich, on fm1-base by Charles Vestal and felucca-bsp, from Felucca by Leo Kuroshita (Hügelton
Instruments). Its bass and acid are written from scratch for it. M-VAVE and FM-1 are trademarks of their owners; TAWA
is not affiliated with M-VAVE, FLEXOR or Laurens Profittlich.
