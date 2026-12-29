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
  into `mono` right after `brk_render` in `app_render`. So the MIXER's SYNTH fader, KILL SYNTH, DUCK (the pump under the
  kick, `set.duck` 55 by default), HOME's FILTER (the break's DJ filter), the FILTER and DUB pads and the FX chain all
  act on the bass and the acid.
- **The generator** (`app/dsp/teuf.c`, platform-free, tested in `tests/engine`): `tf_gen_bass` (archetypes against
  the kick: ROLL `.xxx`, OFFBEAT `..x.`, GALLOP `..xx`, BOUNCE `.x.x`; AUTO picks by ENERGY), `tf_gen_acid` (a motif of
  4 or 8 steps and its answers, phrygian, accents, slides, lengths 12/14/15/16/32), `tf_gen_drums` (hats, open hats on
  the offbeats, clap, a snare fill at high energy), `tf_mutate` / `tf_mutate_drums` (a few steps changed, always from
  the seed's patterns: variations never pile up). The same seed gives the same music.
- **The glue** (`app/ui/teuf.c`, in app.c's unity after track.c): settings in `set2.tf[TS_*]` (tagged `TFS_TAG`,
  untagged: defaults), `tf_poll` every UI pass (`app_frame`): the sound to the engine, a variation prepared in every
  8th bar (in on the next bar line), the autopilot's drop every AUTO bars (`build_click(0)`; OFF by default). A drop
  changes nothing: the same acid, bass and drums come back (only PARTY draws a new track, every other drop). What waits
  for a bar line or the drop (the PC's track, NEW TRACK, a saved one: `tf_recall`) comes in whole in the 16th before it
  (`tf_line`: the tempo, the drums, the kick), the engine turning the sound and the patterns on the line itself
  (`tf_set_next`). Patterns reach the render double-buffered (`tf_pattern`: a `busy` flag, swapped at a bar
  line). The drums are written into the pattern playing (`tf_drums_out`: hat, clap, snare over four bars; the kick
  four to the floor only where the pattern has none). The generator's own changes (variations, a
  knob's) go only into its own drums (`tf_drums_auto`: the pattern and the fingerprint `tf_dhash` of what it last
  wrote); drums edited in SEQ are the player's until NEW DRUMS or NEW TRACK (forced, `tf_gen(1)`).
- **Controls**: HOME › PERFORM K1 ENERGY, K2 ACID, K3 FILTER (bass and acid), K4 DRUM FLT; HOME › GENERATOR K1
  MUTATION, K2 BASS, K3 KEY, K4 KICK VAR (AUTO DROP: SONG › DROP K3); ALGORITHM on HOME the bass's groove. The white
  keys on the play pages are sixteen tweaks (`tf_key`, `TW_*`): NEW TRACK, NEW ACID, NEW BASS, NEW DRUMS, ACID, BASS, HATS, CLAP (switches),
  ACID +12, SQUELCH, SLIDE (held), FILL (held: the snare and hats saved, put back), KICK VAR (tapped or held), LOCK, BREAKDOWN (held: `kick_hold`, the bass out), DROP. A
  held tweak is let go on any page (`input`'s white key loop). The black keys: the FLEXOR layout, its CHS key FLT.
  DUB's key is the echo (the delay after the chain, `brk_fx.c` `fx_samples`): the bass and the acid sent, the
  snare, hats and clap through `echo` (app.c), never the kick; held, the bass and the acid step back; `DUB_RET` its
  loudness, its loop clean (`dl_c_t.dub`; the DELAY slot's `soft` kills a loud repeat at once), its echoes under the
  kick (`brk_fx_echo_duck`, DUCK's envelope: without it the limiter pushes the kick down 6 dB). Judge its loudness over
  300 Hz and A-weighted, not by the peak: a dark echo is not heard (test `tests/scenarios/teuf_dub.txt`).
- **KICK VAR** (`tf_kick_var`, `KBAR`: bars, their hits in thirds of a 16th with a level, a pitch and a drive; eight for
  each kind of track, the seed and the 16 bars pick among them). The rules, the user's own and measured on KT-Klizm's
  records: rare; kicks only added, never one taken away (a pause is BREAKDOWN's, the player's); all on the phrase's last
  beat, two at most, the rest of the bar bit for bit as without. The kind (`tf_kick_kind`) is read from the bass playing
  and the groove's snare (a tribal one: the added kicks off its hits). BOUNCE's, off the beat, are the ones the user likes
  (their "Desert cat"): leave them. The drive follows ENERGY (`kvar_drv`, all of it from 80). `kvar_at` (app.c) says on
  each step whose kicks play: the pattern's, or a variation's, by itself (`set2.kvar`, a machine setting, OFF by default;
  only where the pattern's kick is four to the floor, never in a build nor under LOCK) or its key's (`tf_kick_held`:
  tapped one bar, held every other). A hit's look (`kick_look_t`: length, level, pitch, drive) goes with it to
  `kick_render`, the sampled kick's too, cut short only by another in its own beat; the bass rests under the added kicks
  (`tf_rests`). OFF is bit for bit the kick as it was. Test `tests/scenarios/teuf_kvar.txt`.
- **SYNTH** (HOME's third page, `PG_SYN`, ALGORITHM its tabs ACID, BASS, MOD): fine offsets over the macros
  (`tf_sound_t.syn[TFX_*]`) and an LFO on the clock (`lrate`, `ldepth`, `ldest`, `lshape`), in `set2.syn[SY_*]` (the
  rate stored as (idx+6)%10: 0 is 1 bar); NEW TRACK draws them (`tf_pick`), NEW ACID / NEW BASS keep them, saved
  tracks and favourites (`set2.sfav`) carry them. SQUELCH: every note accented, the filter swept from low; SLIDE: the
  slid notes hold their level.
- **The drops** (`drop_start_k`, the render's build in `app_render`): by hand (`build_click(1)`: DROP's key, SEL + ENV)
  from the next beat to a line of 2 bars, a bar at least (`build_steps`, `build_grid`); held (`build_hold`): on till it
  is let go; AUTO DROP, a set's QUEUE and SONG's items: BUILD's bars whole from the next bar line. Styles (`DS_*`: seven,
  on the old thirteen's numbers, `ds_of` the nearest of an older save's or set's): AUTO (`tf_build` picks from what
  plays), ROLL (the kick's rhythm tightening; CLAP off: the kick rolls), ACID (off: it stays off, ROLL instead), STUTTER
  (`stut_step`: the bass, the acid and the drums on the same steps), FILTER, SILENCE, TAPE. `tf_build`: the density and
  the gap from ENERGY, the riser's note from the key. A build must not fade out: over 150 Hz it stays as loud as the
  music (measured; the old ones lost 10 to 18 dB). SONG starts empty (`trk_no_demo` clears the old demo track).
- **Samples** (`app/samples_data.h`, `tools/make_samples.py`, mu-law 44.1 kHz): four kicks (`kick_set_sample`: the
  kick engine plays the sample from each hit, its synth idle). **Oscillators** (`tf_sound_t.bmodel`, `amodel`): the
  bass SAW, REESE (a second saw in `s3`), FM; the acid SAW, FOLD, FM, SUPER (a second saw in `a3`). `set2.tf[TS_SMP]`:
  the kick bits 0-3 (0 the synth), the bass 4-5, the acid 6-7. EDIT on a sampled kick: `kick_render`'s sample path
  reads DRIVE (`intensity`), DISTO (`KICK_TERROR`), TAIL (the SUB's decay: its length) and P DROP (`KS_DROP`: its pitch);
  `kick_pre_go` sets them neutral when one is picked.
- **VOICES** (`app/dsp/voice.c`, HOME's fourth page `PG_VO`, `set2.vo` / `vs` / `svs`): eight samples of the player's in
  flash (`VO_AT` 0x97000, `VO_CAP` 116 KB, IMA ADPCM 16 kHz, one CRC over the bank: `vo_scan`), one voice at a time, placed
  by hand only (the user's rule: nothing automatic; never a kick cut). Keys 1-8 on VOICE, SEL + 1-8 elsewhere; R8 R16 R32 held on
  VOICE: the chosen one again at the pad's RATE (`vo_repeat`; not recorded as steps; elsewhere the rolls as ever); steps
  `vo_seq_t` (24, over 8 bars, each its condition and four locks) kept with the track. Mixed over the whole mix right
  before the final limiter, clipped in the room the mix leaves (before that it pushed the kick down 2.4 to 5 dB); no voice:
  bit for bit the sound without them. Cost (callgrind, no voice 100): 104 to 110, 114 with DUB held. SysEx zone 1
  (`voice_sysex`: the bank refused while playing), level 8; the page bakes the voices (`bake`, `vSend`, view `voix`).
  Tests `test_voice` (engine), `tests/scenarios/teuf_voice.txt`, `tests/site/voix.test.js` (the fake FM-1: `fake.js`).
  WIPE MEMORY erases them. The bank's last 8 KB (0xB2000 on) are also where LILY keeps its settings: a bank that full
  and a LILY save spoil each other (seen in the code, not fixed).
- **Gone** (LOAF BREAKER's, the break's): HOME's SPLIT and CHAOS (SELECT: PERFORM, GENERATOR), HOME held's SLICES view
  (the waveform always), SEL + EDIT's BREAK page (KICK, DRUMS), GLO SETTINGS' VIEW and BREAK TIME, SONG's breaks
  (TRACKS' K4, DROP SYNTH), GROOVE's BREAK ROWS, ARP's HOME K4 tab, the TUTORIAL and the
  first question, the DEMO; their code too (SPLIT, CHAOS, the TUTORIAL: 4 Dec), the BREAK part's few branches left. The break's channel, which carries TEUF's synths, is named SYNTH.
- **Identity**: `FM-1_8292` (fm1.toml `id_prefix`), files `tawa*`. `SET_MAGIC` "TEF1": a LOAF BREAKER save's settings
  are not read (its other objects are). A new FM-1: BEGINNER, no question, no TUTORIAL (`set.tut` 0xFE), KICK 2 (909
  DRIVE, `tf_kick_start`), 175 BPM.
- **The look, "La chair qui danse"** (dried blood bordeaux, textured, no black and white, no skins):
  `app/art_data.h` from `tools/make_tawa_art.py PHOTOS_DIR` (the user's photos, not committed; the font Rubik Wet
  Paint, OFL, in `tools/fonts/`): a 16-colour palette `ART_PAL` (`A_*`), the wood header, the blood wall with a relic a
  page (`art_relic`), the drips, the bark under the boxes (`meat_under`, `skin_block` its sentinel), the painted words,
  the splash. SETUP K1 BOUNCE (`set.skin` bit 6): the ground breathes on the beat. HOME's top: what plays (an info
  line and a roll of the kick, hats, clap, bass and acid, `tf_playing`).
- **SETS** (`app/site/sets.html`, the PC's library and playlists): SysEx zone 3, `main.c set_sysex` (INFO, NOW, PLAY at
  the bar line or on a DROP with a tempo and a name, KEY / KEEP / FREE GENERATOR's keys), `tg.pc` (the track waiting
  for its DROP, its name in HOME's info line), `tf_sane` (whatever a file held made safe); test
  `tests/scenarios/teuf_pcset.txt`. The page offline (`sets-sw.js`, scope "sets"; `sets.webmanifest`; the font from `tools/fonts`: the Pages workflow copies them; the page itself from the network first, 2 s at most: from the cache first, the player saw the version before after each push), tags and colours, the history (`db.history`), the stage (wake lock), the score out of 100 of a sound against what plays (`score`: the kick, the key, the tempo, the energy, the acid, the groove, `WEIGHT` from how much each moves the spectrum; 75 and up is compatible; `ranked`, `compat`, `nextFor`: what plays and its other takes (its seed) never proposed, none compatible: the best score; `suggest`: proposed by itself from the last tab of sounds opened (`src`) each time what plays changes, one picked by hand (`picked`) left alone), a sound adapted to it (`adapted`: its key, kick and tempo, in what is sent, never in what is kept), the settings (view `params`, `PARAMS`, a localStorage key each, `DEF`: no checkbox anywhere else), the set's curve, smart playlists (`rules`), banks (`bank`), variants (TA/TB/TD + 1, page only), sharing (`#p=`, `qrcode.js`: qrcode-generator 2.0.4, MIT), a sound's settings in a set (`opts`: arrival, drop style and build, bars) and the chain (`autoStep`) rehearsals recorded from the FM-1's USB input (`fmInput`, raw; WAV through an AudioWorklet or Opus, written to OPFS `rec/` as they come, markers to Audacity labels) and 8 s previews (IndexedDB `tawa-sets`, `peaks` in the track), on protocol level 2 (INFO's 10th byte: QUEUE, cmd 7, the FM-1 holding the next track for its bar line or starting its build so the drop lands there, `tf_pc_due`; NOW's clock, `tg.barn`; test `tests/scenarios/teuf_pcqueue.txt`); level 3: SCENE (cmd 8: energy, acid, bass, mutation, acid / bass off, the SYNTH fine settings and LFO depth over what plays, its seed kept: a sound's states, `t.states`) and the glide (QUEUE when 2: `tg.gl`, `tf_glide` moving those over its bars to the track waiting, energy at the bar lines, the track in at the last; NOW's byte TL+8; test `tests/scenarios/teuf_pcglide.txt`); level 4: KIT (cmd 9: the drums of the pattern playing as `tf_kit_get` packs them, whether they're the player's, `set.kick` and `set.ksyn`) and HOLD (cmd 10, routed through the canvas as zone 2: those held for the next PLAY / QUEUE, `tg.kit`, the kick made safe by `tf_kick_sane`, put in by `tf_drums_due` with the track's drums; test `tests/scenarios/teuf_pckit.txt`), training (`train`, page only); level 5: SCREEN (cmd 11, `set_screen`: the page pulls the rows changed since its last pass from `scr`, a copy of the screen in the pool that `rows_send` and `scr_fill` keep while the page looks, coded as fm1-base's mirror codes rows, never more than the SysEx ring takes now; fm1-base's own mirror (`mirror = true`) pushes every change and, with TAWA's textures, starves past the top rows that move; test `tests/scenarios/teuf_pcscreen.txt`), level 7 (6: a test build's, never on main): the player's ACID / BASS switches kept when a track comes in (HATS and CLAP always were), when + 16 its own ones (test `tests/scenarios/teuf_hands.txt`), the page's 📺 Écran (the deck moved beside it); tested against a fake FM-1 by `sh tests/site/run.sh` (not in CI; the frames it sent then replayed in the simulator). A saved sound is its 28 bytes and its seed: **a change in what a seed plays must
  be gated on a bit of the track** (`TF_GEN_VER`; TS_KIND's bits 6-7 are free), or the player's sets change sound.

## ALL NIGHTER (allnighter/): the second firmware

A firmware of its own beside TAWA (decided 4 Dec 2026), theme "Nuit d'extase" (black and white, 4 greys, the user's
photos full screen, boxes with torn edges: `rough`; the mock-up's FIRST version is the one chosen). Its own identity
(`FM-1_2556`, files `allnighter*`), settings (`OBJ_SETTINGS` at 0xB4000, `SET_MAGIC` "ALN3": never TAWA's offsets; the
panel's 0xDC000 shared), no Bluetooth.

**Since 2.0 (19 Dec 2026, the user's plan `notes/plan-fm1-controleur-strudel.md` in the project files): Strudel's
controller.** The computer makes all the sound (Strudel, the user's own samples); the FM-1 has no sound engine
(`app_render` is silence, nothing of `app/dsp` built in, no voices, no SOLO) and only sends and shows. The 5 Dec
attempts (the FM-1 sending CC that the code read with `midin`: too late, Strudel schedules 0.1 s ahead and a sound
keeps its values to its end; the "hybrid", Strudel's audio through the FM-1 over USB: no sound on the user's PC) stay
out. What makes 2.0 work is the kit's **direct path**:

- The kit, `allnighter/strudel/fm1ctl.js` (on the site as `fm1ctl.js`), one line at the top of the code:
  `await (async () => { globalThis.FM1 || (0, eval)(await (await fetch('…/fm1ctl.js')).text()); })();` (loaded once,
  kept across evaluations; **`FM1`, not `fm1`: Strudel has a control named `fm1`**). It hooks superdough's
  `SuperdoughAudioController.getOrbit` so each track's orbit (101..108, pads 109) goes through a console strip (HP, LP,
  LFO filter, level, gate for mute and solo, echo and reverb sends), and `SuperdoughOutput.destinationGain` into its
  master (blackout gate, the returns, a 3-band EQ for the kills, the DJ filter, drive, ROLL as a delay line looped
  on itself, TAPE STOP as a delay whose time grows, a limiter). The FM-1's MIDI goes straight to these nodes
  (Web MIDI, not `midin`): 3 to 17 ms measured against 250 ms to 1.3 s through the scheduler.
- The musical path: `FM1.piste(n, 'NAME', pat | {A..H})` (variations latched at the cycle: `latch`),
  `FM1.k(n, knob, 'NAME')` (a macro, a signal 0..1), `FM1.pads([...])` (played by `superdough` at once),
  `FM1.sections([...], {every})`. A variation or section asked lands on the first bar line the scheduler hasn't sent
  (`ask`, from the clock's last step), never by the order of queries: strudel.cc's drawer queries the pattern 2 cycles
  ahead whenever the code has a painter (punchcard, scope), which made 2.0 switch 3 or 4 sixteenths late.
  `FM1.k` gives 0.5 at the knob's middle (64). A clock (`pure().segment(16).onSchedule(tick, true)`, registered as the label
  `fm1clock` whenever the code has a label, and stacked in each piste as a fallback) gives the bar's audio time: mutes
  at the bar, the LFOs, the roll's grid, REC, the beat to the FM-1's screen (SysEx stamped to the audio's time).
- The protocol is in `allnighter/app.c`'s header and the manual: the FM-1 sends CC (track n on channel n, globals on
  16, pads notes 36..51 on 16); the kit sends SysEx `7D 41 4E` 10 hello (the FM-1 answers 50 and dumps its state), 11
  names, 12 meters, 13 beat, 14 text. The FM-1 owns the state (scenes, morph, saved); the kit mirrors it.
- `allnighter/app.c`: settings (`scene_t`: tracks' values `tp[8][NTP]`, variations, globals `g[NGP]`, mutes, solos),
  the MIDI out queue (`midi_put`, `midi_flush` by `plat_midi_out_room`), the kit's SysEx (`app_sysex`). `ui/screen.c`:
  the pages MIX, PISTE, MOTIFS, PADS, MACROS, FX, SET, every control, `app_expect`.
- The manual: `allnighter/MANUAL.md` (French, the user's). Templates `allnighter/strudel/01-demo.js`, `02-nuit.js`.
- Checks: `allnighter/tests/basic.txt` (the kit's SysEx played by hand, what goes out checked), a soak
  (`tools/soak_allnighter.py`), all under the sanitizers in CI; the kit itself in Chromium against Strudel's engine:
  `sh allnighter/tests/kit/run.sh` (not in CI: npm). `./build.sh allnighter [--host]`; the art
  `tools/make_allnighter_art.py` (commits `allnighter/art_data.h`). CI builds both; Pages: `index.html`
  (`tools/site_index.html`) links `tawa.html`, `allnighter.html` and `fm1ctl.js`. The site is in "Nuit d'extase" too:
  the front page and ALL NIGHTER's installer (`allnighter/site/theme.css` and `theme.html`, which
  `tools/make_installer.py` puts into fm1-base's installer page, its pictures inside as data: URLs). TAWA's installer is
  in its own look (`app/site/theme.css`, `theme.html`, `tawa_splash.png`, `tawa_bark.png`: the art script writes the
  pictures); its manual is `MANUAL.md` (French). Its drawings `docs/img/manuel/*.png`
  are made by `node tools/manuel/dessins.js` from `tools/manuel/dessins.html` (fm1-base's panel, the simulator's screens
  `ecran-*.png`). The photos for the web: `allnighter/site/nuit1..4.png` (the art script
  writes them).

## Checks before anything ships

- `./build.sh test`: the engine (TEUF's tests first: bounds, no NaN at the extremes, the bar-line swap, the silent
  break's steps).
- `./build.sh --host`, then `sh tests/scenarios.sh`: TEUF's scenarios (`teuf*`) and the inherited ones
  that still hold must pass; those in `tests/scenarios/LOAF_ONLY` may fail their checks, none may crash.
- The same under AddressSanitizer and UBSan (CI: `CC` a wrapper adding `-fsanitize=address,undefined`), and a soak:
  `python3 tools/soak.py --minutes 20 --seed 7`.
- The render's cost: compare `app_render` in callgrind against the last release under the same load (12 s playing).
  TEUF's voices cost about what the break's did (0.9.10x LOAF with kick and drums: +5 %).
- The device build (CI: `.github/workflows/teuf.yml`, the JieLi toolchain is fetched there): flash, RAM and pool fit.

## Layout

`app/app.c` is the core (settings, patterns, MIDI, the render); it ends by including `app/ui/*.c` in order (common,
fx, pads, keys, global, ovl, seq, kick, perc, mixer, track, teuf, screen, cdj, main): one unity build, so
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
