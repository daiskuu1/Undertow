"""Render the original Polish dialogue with the project’s local Piper voice."""

import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile

from prepare_ambience import OUTPUT, SAMPLE_RATE, filter_band, frame, save


VOICEMAIL = (
    "To ja. Nastawiłam wodę na herbatę. Jak jeszcze wpadniesz, masz klucz. "
    "Znowu zgasło światło nad twoimi drzwiami. U mnie będzie się paliło."
)
DEATH = "Już za późno."
TV_FORECAST = "Nad ranem wiatr od morza. Przy brzegu około ośmiu stopni. Po szóstej niskie chmury i przelotne opady."
MORNING = {
    "S_CareHome_NurseGoodMorning": "Dzień dobry. Odsłonię panu okno.",
    "S_CareHome_NurseCheck": "Proszę pana?",
}
BROADCAST = (
    "Jeśli ktoś tego słucha, o dwudziestej trzeciej siedemnaście na dole wciąż byli ludzie. "
    "Ich nazwiska są w raporcie. Nie pozwólcie wyrwać tej kartki."
)


def voice(model, text, speed):
    with tempfile.TemporaryDirectory() as temporary:
        wav = Path(temporary) / "piper_line.wav"
        subprocess.run(
            [
                sys.executable, "-m", "piper_tts", "-m", str(model), "-f", str(wav),
                "--length-scale", str(speed), "--sentence-silence", "0.19",
                "--noise-scale", "0.48", "--", text,
            ],
            check=True,
        )
        rate, samples = wavfile.read(wav)
    samples = signal.resample_poly(samples.astype(np.float32), SAMPLE_RATE, rate)
    room = np.max(np.abs(samples))
    if not np.isfinite(room) or room < 1:
        raise ValueError(f"No speech generated for {text}")
    return (samples / room)[:, None]


def voicemail(raw):
    _, noise = wavfile.read(OUTPUT / "S_Radio_Static.wav")
    noise = noise.astype(np.float32).reshape(-1, 1)
    noise /= max(noise.std(), 1)
    opening = frame(0.44)
    tail = frame(0.52)
    output = np.tile(noise, (2 + (len(raw) + opening + tail) // len(noise), 1))[:len(raw) + opening + tail]
    output *= 0.016
    beep = np.arange(frame(0.11)) / SAMPLE_RATE
    output[frame(0.15):frame(0.15) + len(beep), 0] += 0.13 * np.sin(2 * np.pi * 843 * beep) * np.sin(np.pi * beep / 0.11) ** 2
    telephone = filter_band(raw, 260, 3040)
    output[opening:opening + len(telephone)] += np.tanh(telephone * 1.48) * 0.73
    return output


def close_voice(raw):
    close = filter_band(raw, 120, 4500)
    delay_1 = frame(0.055)
    delay_2 = frame(0.143)
    output = np.zeros((len(close) + frame(0.41), 1), dtype=np.float32)
    output[:len(close)] = close
    output[delay_1:delay_1 + len(close)] += close * 0.09
    output[delay_2:delay_2 + len(close)] += close * 0.046
    return output


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("model", type=Path, help="Local pl_PL-gosia-medium ONNX file")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--broadcast-only", action="store_true")
    mode.add_argument("--care-home-only", action="store_true")
    arguments = parser.parse_args()
    model = arguments.model.resolve(strict=True)
    if arguments.care_home_only:
        for name, line in MORNING.items():
            save(name, close_voice(voice(model, line, 1.06)), -10, 0.045)
        bulletin = filter_band(voice(model, TV_FORECAST, 0.99), 265, 2900)
        save("S_CareHome_TVBulletin", np.tanh(bulletin * 1.18), -14, 0.19)
        return
    if not arguments.broadcast_only:
        save("S_Grandmother_Voicemail", voicemail(voice(model, VOICEMAIL, 1.16)), -7, 0.055)
        save("S_Grandmother_TooLate", close_voice(voice(model, DEATH, 1.28)), -11, 0.07)
    save("S_Grandmother_Broadcast", voicemail(voice(model, BROADCAST, 1.16)), -7, 0.06)


if __name__ == "__main__":
    main()
