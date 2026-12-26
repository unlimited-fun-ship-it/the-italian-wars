#!/usr/bin/env python3
"""Generate the original audio for The Italian Wars.

All music and sound effects are synthesized by this script from scratch:
no samples, recordings, external music, or third-party audio are used.
The output is dedicated to the public domain / CC0 so it fits the project's
CC BY-NC-SA 4.0 + source-availability licence without any extra restriction.

Usage: python3 tools/build_audio.py
Requires: Python 3.10+ and numpy.
"""
from __future__ import annotations

import math
import pathlib
import wave

import numpy as np

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "audio"
SR = 22050

NOTE_BASE = {"C": 0, "C#": 1, "Db": 1, "D": 2, "D#": 3, "Eb": 3, "E": 4, "F": 5, "F#": 6, "Gb": 6, "G": 7, "G#": 8, "Ab": 8, "A": 9, "A#": 10, "Bb": 10, "B": 11}


def hz(note: str) -> float:
    name = note[:-1]
    octave = int(note[-1])
    midi = 12 * (octave + 1) + NOTE_BASE[name]
    return 440.0 * 2.0 ** ((midi - 69) / 12.0)


def add(buffer: np.ndarray, start: float, signal: np.ndarray, gain: float = 1.0) -> None:
    start_index = int(round(start * SR))
    if start_index >= buffer.size:
        return
    end = min(buffer.size, start_index + signal.size)
    buffer[start_index:end] += signal[: end - start_index] * gain


def pluck(note: str, duration: float, seed: int, brightness: float = 1.0) -> np.ndarray:
    """A lute-like plucked string: decaying harmonics plus a short attack noise."""
    frequency = hz(note)
    t = np.arange(int(duration * SR), dtype=np.float64) / SR
    envelope = (1.0 - np.exp(-t * 240.0)) * np.exp(-t * 4.8 / max(duration, 0.2))
    out = np.zeros_like(t)
    for harmonic in range(1, 8):
        amplitude = (1.0 / harmonic ** (1.55 - 0.22 * brightness)) * math.sin(0.37 * harmonic + seed * 0.7)
        out += amplitude * np.sin(2.0 * math.pi * frequency * harmonic * t + 0.13 * harmonic)
    out *= envelope
    rng = np.random.default_rng(seed)
    attack = rng.standard_normal(out.size) * np.exp(-t * 90.0) * 0.06
    out += attack
    return out


def flute(note: str, duration: float, seed: int) -> np.ndarray:
    """A recorder-like breathy tone with a small vibrato."""
    frequency = hz(note)
    t = np.arange(int(duration * SR), dtype=np.float64) / SR
    vibrato = 0.0028 * np.sin(2.0 * math.pi * 5.0 * t + seed)
    phase = 2.0 * math.pi * frequency * np.cumsum(1.0 + vibrato) / SR
    out = np.zeros_like(t)
    for harmonic, amplitude in ((1, 1.0), (2, 0.24), (3, 0.10), (4, 0.04)):
        out += amplitude * np.sin(phase * harmonic + 0.2 * harmonic)
    attack = np.clip(t / 0.07, 0.0, 1.0)
    release = np.clip((duration - t) / 0.12, 0.0, 1.0)
    breath = np.random.default_rng(1000 + seed).standard_normal(t.size) * 0.018 * np.exp(-t * 2.0)
    return (out * attack * release + breath) * 0.55


def strings(note: str, duration: float, seed: int, low: bool = False) -> np.ndarray:
    """A soft bowed-string pad, or a darker low drone."""
    frequency = hz(note)
    t = np.arange(int(duration * SR), dtype=np.float64) / SR
    vibrato = 0.0022 * np.sin(2.0 * math.pi * (3.8 if low else 4.7) * t + seed)
    phase = 2.0 * math.pi * frequency * np.cumsum(1.0 + vibrato) / SR
    out = np.zeros_like(t)
    harmonics = 7 if low else 6
    for harmonic in range(1, harmonics + 1):
        amplitude = 1.0 / (harmonic ** (1.25 if low else 1.45))
        out += amplitude * np.sin(phase * harmonic + 0.17 * harmonic)
    attack = np.clip(t / 0.28, 0.0, 1.0)
    release = np.clip((duration - t) / 0.35, 0.0, 1.0)
    return out * attack * release * (0.34 if low else 0.20)


def low_drum(start_frequency: float, duration: float, gain: float, seed: int) -> np.ndarray:
    t = np.arange(int(duration * SR), dtype=np.float64) / SR
    envelope = np.exp(-t * 11.0)
    frequency = start_frequency * np.exp(-t * 9.0) + 42.0
    body = np.sin(2.0 * math.pi * np.cumsum(frequency) / SR)
    rng = np.random.default_rng(seed)
    noise = rng.standard_normal(t.size) * np.exp(-t * 38.0) * 0.35
    return (body * 0.9 + noise) * envelope * gain


def tabor(duration: float, gain: float, seed: int) -> np.ndarray:
    t = np.arange(int(duration * SR), dtype=np.float64) / SR
    rng = np.random.default_rng(seed)
    noise = rng.standard_normal(t.size)
    # Cheap high-pass so the tabor has a snare-ish snap.
    high = np.empty_like(noise)
    high[0] = noise[0]
    high[1:] = noise[1:] - 0.72 * noise[:-1]
    return high * np.exp(-t * 32.0) * gain


def horn(note: str, duration: float, seed: int, gain: float = 1.0) -> np.ndarray:
    frequency = hz(note)
    t = np.arange(int(duration * SR), dtype=np.float64) / SR
    phase = 2.0 * math.pi * frequency * t + 0.004 * np.sin(2.0 * math.pi * 4.2 * t + seed)
    out = np.zeros_like(t)
    for harmonic in range(1, 10):
        out += (1.0 / harmonic ** 1.1) * np.sin(phase * harmonic + 0.2 * harmonic)
    attack = np.clip(t / 0.09, 0.0, 1.0)
    release = np.clip((duration - t) / 0.32, 0.0, 1.0)
    return out * attack * release * 0.28 * gain


def reverb(buffer: np.ndarray, mix: float = 0.20) -> np.ndarray:
    """A short, cheap feedback delay for a little stone-room air."""
    out = buffer.copy()
    for delay_s, gain in ((0.13, 0.16), (0.23, 0.10), (0.37, 0.06)):
        delay = int(delay_s * SR)
        if delay < out.size:
            out[delay:] += buffer[:-delay] * gain * mix
    return out


def finish(buffer: np.ndarray, peak: float = 0.86, fade: float = 0.35) -> np.ndarray:
    buffer = buffer.astype(np.float64)
    top = np.max(np.abs(buffer))
    if top > 1e-9:
        buffer *= peak / top
    fade_samples = int(fade * SR)
    if fade_samples > 0:
        ramp = np.linspace(1.0, 0.0, fade_samples, endpoint=False)
        buffer[: min(fade_samples // 4, buffer.size)] *= np.linspace(0.0, 1.0, min(fade_samples // 4, buffer.size), endpoint=False)
        buffer[-fade_samples:] *= ramp
    return buffer


def write_wav(name: str, audio: np.ndarray) -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    samples = np.clip(audio, -1.0, 1.0)
    pcm = (samples * 32767.0).astype(np.int16)
    path = OUT / name
    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(SR)
        wav.writeframes(pcm.tobytes())
    print(f"{path.name}: {audio.size / SR:.1f}s, {path.stat().st_size / 1024:.0f} KB")


CHORDS = {
    "Dm": {"bass": "D2", "notes": ["D3", "F3", "A3", "D4"], "pad": ["D3", "F3", "A3"]},
    "C": {"bass": "C2", "notes": ["C3", "E3", "G3", "C4"], "pad": ["C3", "E3", "G3"]},
    "Bb": {"bass": "Bb1", "notes": ["Bb2", "D3", "F3", "Bb3"], "pad": ["Bb2", "D3", "F3"]},
    "F": {"bass": "F2", "notes": ["F3", "A3", "C4", "F4"], "pad": ["F3", "A3", "C4"]},
    "Gm": {"bass": "G2", "notes": ["G2", "Bb2", "D3", "G3", "Bb3"], "pad": ["G2", "Bb2", "D3"]},
    "A": {"bass": "A2", "notes": ["A2", "C#3", "E3", "A3", "C#4"], "pad": ["A2", "C#3", "E3"]},
}

PROGRESSION = ["Dm", "C", "Bb", "F", "Dm", "Gm", "Bb", "A"]

TITLE_MELODY = [
    [("A4", 1.5), ("F4", 0.5), ("E4", 1.0), ("D4", 1.0)],
    [("G4", 1.5), ("E4", 0.5), ("D4", 1.0), ("C4", 1.0)],
    [("F4", 1.5), ("D4", 0.5), ("C4", 1.0), ("Bb3", 1.0)],
    [("A4", 1.5), ("F4", 0.5), ("E4", 1.0), ("F4", 1.0)],
    [("D5", 1.5), ("A4", 0.5), ("F4", 1.0), ("E4", 1.0)],
    [("G4", 1.5), ("Bb4", 0.5), ("A4", 1.0), ("G4", 1.0)],
    [("F4", 1.5), ("D4", 0.5), ("E4", 1.0), ("F4", 1.0)],
    [("E4", 1.5), ("C#4", 0.5), ("D4", 1.0), ("E4", 1.0)],
]

CAMPAIGN_MELODY = [
    [("D4", 1.0), ("F4", 1.0), ("A4", 2.0)],
    [("G4", 1.0), ("E4", 1.0), ("C4", 2.0)],
    [("Bb3", 1.0), ("D4", 1.0), ("F4", 2.0)],
    [("A4", 1.0), ("C5", 1.0), ("A4", 2.0)],
    [("D5", 2.0), ("A4", 1.0), ("F4", 1.0)],
    [("G4", 1.0), ("Bb4", 1.0), ("D5", 2.0)],
    [("C5", 1.0), ("Bb4", 1.0), ("A4", 2.0)],
    [("A4", 1.0), ("G4", 1.0), ("E4", 1.0), ("C#4", 1.0)],
]

BATTLE_MELODY = [
    [("D4", 2.0), ("A3", 2.0)],
    [("F4", 2.0), ("D4", 2.0)],
    [("Bb3", 2.0), ("F4", 2.0)],
    [("C4", 2.0), ("G4", 2.0)],
    [("A4", 2.0), ("F4", 2.0)],
    [("D4", 2.0), ("A3", 2.0)],
    [("Bb4", 2.0), ("G4", 2.0)],
    [("A4", 2.0), ("E4", 2.0)],
]


def make_lute_track(progression: list[str], bpm: float, bars: int, bright: float, gain: float, seed: int, sixteenths: bool = False) -> np.ndarray:
    beat = 60.0 / bpm
    bar = beat * 4.0
    buffer = np.zeros(int((bars * bar + 2.0) * SR), dtype=np.float64)
    steps = 16 if sixteenths else 8
    for bar_index in range(bars):
        chord = CHORDS[progression[bar_index % len(progression)]]
        notes = chord["notes"]
        pattern_length = len(notes)
        for step in range(steps):
            index = step if steps == 8 else step // 2
            note = notes[(index * 2 + (0 if step % 4 < 2 else 1)) % pattern_length]
            start = bar_index * bar + step * (bar / steps)
            duration = (bar / steps) * (1.55 if not sixteenths else 1.05)
            add(buffer, start, pluck(note, duration, seed + bar_index * 31 + step, bright), gain)
    return buffer


def make_bass_track(progression: list[str], bpm: float, bars: int, gain: float, seed: int, halves: bool = False) -> np.ndarray:
    beat = 60.0 / bpm
    bar = beat * 4.0
    buffer = np.zeros(int((bars * bar + 2.0) * SR), dtype=np.float64)
    for bar_index in range(bars):
        chord = CHORDS[progression[bar_index % len(progression)]]
        add(buffer, bar_index * bar, strings(chord["bass"], bar * (0.96 if not halves else 0.48), seed + bar_index, low=True), gain)
        if halves:
            add(buffer, bar_index * bar + bar * 0.5, strings(chord["bass"], bar * 0.48, seed + bar_index + 500, low=True), gain * 0.7)
    return buffer


def make_melody_track(melody: list[list[tuple[str, float]]], bpm: float, gain: float, instrument: str, repeats: int = 1) -> np.ndarray:
    beat = 60.0 / bpm
    bar = beat * 4.0
    buffer = np.zeros(int((len(melody) * repeats * bar + 2.0) * SR), dtype=np.float64)
    for repeat in range(repeats):
        for bar_index, bar_notes in enumerate(melody):
            cursor = 0.0
            for note, beats in bar_notes:
                start = (repeat * len(melody) + bar_index) * bar + cursor * beat
                duration = beats * beat * 0.97
                if instrument == "flute":
                    add(buffer, start, flute(note, duration, bar_index * 13 + repeat), gain)
                else:
                    add(buffer, start, horn(note, duration, bar_index * 13 + repeat), gain)
                cursor += beats
    return buffer


def make_pad_track(progression: list[str], bpm: float, bars: int, gain: float, seed: int) -> np.ndarray:
    beat = 60.0 / bpm
    bar = beat * 4.0
    buffer = np.zeros(int((bars * bar + 2.0) * SR), dtype=np.float64)
    for bar_index in range(bars):
        chord = CHORDS[progression[bar_index % len(progression)]]
        for index, note in enumerate(chord["pad"]):
            add(buffer, bar_index * bar, strings(note, bar * 1.02, seed + bar_index * 7 + index), gain)
    return buffer


def make_drums(bpm: float, bars: int, style: str, seed: int) -> np.ndarray:
    beat = 60.0 / bpm
    buffer = np.zeros(int((bars * beat * 4.0 + 2.0) * SR), dtype=np.float64)
    for bar_index in range(bars):
        base = bar_index * beat * 4.0
        if style == "title":
            add(buffer, base, low_drum(74.0, 0.5, 0.35, seed + bar_index), 0.45)
            add(buffer, base + beat * 2.0, tabor(0.14, 0.20, seed + bar_index + 20), 0.4)
        elif style == "campaign":
            add(buffer, base, low_drum(82.0, 0.42, 0.42, seed + bar_index), 0.5)
            add(buffer, base + beat * 2.0, low_drum(80.0, 0.38, 0.32, seed + bar_index + 5), 0.4)
            add(buffer, base + beat * 1.0, tabor(0.12, 0.24, seed + bar_index + 10), 0.35)
            add(buffer, base + beat * 3.0, tabor(0.12, 0.20, seed + bar_index + 15), 0.3)
        else:
            add(buffer, base, low_drum(86.0, 0.45, 0.55, seed + bar_index), 0.8)
            add(buffer, base + beat * 2.0, low_drum(84.0, 0.42, 0.48, seed + bar_index + 3), 0.7)
            add(buffer, base + beat * 1.0, tabor(0.13, 0.32, seed + bar_index + 11), 0.5)
            add(buffer, base + beat * 3.0, tabor(0.13, 0.36, seed + bar_index + 17), 0.55)
            for sixteenth in range(16):
                if sixteenth % 4 in (1, 3):
                    add(buffer, base + sixteenth * (beat * 0.25), tabor(0.06, 0.12, seed + bar_index * 50 + sixteenth), 0.32)
    return buffer


def title_theme() -> np.ndarray:
    bpm = 64.0
    bars = 8
    beat = 60.0 / bpm
    total = int((bars * beat * 4.0 + 2.0) * SR)
    mix = np.zeros(total, dtype=np.float64)
    mix += make_lute_track(PROGRESSION, bpm, bars, 0.9, 0.32, 1100)
    mix += make_bass_track(PROGRESSION, bpm, bars, 0.42, 1200)
    mix += make_pad_track(PROGRESSION, bpm, bars, 0.20, 1300)
    mix += make_melody_track(TITLE_MELODY, bpm, 0.75, "flute")
    mix += make_drums(bpm, bars, "title", 1400)
    return finish(reverb(mix, 0.28), 0.84, 0.45)


def campaign_theme() -> np.ndarray:
    bpm = 78.0
    bars = 8
    beat = 60.0 / bpm
    total = int((bars * beat * 4.0 + 2.0) * SR)
    mix = np.zeros(total, dtype=np.float64)
    mix += make_lute_track(PROGRESSION, bpm, bars, 1.0, 0.30, 2100, sixteenths=False)
    mix += make_bass_track(PROGRESSION, bpm, bars, 0.36, 2200, halves=True)
    mix += make_pad_track(PROGRESSION, bpm, bars, 0.16, 2300)
    mix += make_melody_track(CAMPAIGN_MELODY, bpm, 0.64, "flute")
    mix += make_drums(bpm, bars, "campaign", 2400)
    return finish(reverb(mix, 0.24), 0.82, 0.40)


def battle_theme() -> np.ndarray:
    bpm = 112.0
    bars = 16
    beat = 60.0 / bpm
    total = int((bars * beat * 4.0 + 2.0) * SR)
    mix = np.zeros(total, dtype=np.float64)
    mix += make_lute_track(PROGRESSION, bpm, bars, 1.15, 0.24, 3100, sixteenths=False)
    mix += make_bass_track(PROGRESSION, bpm, bars, 0.32, 3200)
    mix += make_pad_track(PROGRESSION, bpm, bars, 0.12, 3300)
    mix += make_melody_track(BATTLE_MELODY, bpm, 0.58, "horn", repeats=2)
    mix += make_drums(bpm, bars, "battle", 3400)
    return finish(reverb(mix, 0.20), 0.84, 0.35)


def make_click() -> np.ndarray:
    duration = 0.10
    t = np.arange(int(duration * SR), dtype=np.float64) / SR
    out = np.sin(2.0 * math.pi * 720.0 * t) * np.exp(-t * 42.0) * 0.7
    out += np.sin(2.0 * math.pi * 1280.0 * t) * np.exp(-t * 60.0) * 0.35
    return finish(out, 0.55, 0.01)


def make_horn() -> np.ndarray:
    duration = 2.4
    buffer = np.zeros(int((duration + 0.2) * SR), dtype=np.float64)
    add(buffer, 0.0, horn("D4", 1.15, 1, 1.3))
    add(buffer, 0.85, horn("A4", 1.35, 2, 1.4))
    return finish(buffer, 0.72, 0.25)


def main() -> None:
    write_wav("title_theme.wav", title_theme())
    write_wav("campaign_theme.wav", campaign_theme())
    write_wav("battle_theme.wav", battle_theme())
    write_wav("ui_click.wav", make_click())
    write_wav("battle_horn.wav", make_horn())


if __name__ == "__main__":
    main()
