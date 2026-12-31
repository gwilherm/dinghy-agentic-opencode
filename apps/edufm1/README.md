# EduFM-1

EduFM-1 is an interactive music-theory and ear-training firmware for the M-VAVE FM-1: three levels with ten guided
lessons and a free-play keyboard with note names and major/minor triad detection. It uses one fixed voice with no
sound-design controls, effects, patches or MIDI out.

Level 1 has `NOTES`, `SCALES`, `INTERVALS`, `TRIADS` and `PROGRESSIONS`; Level 2 has `NOTES BY EAR`, `MINOR SCALE` and
`INTERVALS`; Level 3 has `MODES` and `INTERVALS`. Each level page ends with `FREE PLAY`.

- Spec: `specs/edufm1.md`
- Plan: `plans/edufm1.md`
- Device test plan: `apps/edufm1/DEVICE-TEST-PLAN.md`
- v1 device test report (preserved): `apps/edufm1/DEVICE-TEST-REPORT-edufm1-v1.0.md`

## Controls

| Control | Does |
| --- | --- |
| Keys | Play notes in free play; answer `FIND`/`BUILD` lesson tasks. In `TOGGLE` scale/mode tasks, switch keys on/off (short blip on; `SEL` submits). |
| `HOME` | Return to the same level's lesson menu. Hold (~700 ms): help; `SEL` toggles the page help, `HOME` goes back. |
| SELECT encoder | Move the highlight through the current level's lessons and `FREE PLAY`. |
| `SEL` | Confirm menu/item, advance cards, confirm choices, submit a `TOGGLE` selection, continue feedback, return from result. |
| `KNOB1`–`KNOB4` | Select options A–D on multiple-choice questions directly; `SEL` confirms. |
| `PLAY` | Replay the current lesson demo or question sound. |
| `OCT-` / `OCT+` | In the menu: switch to the previous/next level page (`LEVEL 1`–`LEVEL 3`). In free play: shift the keyboard octave (saved when leaving free play). |
| `SAVE`, `FX`, `ARP`, etc. | Unused. |

Lesson best scores and completion marks for all ten lessons, and the free-play octave, survive power-off in a 15-byte
version-2 settings record. Version-1 records are ignored (no migration). Saves wait for demos, blips, pending
note-offs and held notes to be quiet. MIDI input in free play uses the same fixed voice and display; MIDI is ignored in
lessons. The status line shows only the page/level/lesson/octave label; no voice count or CPU meter is displayed.

## Build, test and install

```sh
APP=edufm1 ./build.sh                                           # build/edufm1.fwsc (image size line)
python3 apps/edufm1/tests/check.py                              # all host checks: PASS per check
APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/lessons1.txt  # one host script (also lessons2/3, menu, blips, ...)
tools/install_fw.sh build/edufm1.fwsc                           # onto the connected FM-1 (asks first)
```

`check.py` runs the engine/data checks, `smoke`, `audio` (WAV pitch/peak/silence), `menu` (three level pages),
`lessons1`/`lessons2`/`lessons3` (all ten lessons and wrong-answer paths), `free`, `blips` (200 ms toggle blip),
`demo_off` (demo LEDs stop when a no-audio question starts), `help`, `splash`, and the two-run `persist1`/`persist2`
power-cycle test including a version-1 record ignored check
(`DINGHY_FLASH=build/host/edufm1.flash`). Host runs write `build/host/edufm1.wav` and screenshots as
`build/host/edufm1-*.png`.
