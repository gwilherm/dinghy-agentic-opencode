#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Host checks for EduFM-1 v2: engine/data checks, host scripts, audio, blips and persistence (stdlib only)."""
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
SETTINGS_AT = 0xFC000  # FM-1 (default board) settings sector

LOAD_DEFAULT = "EDU load best 0 0 0 0 0 0 0 0 0 0 done 00 00 oct 0"


class CheckFail(Exception):
    pass


def need(cond, msg):
    if not cond:
        raise CheckFail(msg)


def clean_shots():
    HOST.mkdir(parents=True, exist_ok=True)
    for p in (list(HOST.glob("edufm1-*.ppm")) + list(HOST.glob("edufm1-*.png")) +
              list(HOST.glob("edufm1-*-log.txt"))):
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


def check_shots(names):
    for name in names:
        shot_exists(name)


def read_wav_left():
    wav = PREFIX.with_suffix(".wav")
    need(wav.is_file(), f"missing WAV {wav}")
    with wave.open(str(wav), "rb") as w:
        need(w.getnchannels() == 2, "audio: expected stereo")
        need(w.getsampwidth() == 2, "audio: expected 16-bit samples")
        need(w.getframerate() == 44100, "audio: expected 44100 Hz")
        n = w.getnframes()
        raw = w.readframes(n)
    vals = struct.unpack("<%dh" % (len(raw) // 2), raw)
    return vals[0::2], vals[1::2]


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
    need(LOAD_DEFAULT in lines, "smoke: initial load log missing")
    shot_exists("boot")


def check_audio():
    out = run_host("audio.txt")
    need(LOAD_DEFAULT in lines_of(out), "audio: initial load log missing")
    left, right = read_wav_left()
    n = len(left)
    need(len(right) == n, "audio: channel length mismatch")
    need(n > 44100 * 2400 // 1000, f"audio: WAV too short ({n} frames)")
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


def check_menu():
    out = run_host("menu.txt")
    need(LOAD_DEFAULT in lines_of(out), "menu: initial load log missing")
    names = ("menu-l1", "menu-l2", "menu-l3", "menu-l2-back", "menu-l1-back")
    check_shots(names)
    seen = {(HOST / f"edufm1-{n}.png").read_bytes() for n in ("menu-l1", "menu-l2", "menu-l3")}
    need(len(seen) == 3, "menu: the three level pages look identical")


def expected_wrong_lines(lines):
    return [ln for ln in lines if re.match(r"^EDU lesson \d+ q \d+ wrong$", ln)]


def check_lessons1():
    out = run_host("lessons1.txt")
    lines = lines_of(out)
    need(LOAD_DEFAULT in lines, "lessons1: initial load log missing")
    for i, score in ((0, 5), (1, 5), (2, 5), (3, 5), (4, 2)):
        need(f"EDU lesson {i} done score {score} pass 1" in lines,
             f"lessons1: lesson {i} done line missing")
    need(expected_wrong_lines(lines) == [
        "EDU lesson 0 q 0 wrong",
        "EDU lesson 1 q 0 wrong",
        "EDU lesson 3 q 3 wrong",
    ], f"lessons1: unexpected wrong lines: {expected_wrong_lines(lines)}")
    events = [ln for ln in lines if ln.startswith("EDU lesson ")]
    need(events[:3] == [
        "EDU lesson 0 q 0 started",
        "EDU lesson 0 q 0 wrong",
        "EDU lesson 0 q 0 started",
    ], f"lessons1: MIDI note answered q0 unexpectedly: {events[:4]}")
    prog_starts = [ln for ln in lines if ln.startswith("EDU lesson 4 q ") and ln.endswith(" started")]
    need(prog_starts == [
        "EDU lesson 4 q 0 started",
        "EDU lesson 4 q 1 started",
    ], f"lessons1: progressions question count wrong: {prog_starts}")
    check_shots((
        "l1-menu", "l0-try", "l0-ok", "l0-result",
        "scales-q-wrong", "scales-q-selected", "scales-ok", "scales-result",
        "int1-q", "int1-result",
        "triads-build-wrong", "triads-build-ok", "triads-result",
        "prog-card", "prog-q", "prog-feedback", "prog-q1", "prog-feedback2", "prog-result",
    ))


def check_lessons2():
    out = run_host("lessons2.txt")
    lines = lines_of(out)
    need(LOAD_DEFAULT in lines, "lessons2: initial load log missing")
    for i in (5, 6, 7):
        need(f"EDU lesson {i} done score 5 pass 1" in lines,
             f"lessons2: lesson {i} done line missing")
    need(expected_wrong_lines(lines) == [
        "EDU lesson 5 q 0 wrong",
        "EDU lesson 7 q 0 wrong",
    ], f"lessons2: unexpected wrong lines: {expected_wrong_lines(lines)}")
    check_shots(("ear-q", "ear-try", "ear-result", "minor-q", "minor-result",
                 "int2-try", "int2-q", "int2-result"))


def check_lessons3():
    out = run_host("lessons3.txt")
    lines = lines_of(out)
    need(LOAD_DEFAULT in lines, "lessons3: initial load log missing")
    for i in (8, 9):
        need(f"EDU lesson {i} done score 5 pass 1" in lines,
             f"lessons3: lesson {i} done line missing")
    need(expected_wrong_lines(lines) == ["EDU lesson 9 q 0 wrong"],
         f"lessons3: unexpected wrong lines: {expected_wrong_lines(lines)}")
    check_shots(("l3-menu", "modes-card0", "modes-card1", "modes-card2", "modes-q",
                 "modes-fb", "modes-result", "int3-card", "int3-try", "int3-result"))


def check_free():
    out = run_host("free.txt")
    lines = lines_of(out)
    need(LOAD_DEFAULT in lines, "free: initial load log missing")
    expected = [
        "EDU free notes C  E  G chord C MAJOR",
        "EDU free notes A  C  E chord A MINOR",
        "EDU free notes E  G  C chord C MAJOR",
        "EDU free notes C  E  A chord A MINOR",
        "EDU free notes C chord ---",
        "EDU free notes C  C#  D chord ---",
        "EDU free notes E  G chord ---",
        "EDU save best 0 0 0 0 0 0 0 0 0 0 done 00 00 oct 1 rc 0",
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
    check_shots(("empty", "c-major", "a-minor", "c-major-inv", "a-minor-inv",
                 "single", "no-chord", "midi-c-major", "oct-down-shift", "oct-up", "home"))


def check_blips():
    out = run_host("blips.txt")
    lines = lines_of(out)
    need(LOAD_DEFAULT in lines, "blips: initial load log missing")
    need("EDU lesson 1 q 0 started" in lines, "blips: SCALES question did not start")
    left, _ = read_wav_left()
    fs = 44100

    def seg_peak(t0_ms, t1_ms):
        a = max(0, int(fs * t0_ms / 1000))
        b = min(len(left), int(fs * t1_ms / 1000))
        need(b > a, f"blips: empty segment {t0_ms}-{t1_ms} ms")
        s = left[a:b]
        return max(max(s), -min(s))

    need(seg_peak(2900, 3150) > 1000, "blips: no signal at toggle-on")
    need(seg_peak(3500, 3900) <= 100, "blips: key held sustained past the 200 ms blip")
    need(seg_peak(4000, 4200) <= 100, "blips: not silent after the blip")


def check_demo_off():
    out = run_host("demo_off.txt")
    lines = lines_of(out)
    need(LOAD_DEFAULT in lines, "demo_off: initial load log missing")
    need("EDU lesson 1 q 0 started" in lines, "demo_off: toggle question did not start")
    log = HOST / "edufm1-log.txt"
    env = os.environ.copy()
    env["APP"] = "edufm1"
    r = subprocess.run(
        [str(PREFIX), str(PREFIX), str(ROOT / "apps" / "edufm1" / "tests" / "demo_off.txt"), "20"],
        cwd=ROOT, env=env, text=True, capture_output=True,
    )
    need(r.returncode == 0, f"demo_off: film run failed: {r.stderr[-1000:]}")
    need(log.is_file(), "demo_off: film log missing")
    rows = []
    for line in log.read_text().splitlines():
        p = line.split()
        if len(p) >= 4:
            rows.append((int(p[0]), int(p[2]), int(p[3])))  # ms, key LEDs, button LEDs
    need(any(180 <= ms <= 260 and keys != 0 for ms, keys, _ in rows),
         "demo_off: card demo did not light key LEDs before the question")
    after = [(ms, keys, btns) for ms, keys, btns in rows if 300 <= ms <= 700]
    need(after, "demo_off: no film rows after the question started")
    need(all(keys == 0 and (btns & (1 << 12)) == 0 for _, keys, btns in after),
         f"demo_off: stale demo LEDs after question start: {after}")


def check_help():
    out = run_host("help.txt")
    need(LOAD_DEFAULT in lines_of(out), "help: initial load log missing")
    check_shots(("menu", "help-global", "help-lesson", "back-lesson", "menu-after",
                 "help-free-global", "help-free", "back-free", "menu-end"))


def check_splash():
    out = run_host("splash.txt", {"DINGHY_SPLASH": "1"})
    lines = lines_of(out)
    need(LOAD_DEFAULT in lines, "splash: initial load log missing")
    check_shots(("splash", "after-splash"))


def write_v1_flash(path):
    img = bytearray(b"\xff" * (1 << 20))
    # host store header at SETTINGS_AT: used=1, length=9; v1 payload ver=1, best[5], done, oct, pad
    img[SETTINGS_AT:SETTINGS_AT + 4] = bytes([1, 9, 0, 0])
    payload = bytes([1, 5, 5, 5, 5, 5, 0x1F, 2, 0])
    img[SETTINGS_AT + 4:SETTINGS_AT + 4 + len(payload)] = payload
    path.write_bytes(img)


def check_persist():
    if FLASH.exists():
        FLASH.unlink()
    env = {"DINGHY_FLASH": "build/host/edufm1.flash"}
    out1 = run_host("persist1.txt", env)
    lines1 = lines_of(out1)
    need(LOAD_DEFAULT in lines1, "persist1: initial load log missing")
    for i in (0, 6, 8):
        need(f"EDU lesson {i} done score 5 pass 1" in lines1,
             f"persist1: lesson {i} done line missing")
    final_save = "EDU save best 5 0 0 0 0 0 5 0 5 0 done 41 01 oct 1 rc 0"
    need(final_save in lines1, "persist1: final progress save line missing")
    need(FLASH.is_file() and FLASH.stat().st_size > 0, "persist1: flash image not written")
    raw = FLASH.read_bytes()
    need(len(raw) == (1 << 20), "persist1: flash image is not 1 MiB")
    need(raw[SETTINGS_AT] == 1, "persist1: settings record not marked used")
    rec_len = raw[SETTINGS_AT + 1] | (raw[SETTINGS_AT + 2] << 8) | (raw[SETTINGS_AT + 3] << 16)
    need(rec_len == 15, f"persist1: saved record length is {rec_len}, expected 15")
    need(raw[SETTINGS_AT + 4] == 2, "persist1: saved record version is not 2")
    check_shots(("menu", "result-l1", "result-l2", "result-l3"))

    out2 = run_host("persist2.txt", env)
    lines2 = lines_of(out2)
    loaded = "EDU load best 5 0 0 0 0 0 5 0 5 0 done 41 01 oct 1"
    need(loaded in lines2, "persist2: saved settings were not loaded after power cycle")
    check_shots(("menu-loaded", "menu-l2-loaded", "menu-l3-loaded", "free-loaded"))

    v1 = PREFIX.with_suffix(".v1flash")
    write_v1_flash(v1)
    out3 = run_host("smoke.txt", {"DINGHY_FLASH": "build/host/edufm1.v1flash"})
    need(LOAD_DEFAULT in lines_of(out3), "persist: v1 settings record was not ignored")


CHECKS = [
    ("engine_check", check_engine),
    ("engine_data_check", check_engine_data),
    ("smoke", check_smoke),
    ("audio", check_audio),
    ("menu", check_menu),
    ("lessons1", check_lessons1),
    ("lessons2", check_lessons2),
    ("lessons3", check_lessons3),
    ("free", check_free),
    ("blips", check_blips),
    ("demo_off", check_demo_off),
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
