# Audio

All music and sound effects in The Italian Wars are **original work**, synthesized from scratch by [`tools/build_audio.py`](../tools/build_audio.py). No samples, recordings, stock music, soundfonts or third-party audio are used. The audio is part of the project and follows the same CC BY-NC-SA 4.0 + source-availability terms as the rest of the original assets; there is no extra restriction.

## Files

| File | Length (approx.) | Use |
|---|---|---|
| `assets/audio/title_theme.wav` | 32 s | Power-selection screen (loops) |
| `assets/audio/campaign_theme.wav` | 27 s | Campaign map (loops) |
| `assets/audio/battle_theme.wav` | 36 s | 3D battle screen (loops) |
| `assets/audio/battle_horn.wav` | 2.6 s | Battle opening horn |
| `assets/audio/ui_click.wav` | 0.1 s | Start-screen and campaign buttons; pre-battle choices |

The tracks are 22.05 kHz, 16-bit mono WAVs (4.2 MB total). Raylib 5.5 loads them as music streams/sounds.

## Music

- **Title:** D minor / D Dorian style, 64 BPM, eight bars: lute arpeggios, a recorder melody, a soft bowed-string pad and sparse drum/tabor. A small synthetic delay adds room air.
- **Campaign:** 78 BPM, the same modal chord world with a different recorder melody, walking bass notes, sixteenth-note lute movement and a light campaign drum pattern.
- **Battle:** 112 BPM, sixteen bars: war drums and tabor, horn calls, low pad, and fast lute figures. It is deliberately more driving than the campaign music.
- **Effects:** a tiny wooden click and a two-note horn. The horn is played when a 3D battle opens; the click is played for menu/choice buttons.

The composition is algorithmic, deterministic and fully described in the generator: chord tables, melodies, instruments, note durations and mix levels are plain Python. The generator uses only NumPy for waveform synthesis; there are no external libraries or samples.

## Playback

- Audio is initialized at startup when a device is available.
- `M` toggles mute. In the campaign a short toast reports "Sound on/off"; if no audio device is available it reports "No audio device" and the game continues silently.
- The title, campaign and battle screens switch loops. The title theme plays while choosing a power, the campaign theme while on the map, and the battle theme plus a horn when a 3D battle opens.
- `--no-audio` disables audio initialization (useful for headless/Xvfb tests and for anyone who wants silence).
- Screenshot mode never initializes audio.
- There are no external audio files or third-party music assets.

## Regenerating

```sh
python3 tools/build_audio.py
```

Requires Python 3.10+ and NumPy (development-only). The generated `.wav` files are committed so the game builds and runs without Python. Determinism: fixed note lists and fixed RNG seeds for noise, so regeneration reproduces the same material.

## Licence note

Original audio is licensed under CC BY-NC-SA 4.0 plus the source-availability requirement, like the rest of the game's original assets. The generator is included so the audio remains reproducible and modifiable. See [LICENSE](../LICENSE) and [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).
