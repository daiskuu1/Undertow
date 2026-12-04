"""Prepare UNDERTOW's licensed recordings and original radio cue as 48 kHz WAV."""

import math
import re
import subprocess
from pathlib import Path
from urllib.request import Request, urlopen

import numpy as np
from scipy import signal
from scipy.io import wavfile


ROOT = Path(__file__).resolve().parents[2]
CACHE = ROOT / "Saved" / "AudioSources"
OUTPUT = ROOT / "Audio" / "Raw"
SAMPLE_RATE = 48_000
SOURCE = {
    "rain": ("KaleidacousticsAudio", 630424),
    "horn": ("coalcon", 636075),
    "lift": ("edhutschek", 263829),
    "pipe": ("brittmosel", 530216),
    "door": ("Foxfire-", 702171),
    "steps": ("FOSSarts", 740419),
    "heart": ("FenrirFangs", 213181),
    "breath": ("Unstoppable0", 361869),
    "tape": ("Robo9418", 871027),
}


def frame(seconds):
    return round(seconds * SAMPLE_RATE)


def fetch_preview(name):
    author, sound_id = SOURCE[name]
    cached = CACHE / f"{name}_{sound_id}.mp3"
    if cached.is_file() and cached.stat().st_size:
        return cached
    page_url = f"https://freesound.org/people/{author}/sounds/{sound_id}/"
    with urlopen(Request(page_url, headers={"User-Agent": "UNDERTOW asset preparation"}), timeout=30) as reply:
        html = reply.read().decode("utf-8")
    if "creativecommons.org/publicdomain/zero/1.0" not in html:
        raise ValueError(f"CC0 license link missing in {page_url}")
    pattern = rf'https://cdn\.freesound\.org/previews/\d+/{sound_id}_\d+-hq\.mp3'
    preview = re.search(pattern, html)
    if not preview:
        raise ValueError(f"Public audio preview missing in {page_url}")
    with urlopen(preview[0], timeout=30) as reply:
        data = reply.read()
    cached.write_bytes(data)
    return cached


def decode(name, channels=1):
    path = fetch_preview(name)
    samples = subprocess.check_output(
        [
            "ffmpeg", "-nostdin", "-v", "error", "-i", str(path),
            "-ar", str(SAMPLE_RATE), "-ac", str(channels), "-f", "f32le", "-",
        ]
    )
    return np.frombuffer(samples, dtype="<f4").reshape(-1, channels).copy()


def filter_band(samples, low, high):
    sos = signal.butter(2, (low, high), btype="bandpass", fs=SAMPLE_RATE, output="sos")
    return signal.sosfiltfilt(sos, samples, axis=0)


def crossfade_loop(samples, overlap):
    count = frame(overlap)
    blend = np.linspace(0.0, math.pi / 2, count)[:, None]
    seam = samples[-count:] * np.cos(blend) + samples[:count] * np.sin(blend)
    return np.concatenate((samples[count:-count], seam), axis=0)


def save(name, samples, peak_db=-6, fade=0.02):
    samples = samples.copy()
    length = min(frame(fade), len(samples) // 2)
    if length:
        gain = np.linspace(0, 1, length)[:, None]
        samples[:length] *= gain
        samples[-length:] *= gain[::-1]
    peak = np.max(np.abs(samples))
    if not np.isfinite(peak) or peak <= 1e-5:
        raise ValueError(f"Silence or invalid values in {name}")
    samples *= 10 ** (peak_db / 20) / peak
    wavfile.write(OUTPUT / (name + ".wav"), SAMPLE_RATE, np.round(samples * 32767).astype("<i2"))
    print(f"{name}: {len(samples) / SAMPLE_RATE:.2f} s, {samples.shape[1]} channel(s)")


def select_transients(samples, count, separation, pre_roll, tail):
    bins = max(1, len(samples) // frame(0.01))
    block_size = frame(0.01)
    energy = np.max(np.abs(samples[:bins * block_size]).reshape(bins, block_size), axis=1)
    peaks, _ = signal.find_peaks(energy, distance=round(separation / 0.01))
    peaks = sorted(peaks, key=lambda item: energy[item], reverse=True)
    selected = sorted(peaks[:count])
    if len(selected) != count:
        raise ValueError("Too few distinct transients in the recording")
    for index in selected:
        start = max(0, index * block_size - frame(pre_roll))
        end = min(len(samples), index * block_size + frame(tail))
        yield samples[start:end]


def radio_song(tape):
    """Original slow melody voiced as a small, worn electromechanical piano."""
    notes = [
        (0.25, 50, 0.70), (0.25, 57, 0.36), (0.65, 65, 0.71), (1.42, 64, 0.58),
        (2.12, 57, 0.64), (2.86, 62, 0.57), (3.72, 53, 0.47), (3.72, 60, 0.33),
        (4.38, 65, 0.62), (5.16, 69, 0.53), (6.02, 67, 0.52), (6.83, 64, 0.44),
        (7.85, 55, 0.52), (7.85, 62, 0.40), (8.35, 67, 0.59), (9.17, 65, 0.55),
        (9.98, 60, 0.52), (10.73, 62, 0.50), (11.52, 50, 0.66), (11.52, 57, 0.32),
        (12.01, 65, 0.50), (12.78, 64, 0.44), (13.58, 62, 0.49), (14.33, 57, 0.33),
    ]
    song = np.zeros(frame(17.6))
    for start, note, velocity in notes:
        position = frame(start)
        t = np.arange(min(frame(3.2), len(song) - position)) / SAMPLE_RATE
        fundamental = 440 * 2 ** ((note - 69) / 12)
        phase = 2 * math.pi * fundamental * (t + 0.00055 * np.sin(2 * math.pi * (1.7 * t + start)))
        envelope = (1 - np.exp(-t * 150)) * np.exp(-t / 0.72)
        tone = np.sin(phase) + 0.23 * np.sin(2.005 * phase) + 0.095 * np.sin(3.02 * phase)
        song[position:position + len(t)] += tone * envelope * velocity
    rumble = tape[:len(song), 0]
    rumble = rumble / max(np.std(rumble), 1e-5)
    song = filter_band(song[:, None], 160, 2800)
    return np.tanh(song * 0.78 + rumble[:, None] * 0.028)


def main():
    CACHE.mkdir(parents=True, exist_ok=True)
    OUTPUT.mkdir(parents=True, exist_ok=True)
    rain = filter_band(decode("rain", 2)[frame(5):frame(38)], 80, 8500)
    save("S_Rain_Interior_Loop", crossfade_loop(rain, 2.2), peak_db=-9, fade=0)
    save("S_Foghorn", filter_band(decode("horn"), 45, 4900))
    save("S_Lift_Travel", filter_band(decode("lift"), 55, 6900), fade=0.12)
    save("S_Wardrobe_Creak", filter_band(decode("door"), 95, 6900))
    save("S_Breath", filter_band(decode("breath"), 95, 4300), fade=0.14)
    pulse = filter_band(decode("heart"), 28, 230)
    save("S_Heartbeat", pulse, peak_db=-4, fade=0.08)
    tape = filter_band(decode("tape"), 125, 6600)
    save("S_Radio_Static", tape[frame(1):frame(5)], peak_db=-10, fade=0.16)
    save("S_Radio_Melody", radio_song(tape), peak_db=-6, fade=0.32)
    steps = filter_band(decode("steps"), 52, 6500)
    for index, footstep in enumerate(select_transients(steps, 3, 0.38, 0.045, 0.28), start=1):
        save(f"S_Step_Concrete_{index:02}", footstep, fade=0.009)
    pipe = filter_band(decode("pipe"), 130, 4100)
    knock = next(select_transients(pipe, 1, 0.6, 0.045, 0.9))
    save("S_Pipe_Knock", knock, fade=0.04)


if __name__ == "__main__":
    main()
