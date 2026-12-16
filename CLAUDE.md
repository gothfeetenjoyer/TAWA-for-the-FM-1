# TAWA (code name TEUF): notes for Claude sessions

The firmware is called TAWA (its files tawa*, identity FM-1_8292); inside the code it stays TEUF: `teuf.c`, `tf_*`,
"TEUF" in comments.


Firmware for the M-VAVE FM-1 (JieLi AC791N): a generative free party techno machine (hardtek, tribe, tekno). Built on
LOAF BREAKER (FLEXOR, MPL-2.0, commit 261843b of FLEXOR-R/loaf-breaker), itself on CHOPPAH and fm1-base. LOAF
BREAKER's own long notes (its history, FLEXOR's rules for his repository) stay in its repository; what holds here is
below.

## What TEUF is

- **No breaks.** The break engine (`app/dsp/brk.c`) stays as the clock: one synthesised break, its PCM zeroed,
  `brk_silent(1)` so its voices never run (`brk_render` still counts the steps, the bars, the MIDI clock, the pads'
  timing). No bank (`app/bank_data.h` must not exist: `build.sh` refuses it), no player's breaks (`n_user` 0).
- **The sound of the break's channel is TEUF's**: `tf_render` (`app/dsp/teuf.c`) adds the rolling bass and the 303 acid
  into `mono` right after `brk_render` in `app_render`. So the MIXER's BREAK fader, KILL BREAK, DUCK (the pump under the
  kick, `set.duck` 55 by default), HOME's FILTER (the break's DJ filter), the FILTER and DUB pads and the FX chain all
  act on the bass and the acid.
- **The generator** (`app/dsp/teuf.c`, platform-free, tested in `tests/engine`): `tf_gen_bass` (archetypes against
  the kick: ROLL `.xxx`, OFFBEAT `..x.`, GALLOP `..xx`, BOUNCE `.x.x`; AUTO picks by ENERGY), `tf_gen_acid` (a motif of
  4 or 8 steps and its answers, phrygian, accents, slides, lengths 12/14/15/16/32), `tf_gen_drums` (hats, open hats on
  the offbeats, clap, a snare fill at high energy), `tf_mutate` / `tf_mutate_drums` (a few steps changed, always from
  the seed's patterns: variations never pile up). The same seed gives the same music.
- **The glue** (`app/ui/teuf.c`, in app.c's unity after track.c): settings in `set2.tf[TS_*]` (tagged `TFS_TAG`,
  untagged: defaults), `tf_poll` every UI pass (`app_frame`): the sound to the engine, a variation prepared in every
  8th bar (in on the next bar line), a new section in a build's last bar (in on the drop), the autopilot's drop every
  AUTO bars (`build_click`). Patterns reach the render double-buffered (`tf_pattern`: a `busy` flag, swapped at a bar
  line). The drums are written into the pattern playing (`tf_drums_out`: hat, clap, snare over four bars; the kick
  four to the floor only where the pattern has none). The generator's own changes (variations, a drop's section, a
  knob's) go only into its own drums (`tf_drums_auto`: the pattern and the fingerprint `tf_dhash` of what it last
  wrote); drums edited in SEQ are the player's until NEW DRUMS or NEW TRACK (forced, `tf_gen(1)`).
- **Controls**: HOME › PERFORM K1 ENERGY, K2 ACID, K3 FILTER (bass and acid), K4 DRUM FLT; HOME › GENERATOR K1
  MUTATION, K2 BASS, K3 KEY, K4 AUTO DROP; ALGORITHM on HOME the bass's groove. The white keys on the play pages are
  sixteen tweaks (`tf_key`, `TW_*`): NEW TRACK, NEW ACID, NEW BASS, NEW DRUMS, ACID, BASS, HATS, CLAP (switches),
  ACID +12, SQUELCH, SLIDE (held), FILL (held: the snare and hats saved, put back), ECHO (held), LOCK, BREAKDOWN (held: `kick_hold`, the bass out), DROP. A
  held tweak is let go on any page (`input`'s white key loop). The black keys: the FLEXOR layout, its CHS key FLT.
- **SYNTH** (HOME's third page, `PG_SYN`, ALGORITHM its tabs ACID, BASS, MOD): fine offsets over the macros
  (`tf_sound_t.syn[TFX_*]`) and an LFO on the clock (`lrate`, `ldepth`, `ldest`, `lshape`), in `set2.syn[SY_*]` (the
  rate stored as (idx+6)%10: 0 is 1 bar); NEW TRACK draws them (`tf_pick`), NEW ACID / NEW BASS keep them, saved
  tracks and favourites (`set2.sfav`) carry them. SQUELCH: every note accented, the filter swept from low; SLIDE: the
  slid notes hold their level.
- **The drop bank** (`DS_*`, TRACK › DROP BANK): SNARE, KICK, BOTH, STUTTER, SWEEP, ACID RISE, PITCH UP, BLACKOUT,
  TAPE STOP, HALF TIME, TRIBE, NOISE, RANDOM (among all, last in the turn order `DS_ORD`).
- **Samples** (`app/samples_data.h`, `tools/make_samples.py`, mu-law 44.1 kHz): four kicks (`kick_set_sample`: the
  kick engine plays the sample from each hit, its synth idle). **Oscillators** (`tf_sound_t.bmodel`, `amodel`): the
  bass SAW, REESE (a second saw in `s3`), FM; the acid SAW, FOLD, FM, SUPER (a second saw in `a3`). `set2.tf[TS_SMP]`:
  the kick bits 0-3 (0 the synth), the bass 4-5, the acid 6-7. EDIT on a sampled kick: `kick_render`'s sample path
  reads DRIVE (`intensity`), DISTO (`KICK_TERROR`), TAIL (the SUB's decay: its length) and P DROP (`KS_DROP`: its pitch);
  `kick_pre_go` sets them neutral when one is picked.
- **Gone** (LOAF BREAKER's, the break's): HOME's SPLIT and CHAOS (SELECT: PERFORM, GENERATOR), HOME held's SLICES view
  (the waveform always), SEL + EDIT's BREAK page (KICK, DRUMS), GLO SETTINGS' VIEW and BREAK TIME, the TUTORIAL and the
  first question, the DEMO; their code too (SPLIT, CHAOS, the TUTORIAL: 4 Dec), the BREAK part's few branches left. The break's channel, which carries TEUF's synths, is named SYNTH.
- **Identity**: `FM-1_8292` (fm1.toml `id_prefix`), files `teuf*`. `SET_MAGIC` "TEF1": a LOAF BREAKER save's settings
  are not read (its other objects are). A new FM-1: BEGINNER, no question, no TUTORIAL (`set.tut` 0xFE), KICK 2 (909
  DRIVE, `tf_kick_start`), 175 BPM.
- **The look, "La chair qui danse"** (dried blood bordeaux, textured, no black and white, no skins):
  `app/art_data.h` from `tools/make_tawa_art.py PHOTOS_DIR` (the user's photos, not committed; the font Rubik Wet
  Paint, OFL, in `tools/fonts/`): a 16-colour palette `ART_PAL` (`A_*`), the wood header, the blood wall with a relic a
  page (`art_relic`), the drips, the bark under the boxes (`meat_under`, `skin_block` its sentinel), the painted words,
  the splash. SETUP K1 BOUNCE (`set.skin` bit 6): the ground breathes on the beat. HOME's top: what plays (an info
  line and a roll of the kick, hats, clap, bass and acid, `tf_playing`).

## ALL NIGHTER (allnighter/): the second firmware

A firmware of its own beside TAWA (decided 4 Dec 2026, the project's `claude/all-nighter.md`): Strudel's sound module,
theme "Nuit d'extase" (black and white, 4 greys, the user's photos full screen, boxes with torn edges: `rough`; the
mock-up's FIRST version is the one chosen). Its own identity (`FM-1_2556`, files `allnighter*`), settings
(`OBJ_SETTINGS` at 0xB4000: never TAWA's offsets; the panel's 0xDC000 shared), no Bluetooth. It builds TAWA's
`app/dsp` sound files as its o2 units (`../app/dsp/...`: a change there changes both firmwares; no `brk.c`, no
`brk_fx.c`). `tf_note_on` / `tf_note_off` (teuf.c) play the bass and the acid from MIDI.

- `allnighter/app.c`: settings (scenes: `scene_t`, the live one `set.cur`), MIDI in (in the render, notes placed a
  block late where they landed: `LAT`), SOLO (TAWA's generator on its own 16ths), the mix (five buses, the dub echo in
  the pool, the DJ filter, the LFO), `apply` (the knobs to the engines). It includes `ui/vox.c` (the voices: a
  directory at 0x93000, zones 0x94000..0xB3FFF and XDATA1, append-only to a high water written at BEGIN; SysEx 7D 'A'
  'N'; writes refused while anything plays) and `ui/screen.c` (the pages, every control, `app_expect`).
- The manual: `allnighter/MANUAL.md` (French, the user's). The VOX page: `allnighter/site/vox.html`. Strudel:
  `allnighter/strudel/*.js`; the kit `allnighter/strudel/fm1.js` (on the site as `fm1.js`, loaded by a fetch + eval
  line): `fm1(pattern)` routes plain Strudel (s("bd"), s("bass"), s("vox:3") ...) to the FM-1's channels and notes,
  `FM1CC` names the CC. The FM-1 makes the sound: Strudel's own sounds driven from the FM-1 (a controller, 5 Dec) or
  played through it over USB (the hybrid) lagged or failed on the user's PC and were taken out.
- Checks: `allnighter/tests/basic.txt`, `allnighter/tests/vox.txt` (`tools/make_vox_scenario.py` writes it), a soak
  (`tools/soak_allnighter.py`), all under the sanitizers in CI. `./build.sh allnighter [--host]`; the art
  `tools/make_allnighter_art.py` (commits `allnighter/art_data.h`). CI builds both; Pages: `index.html`
  (`tools/site_index.html`) links `tawa.html`, `allnighter.html` and `vox.html`. The site is in "Nuit d'extase" too:
  the front page, VOX, and ALL NIGHTER's installer (`allnighter/site/theme.css` and `theme.html`, which
  `tools/make_installer.py` puts into fm1-base's installer page, its pictures inside as data: URLs). TAWA's installer is in its own look
  (`app/site/theme.css`, `theme.html`, `tawa_splash.png`, `tawa_bark.png`: the art script writes the pictures); its
  manual is `MANUAL.md` (French). The photos for the web: `allnighter/site/nuit1..4.png` (the art script writes them).

## Checks before anything ships

- `./build.sh test`: the engine (TEUF's tests first: bounds, no NaN at the extremes, the bar-line swap, the silent
  break's steps).
- `./build.sh --host`, then `sh tests/scenarios.sh`: TEUF's scenarios (`teuf`, `teuf_beginner`) and the inherited ones
  that still hold must pass; those in `tests/scenarios/LOAF_ONLY` may fail their checks, none may crash.
- The same under AddressSanitizer and UBSan (CI: `CC` a wrapper adding `-fsanitize=address,undefined`), and a soak:
  `python3 tools/soak.py --minutes 20 --seed 7`.
- The render's cost: compare `app_render` in callgrind against the last release under the same load (12 s playing).
  TEUF's voices cost about what the break's did (0.9.10x LOAF with kick and drums: +5 %).
- The device build (CI: `.github/workflows/teuf.yml`, the JieLi toolchain is fetched there): flash, RAM and pool fit.

## Layout

`app/app.c` is the core (settings, patterns, MIDI, the render); it ends by including `app/ui/*.c` in order (common,
fx, pads, keys, bta, global, ovl, seq, kick, perc, mixer, track, teuf, tutor, screen, cdj, main): one unity build, so
a page file sees what the files before it define. `app/dsp/*.c` are separate `o2` units (brk, brk_fx, kick, perc, ovl,
teuf ...).

## Hard rules (LOAF BREAKER's, all still true)

- `app/dsp/` stays platform-free: no `plat_*`, no fm1-base headers, no libc beyond `<stdint.h>`. It must build with
  plain `cc` (tests/engine) and as fm1-base `o2` units.
- **No double precision** anywhere in `app/` (the device build rejects it): `f` suffix on every float literal, no
  `math.h` in dsp (use `brk_math.h`). `tests/engine/run.sh` builds with `-Wdouble-promotion -Werror`.
- No 64-bit division on the device (no libgcc `__udivdi3`): keep sample maths in 32 bits.
- The render (`app_render`, `brk_render`, `tf_render`) runs in the audio interrupt: no flash writes, no blocking, no
  allocation. Main loop → render through setters (single words, or a struct copied whole and read once a block) and
  queues. It must stay under its 5.8 ms block, or audio glitches and the watchdog resets the FM-1; `APP_OVERLOAD`
  sheds FX slots as a last resort.
- RAM is nearly full (96 KB): new state goes in the pool (`PLAT_POOL` in the app, `BRK_POOL` in dsp), as TEUF's does.
- Flash writes stall audio: only on SAVE or while stopped.
- Settings (`settings_t`) are at the store object's 3840 bytes: new ones go into `set2` (after the KICK LAB in its
  object), each field's default 0 or tagged. Store objects ≤ 3840 B.
- Strings drawn into a fixed buffer: count the bytes (a 24-byte `t` overran with "NO MOTION ON THIS PATTERN": found by
  AddressSanitizer, fixed).
- No Bluetooth (`ble = false`, `bt_audio = false` in `app/fm1.toml`).

## Commands

```
scripts/bootstrap.sh    # once: fm1-base (submodule), JieLi toolchain, AC79 SDK files, Python packages
./build.sh test         # engine tests (fast, run after every dsp change)
./build.sh              # firmware: app/build/tawa.fwsc (needs bootstrap; Docker/OrbStack on macOS)
./build.sh --host       # host simulator: app/build/host/tawa_host SCENARIO OUTDIR
sh tests/scenarios.sh   # every scenario
./build.sh flash        # install over USB-MIDI (docs/FLASHING.md)
python3 tools/make_tawa_art.py PHOTOS --preview /tmp/art   # app/art_data.h: the palette, textures, relics, words, splash
```

## Platform facts (fm1-base 317cb86)

44.1 kHz stereo, 256-frame blocks; 581,564 B app flash; 96 KB RAM + 336 KB pool; 240×240 screen; 27 keys
(16 white / 11 black, `PLAT_WHITE_KEYS` / `PLAT_BLACK_KEYS`; in scenarios w0..w15, b0..b10); 14 buttons (`B_*`), 7
encoders (`EN_*`), MASTER pot. Store objects ≤ 3840 B; data area 0x97000–0xDFFFF, XDATA0 0x93000–0x96FFF, XDATA1
0xE5000–0xFBFFF (keep bytes 0xF00–0xF07 of each XDATA sector erased).
