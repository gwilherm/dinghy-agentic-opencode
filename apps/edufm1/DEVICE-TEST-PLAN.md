# EduFM-1: device test plan

Install:

```sh
APP=edufm1 ./build.sh
tools/install_fw.sh build/edufm1.fwsc
```

Report results by row number (`PASS`/`FAIL` + note). Rows 1.1–1.12 map to the spec's acceptance criteria 1–12.
At hand-off all rows are untested on the FM-1; host checks in `apps/edufm1/tests/check.py` pass.

| # | Do | Expect |
|---|----|--------|
| 1.1 | Switch on. Wait for the splash, then turn the SELECT encoder and press `SEL` on a lesson and on `FREE PLAY`. | The `EduFM-1` splash shows, then the lesson menu lists lessons 1–5 and `FREE PLAY`. Turning SELECT moves the highlight; `SEL` opens the highlighted item. |
| 1.2 | Open `1 NOTES`. Step through the cards with `SEL`; press `PLAY` to replay the demo; answer the `FIND …` questions, including one wrong key. | The intro demo plays C4 E4 G4 C5. Pressing the right key shows `CORRECT`; a wrong key shows `TRY AGAIN`. The keyboard picture lights the pressed key. Finishing 5 questions shows the score and saves it. |
| 1.3 | Open `2 SCALE`. Play the intro demo, then answer the choice and `FIND` questions. | The demo plays the C major scale. Knobs `KNOB1`–`KNOB4` choose A–D, `SEL` confirms, and keys answer `FIND` questions. Feedback names the right note/reason. |
| 1.4 | Open `3 INTERVALS`. During a question press `PLAY`; turn `KNOB1`–`KNOB4`, press `SEL`, including one wrong choice. | `PLAY` repeats the two-note interval. The selected knob value is highlighted; a wrong choice shows `TRY AGAIN`; correct feedback names the interval (e.g. `C TO G IS A FIFTH`). |
| 1.5 | Open `4 TRIADS`. Answer the listening questions, then hold the notes for the `HOLD C MAJOR` and `HOLD A MINOR` tasks in stages. | Listening questions distinguish major from minor. Holding a partial chord does not complete the task; holding all three notes completes it and feedback explains the right answer. |
| 1.6 | Open `5 PROGRESSIONS`. Play the intro demo and answer the questions. | The demo plays `I-IV-V-I` (C F G C) and `I-V-vi-IV` (C G Am F). The learner identifies which progression was heard. |
| 1.7 | Finish a lesson with fewer than 4/5 correct (use wrong answers), then press `SEL` to retry and finish with 4/5 or more. | A score below 4/5 shows `KEEP PRACTISING` with `SEL: RETRY`; retrying restarts the lesson. 4/5 or more shows `PASSED` with `SEL: MENU`. The best score and completion mark are saved. |
| 1.8 | Complete a lesson, leave it, switch the FM-1 off and on. Reopen the menu. Then enter `FREE PLAY`, change octave with `OCT+`/`OCT-`, press `HOME` (leaving free play saves the octave), switch off and on, and reopen `FREE PLAY`. | The completed lesson still shows `DONE` (or its saved best score) in the menu. Free play starts at the saved octave shown in `FREE PLAY OCT n`. |
| 1.9 | In `FREE PLAY`, play a single note, C major and A minor triads in different inversions, then an unrecognised set such as C C# D. Hold a chord and press `OCT-`/`OCT+`. | Keys play the clean fixed voice and the screen lights held keys and lists note names. Major/minor triads in any inversion show `… MAJOR`/`… MINOR`; one note or an unrecognised set shows `---`. `OCT-`/`OCT+` release held notes and shift the keyboard octave. |
| 1.10 | In `FREE PLAY`, send a USB-MIDI note on/off. Then open a lesson question and send the correct MIDI note. | The MIDI note sounds and updates the note names and chord display in free play. In a lesson the MIDI note is ignored; only panel keys answer questions. |
| 1.11 | From a lesson and from `FREE PLAY`, press `HOME`. Hold `HOME`; press `SEL` in help; tap `HOME`. Try unused buttons (`SAVE`, `FX`, `ARP`, …) and knobs outside their pages. | `HOME` returns to the menu from every page. Holding `HOME` opens the global help page; `SEL` toggles the current page's help; tapping `HOME` returns to the previous page. Unused controls do nothing. |
| 1.12 | Play single notes and a full triad, release them, and copy the build output from `APP=edufm1 ./build.sh`. | Notes start and stop without clicks; the full chord does not clip; the voice is silent after release. The status line shows only the page label (no `V n/8 CPU nn%` meter). Record the build's image size/RAM line (target well under 32 KB app budget) and note any CPU glitches; do not claim CPU headroom until measured on the FM-1. |

## Untested rows

All rows 1.1–1.12 are untested on the FM-1 at hand-off. Record the row number with each result and turn failures into
fixes and re-test rows.
