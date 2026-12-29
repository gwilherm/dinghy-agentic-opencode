#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Host checks for EduFM-1: engine/data checks, host scripts, audio and persistence (stdlib only)."""
import os
import re
import struct
import subprocess
import sys
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
HOST = ROOT / "build" / "host"
PREFIX = HOST / "edufm1"
FLASH = PREFIX.with_suffix(".flash")


class CheckFail(Exception):
    pass


def need(cond, msg):
    if not cond:
        raise CheckFail(msg)


def clean_shots():
    HOST.mkdir(parents=True, exist_ok=True)
    for p in list(HOST.glob("edufm1-*.ppm")) + list(HOST.glob("edufm1-*.png")):
        p.unlink()


def run_host(script, extra_env=None):
    env = os.environ.copy()
    env["APP"] = "edufm1"
    if extra_env:
        env.update(extra_env)
    clean_shots()
    cmd = ["sh", "tests/run_host.sh", f"apps/edufm1/tests/{script}"]
    r = subprocess.run(cmd, cwd=ROOT, env=env, text=True, capture_output=True)
    if r.returncode != 0:
        raise CheckFail(
            f"{script}: host run failed rc={r.returncode}\n"
            f"STDOUT:\n{r.stdout[-3000:]}\nSTDERR:\n{r.stderr[-2000:]}"
        )
    return r.stdout


def lines_of(out):
    return [ln.strip() for ln in out.splitlines()]


def shot_exists(name):
    p = HOST / f"edufm1-{name}.png"
    need(p.is_file() and p.stat().st_size > 100, f"missing screenshot {p}")
    with p.open("rb") as f:
        need(f.read(8) == b"\x89PNG\r\n\x1a\n", f"{p} is not a PNG")


def check_engine():
    out_bin = HOST / "edufm1-engine-check"
    HOST.mkdir(parents=True, exist_ok=True)
    r = subprocess.run(
        ["cc", "-O1", "-Wall", "-Wextra", "-Wno-unused-function", "-Iapps/edufm1",
         "-o", str(out_bin), "apps/edufm1/tests/engine_check.c"],
        cwd=ROOT, text=True, capture_output=True,
    )
    need(r.returncode == 0, f"engine_check compile failed:\n{r.stderr[-2000:]}")
    r = subprocess.run([str(out_bin)], cwd=ROOT, text=True, capture_output=True)
    need(r.returncode == 0 and "all edufm1 engine checks passed" in r.stdout,
         f"engine_check failed rc={r.returncode}:\n{r.stdout[-2000:]}\n{r.stderr[-2000:]}")


def check_engine_data():
    out_bin = HOST / "edufm1-engine-data-check"
    HOST.mkdir(parents=True, exist_ok=True)
    r = subprocess.run(
        ["cc", "-O1", "-Wall", "-Wextra", "-Wno-unused-function", "-Iapps/edufm1",
         "-o", str(out_bin), "apps/edufm1/tests/engine_data_check.c"],
        cwd=ROOT, text=True, capture_output=True,
    )
    need(r.returncode == 0, f"engine_data_check compile failed:\n{r.stderr[-2000:]}")
    r = subprocess.run([str(out_bin)], cwd=ROOT, text=True, capture_output=True)
    need(r.returncode == 0 and "all edufm1 data checks passed" in r.stdout,
         f"engine_data_check failed rc={r.returncode}:\n{r.stdout[-2000:]}\n{r.stderr[-2000:]}")


def check_smoke():
    out = run_host("smoke.txt")
    lines = lines_of(out)
    need("EDU load best 0 0 0 0 0 done 00 oct 0" in lines, "smoke: initial load log missing")
    shot_exists("boot")


def check_audio():
    run_host("audio.txt")
    wav = PREFIX.with_suffix(".wav")
    need(wav.is_file(), f"missing WAV {wav}")
    with wave.open(str(wav), "rb") as w:
        need(w.getnchannels() == 2, "audio: expected stereo")
        need(w.getsampwidth() == 2, "audio: expected 16-bit samples")
        need(w.getframerate() == 44100, "audio: expected 44100 Hz")
        n = w.getnframes()
        raw = w.readframes(n)
    need(n > 44100 * 2400 // 1000, f"audio: WAV too short ({n} frames)")
    vals = struct.unpack("<%dh" % (len(raw) // 2), raw)
    left = vals[0::2]
    right = vals[1::2]
    need(len(left) == n and len(right) == n, "audio: channel length mismatch")
    peak = max(max(left), -min(left), max(right), -min(right))
    need(peak > 1000, f"audio: too quiet (peak {peak})")
    need(peak < 32000, f"audio: clips (peak {peak})")

    fs = 44100

    def seg_peak(t0_ms, t1_ms):
        a = max(0, int(fs * t0_ms / 1000))
        b = min(len(left), int(fs * t1_ms / 1000))
        need(b > a, f"audio: empty segment {t0_ms}-{t1_ms} ms")
        s = left[a:b]
        return max(max(s), -min(s))

    # Single A4: measure pitch in the held part.
    seg = left[int(fs * 200 / 1000):int(fs * 650 / 1000)]
    zc = sum(1 for i in range(1, len(seg)) if (seg[i - 1] < 0) != (seg[i] < 0))
    freq = zc * fs / (2.0 * len(seg))
    need(abs(freq - 440.0) <= 5.0, f"audio: A4 pitch is {freq:.1f} Hz, expected 440 Hz")
    # Full chord: audible but below clipping.
    chord_peak = seg_peak(1200, 1700)
    need(5000 < chord_peak < 32000, f"audio: chord peak {chord_peak} out of range")
    # Silence before the first note, after the single note, and after the final release.
    need(seg_peak(0, 80) <= 10, "audio: not silent at start")
    need(seg_peak(900, 1050) <= 100, "audio: single note did not stop")
    need(seg_peak(2200, 2490) <= 20, "audio: not silent after final release")


def check_lessons():
    script = (ROOT / "apps/edufm1/tests/lessons.txt").read_text()
    need(re.search(r"(?m)^\d+\s+btn\s+12\s*$", script), "lessons.txt: no PLAY replay (btn 12)")
    need(re.search(r"(?m)^\d+\s+midi\s+", script), "lessons.txt: no MIDI ignored-in-lesson event")
    out = run_host("lessons.txt")
    lines = lines_of(out)
    need("EDU load best 0 0 0 0 0 done 00 oct 0" in lines, "lessons: initial load log missing")
    for i in range(5):
        need(f"EDU lesson {i} done score 5 pass 1" in lines,
             f"lessons: lesson {i} pass line missing")
    need("EDU lesson 0 q 0 wrong" in lines, "lessons: wrong key line missing")
    need("EDU lesson 2 q 0 wrong" in lines, "lessons: wrong choice line missing")
    wrongs = [ln for ln in lines if ln.startswith("EDU lesson ") and ln.endswith(" wrong")]
    need(len(wrongs) == 2, f"lessons: expected 2 wrong lines, got {wrongs}")
    # MIDI note C4 (the right answer) arrived before the wrong panel key: it must not answer q0.
    events = [ln for ln in lines if ln.startswith("EDU lesson ")]
    need(events[:3] == [
        "EDU lesson 0 q 0 started",
        "EDU lesson 0 q 0 wrong",
        "EDU lesson 0 q 0 started",
    ], f"lessons: MIDI note answered q0 unexpectedly: {events[:4]}")
    for name in ("menu", "l1-try", "l1-card", "l1-q", "l1-ok", "l1-done",
                 "l3-wrong", "l3-q", "l4-build", "l4-partial", "l4-ok",
                 "l5-q", "l5-done", "menu-done"):
        shot_exists(name)


def check_free():
    out = run_host("free.txt")
    lines = lines_of(out)
    expected = [
        "EDU free notes C  E  G chord C MAJOR",
        "EDU free notes A  C  E chord A MINOR",
        "EDU free notes E  G  C chord C MAJOR",
        "EDU free notes C  E  A chord A MINOR",
        "EDU free notes C chord ---",
        "EDU free notes C  C#  D chord ---",
        "EDU free notes E  G chord ---",
        "EDU save best 0 0 0 0 0 done 00 oct 1 rc 0",
    ]
    for line in expected:
        need(line in lines, f"free: missing log line {line!r}")
    need(lines.count("EDU free notes C  E  G chord C MAJOR") == 4,
         "free: expected panel, MIDI, pre-shift and shifted-octave C major log lines")
    need(lines.count("EDU free notes C  E  A chord A MINOR") == 1,
         "free: minor inversion log line count wrong")
    need(lines.count("EDU free notes E  G chord ---") == 2,
         "free: MIDI note-off/held-keys log lines missing")
    need(lines.count("EDU free notes --- chord ---") >= 5,
         "free: expected held-note release lines around octave shifts")
    for name in ("empty", "c-major", "a-minor", "c-major-inv", "a-minor-inv",
                 "single", "no-chord", "midi-c-major", "oct-down-shift", "oct-up", "home"):
        shot_exists(name)


def check_persist():
    if FLASH.exists():
        FLASH.unlink()
    env = {"DINGHY_FLASH": "build/host/edufm1.flash"}
    out1 = run_host("persist1.txt", env)
    lines1 = lines_of(out1)
    need("EDU save best 5 0 0 0 0 done 01 oct 0 rc 0" in lines1,
         "persist1: lesson progress save line missing")
    need("EDU save best 5 0 0 0 0 done 01 oct 1 rc 0" in lines1,
         "persist1: octave save line missing")
    need(FLASH.is_file() and FLASH.stat().st_size > 0, "persist1: flash image not written")
    shot_exists("result")
    out2 = run_host("persist2.txt", env)
    lines2 = lines_of(out2)
    need("EDU load best 5 0 0 0 0 done 01 oct 1" in lines2,
         "persist2: saved settings were not loaded after power cycle")
    shot_exists("menu-loaded")
    shot_exists("free-loaded")


def check_help():
    run_host("help.txt")
    for name in ("menu", "help-global", "help-lesson", "back-lesson", "menu-after",
                 "help-free-global", "help-free", "back-free", "menu-end"):
        shot_exists(name)


def check_splash():
    out = run_host("splash.txt", {"DINGHY_SPLASH": "1"})
    lines = lines_of(out)
    need("EDU load best 0 0 0 0 0 done 00 oct 0" in lines, "splash: initial load log missing")
    for name in ("splash", "after-splash"):
        shot_exists(name)


CHECKS = [
    ("engine_check", check_engine),
    ("engine_data_check", check_engine_data),
    ("smoke", check_smoke),
    ("audio", check_audio),
    ("lessons", check_lessons),
    ("free", check_free),
    ("help", check_help),
    ("splash", check_splash),
    ("persist", check_persist),
]


def main():
    failed = 0
    for name, fn in CHECKS:
        try:
            fn()
            print(f"PASS {name}")
        except CheckFail as e:
            failed += 1
            print(f"FAIL {name}: {e}", file=sys.stderr)
        except Exception as e:
            failed += 1
            print(f"FAIL {name}: unexpected {type(e).__name__}: {e}", file=sys.stderr)
    if failed:
        print(f"{failed} check(s) failed", file=sys.stderr)
        return 1
    print("all EduFM-1 host checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
