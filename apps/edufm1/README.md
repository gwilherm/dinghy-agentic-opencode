# EduFM-1

EduFM-1 is an interactive music-theory and ear-training firmware for the M-VAVE FM-1: five guided lessons (notes and
octaves, major scale, intervals, major/minor triads, progressions) and a free-play keyboard with note names and
major/minor triad detection. It uses one fixed voice with no sound-design controls, effects, patches or MIDI out in v1.

- Spec: `specs/edufm1.md`
- Plan: `plans/edufm1.md`
- Device test plan: `apps/edufm1/DEVICE-TEST-PLAN.md`

## Controls

| Control | Does |
| --- | --- |
| Keys | Play notes in free play; answer `FIND`/`BUILD` lesson tasks. |
| `HOME` | Return to the lesson menu. Hold (~700 ms): help; `SEL` toggles the page help, `HOME` goes back. |
| SELECT encoder | Move the highlight through lessons 1–5 and `FREE PLAY` in the menu. |
| `SEL` | Confirm menu/item, advance cards, confirm choices, continue feedback, return from result. |
| `KNOB1`–`KNOB4` | Select options A–D on lesson questions directly; `SEL` confirms. |
| `PLAY` | Replay the current lesson demo or question sound. |
| `OCT-` / `OCT+` | Shift the free-play keyboard octave (saved when leaving free play). |
| `KNOB1`–`KNOB4` (free play) | Unused; free play uses the fixed voice. |
| `SAVE`, `FX`, `ARP`, etc. | Unused in v1. |

Lesson best scores and completion marks, and the free-play octave, survive power-off. MIDI input in free play uses the
same fixed voice and display; MIDI is ignored in lessons. The status line shows the current page/lesson/octave label;
no voice count or CPU meter is displayed.

## Build, test and install

```sh
APP=edufm1 ./build.sh                         # build/edufm1.fwsc (image size line)
python3 apps/edufm1/tests/check.py            # all host checks: PASS per check
APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/lessons.txt   # one host script
tools/install_fw.sh build/edufm1.fwsc         # onto the connected FM-1 (asks first)
```

`check.py` runs the engine/data checks, `smoke`, `audio` (WAV pitch/peak/silence), `lessons`, `free`, `help`, `splash`
and the two-run `persist1`/`persist2` power-cycle test (`DINGHY_FLASH=build/host/edufm1.flash`). Host runs write
`build/host/edufm1.wav` and screenshots as `build/host/edufm1-*.png`.
