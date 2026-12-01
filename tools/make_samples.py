#!/usr/bin/env python3
"""TAWA's samples: the sampled kicks and basses, from WAV files to app/samples_data.h (mu-law, 8 bits, 44.1 kHz mono).

  tools/make_samples.py KICK_DIR BASS_DIR

Each sample: trimmed (a kick from its hit, a bass note from its first strong attack), faded out at its end, its pitch
found (the kicks with a key: repitched to the track's; the basses: played at every note of the bass line).
"""
import sys
import wave
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
SR = 44100
# name on the screen, file, kind (K kick, B bass), seconds kept, from (s, None: the first strong attack), key over A
# (None: found, or for a kick none: never repitched)
LIST = [
    ("HARDTEK", "kick/techno-kick-hardtek_165bpm.wav", "K", 0.32, 0.0, None),
    ("TEKNO A", "kick/tekno-bass-kick_A_minor.wav", "K", 0.34, 0.0, 0),
    ("KICKBASS D#", "kick/tekno-kickbass_175bpm_D#_minor.wav", "K", 0.34, 0.0, 6),
    ("BOUNCE F#", "kick/hardbounce-synth-bass-kick_160bpm_F#.wav", "K", 0.36, 0.0, 9),
    ("BLADE", "bass/blade-techno-bass-line_135bpm_F#_minor.wav", "B", 0.30, None, None),
    ("WOBBLE", "bass/looperman-l-7359232-0432536-wow-wooble-bass.wav", "B", 0.34, None, None),
    ("STAB", "bass/uk-garage-stab-working.wav", "B", 0.28, 0.0, None),
]


def load(path):
    w = wave.open(str(path))
    n, sr, ch, sw = w.getnframes(), w.getframerate(), w.getnchannels(), w.getsampwidth()
    if sw != 2:
        raise SystemExit(f"{path}: 16-bit WAV only")
    x = np.frombuffer(w.readframes(n), np.int16).reshape(-1, ch).mean(1) / 32768.0
    if sr != SR:                         # (linear resampling: enough for these)
        x = np.interp(np.arange(0, len(x) * SR / sr) * sr / SR, np.arange(len(x)), x)
    return x


def attack(x):
    """the first strong attack: where the level first gets to half its peak, from a bit before"""
    env = np.abs(x)
    i = int(np.argmax(env > 0.5 * env.max()))
    return max(0, i - int(0.004 * SR))


def pitch(x):
    """the fundamental (Hz), by autocorrelation over 35..400 Hz, after the attack's first 30 ms"""
    y = x[int(0.03 * SR):int(0.03 * SR) + 4096]
    y = y - y.mean()
    c = np.correlate(y, y, "full")[len(y) - 1:]
    lo, hi = int(SR / 400), int(SR / 35)
    lag = lo + int(np.argmax(c[lo:hi]))
    return SR / lag


def speaker_level(x):
    n = int(0.25 * SR)
    X = np.fft.rfft(x[:n], n)
    return float(np.sqrt((np.fft.irfft(X * (np.fft.rfftfreq(n, 1 / SR) >= 150), n) ** 2).mean()))


def speaker_match(x, target=0.22):
    """x (peak 1) bent by tanh(g x) / tanh(g), g found so its level over 150 Hz is target (or as near as g allows)"""
    lo, hi = 0.05, 12.0
    for _ in range(30):
        g = (lo + hi) / 2
        y = np.tanh(g * x) / np.tanh(g)
        lo, hi = (g, hi) if speaker_level(y) < target else (lo, g)
    return np.tanh(g * x) / np.tanh(g)


def mulaw(x):
    x = np.clip(x, -1, 1)
    return np.round((np.sign(x) * np.log1p(255 * np.abs(x)) / np.log(256) + 1) * 127.5).astype(np.uint8)


def main():
    kd, bd = Path(sys.argv[1]), Path(sys.argv[2])
    out, table = [], []
    for name, f, kind, sec, start, key in LIST:
        x = load((kd if kind == "K" else bd) / Path(f).name)
        s = attack(x) if start is None else int(start * SR)
        x = x[s:s + int(sec * SR)]
        x = x / max(1e-6, np.abs(x).max())
        if kind == "K":                  # (as loud on the FM-1's small speaker: its part over 150 Hz, the first 250 ms,
            x = speaker_match(x)         # to one level, a sub-heavy kick saturated till it gets there)
        x = x * 0.95
        fade = int(0.02 * SR)
        x[-fade:] *= np.linspace(1, 0, fade)
        midi = 69 + 12 * np.log2(pitch(x) / 440.0)
        if kind == "B":                  # (its note in the bass's octave, A1..G#2: the least repitch)
            while midi < 33 - 0.5:
                midi += 12
            while midi >= 45 - 0.5:
                midi -= 12
        c = "S_" + "".join(ch if ch.isalnum() else "_" for ch in name)
        out.append(f"static const uint8_t {c}[{len(x)}] = {{\n")
        b = mulaw(x)
        for i in range(0, len(b), 32):
            out.append("    " + ",".join(str(v) for v in b[i:i + 32]) + ",\n")
        out.append("};\n")
        k = -1 if key is None else key
        table.append(f'    {{"{name}", {c}, {len(x)}u, {midi:.2f}f, {k}}},   /* {kind}, {f} */\n')
        print(f"{name:12} {kind} {len(x) / SR:.2f} s  pitch {440 * 2 ** ((midi - 69) / 12):6.1f} Hz (MIDI {midi:.1f})"
              f"  over 150 Hz {speaker_level(x):.3f}")
    with open(ROOT / "app/samples_data.h", "w") as h:
        h.write("/* SPDX-License-Identifier: MPL-2.0 */\n/* TEUF: the sampled kicks and basses, made by "
                "tools/make_samples.py: mu-law, 8 bits, 44.1 kHz mono. Regenerate it, don't edit it. */\n"
                "#pragma once\n#include <stdint.h>\n")
        h.writelines(out)
        h.write("typedef struct {\n    const char *name;\n    const uint8_t *pcm;\n    uint32_t len;\n"
                "    float midi;                          /* its pitch */\n"
                "    int8_t key;                          /* a kick's key over A (repitched to the track's), -1 none */\n"
                "} tf_sample_t;\n")
        h.write(f"#define TF_KICKS 4u\n#define TF_BASSES 3u\nstatic const tf_sample_t TF_SMP[{len(table)}] = {{\n")
        h.writelines(table)
        h.write("};\n")


main()
