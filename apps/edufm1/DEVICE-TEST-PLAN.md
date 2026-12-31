# EduFM-1: device test plan

Install:

```sh
APP=edufm1 ./build.sh
tools/install_fw.sh build/edufm1.fwsc
```

Report results by row number (`PASS`/`FAIL` + note). Run the Round 2 rows 2.1–2.14 for v2 (they map to the spec's
acceptance criteria 1–14). Round 1 rows 1.1–1.12 are kept as the v1 regression reference; rows whose lesson steps
changed are superseded by the matching Round 2 row. At hand-off all rows are untested on the FM-1; host checks in
`apps/edufm1/tests/check.py` pass.

## Round 2: v2 levels, lessons, LEDs and progressions

| # | Do | Expect |
|---|----|--------|
| 2.1 | Switch on. Wait for the splash, then check the Level 1 menu, press `OCT+` twice and `OCT-` back. Turn the SELECT encoder, open a lesson on each level, return with `HOME`, and open `FREE PLAY`. | Splash then Level 1 menu with `LEVEL 1/3`, lessons 1–5 and `FREE PLAY`. `OCT+` shows `LEVEL 2/3` with `NOTES BY EAR`, `MINOR SCALE`, `INTERVALS` and `FREE PLAY`; `OCT+` again shows `LEVEL 3/3` with `MODES`, `INTERVALS` and `FREE PLAY`; `OCT-` goes back and stops at the ends. SELECT moves the highlight; `SEL` opens the item; `HOME` returns to the same level page. |
| 2.2 | Open `1 SCALES`. Play the intro; on the toggle questions press keys to switch them on/off (including one wrong partial selection and `SEL`), then correct and submit `SEL`; complete C, G, F, D and A major. | Cards show `2 2 1 2 2 2 1`; the C major demo plays with key LEDs following the notes. Toggled keys light on screen and panel and give a short ~200 ms blip on switch-on; switching off silences that blip. Wrong `SEL` shows `TRY AGAIN` and keeps the selection; correct `SEL` shows feedback (`C MAJOR HAS NO SHARPS.`, etc.) and scores. |
| 2.3 | Open `4 TRIADS`. Answer the listening questions; on `HOLD C MAJOR: C E G` and `HOLD A MINOR: A C E`, press a key outside the triad, release it, then hold the full triad. | Listening questions distinguish major/minor. Pressing a key outside the target shows `TRY AGAIN`, costs that question's score, and lets you remove it and finish the triad; the complete chord shows feedback naming the triad. |
| 2.4 | Open `5 PROGRESSIONS`. Watch the cards and intro demo, answer the two questions (including one wrong choice), watch feedback and replay with `PLAY`. | Cards show both `P1 [C][F][G][C]` and `P2 [C][G][Am][F]` rows with the active chord block highlighting in time with the intro. During the quiz both rows are static with no highlight. There are only two questions (one P1, one P2); feedback highlights the correct row and advances its active block during replay; passing needs 2/2. |
| 2.5 | Watch the key LEDs on `3 INTERVALS` and `5 PROGRESSIONS` demos (non-ear), then on `NOTES BY EAR`, an ear interval question, a major/minor listening question and a progression listening question; stop a demo with `HOME` and change page. | Key LEDs light for the notes sounding on card/theory demos and question audio marked non-ear; they stay dark during ear-question audio so the answer is not revealed. LEDs turn off when the note ends, the demo is cancelled, and on page changes. Toggled scale/mode keys stay lit on panel and screen while the question is active/feedback. |
| 2.6 | Open Level 2 `NOTES BY EAR`. Listen, press `PLAY`, press a wrong key, then the right key on all five questions. | Each question plays one note with no note name and no key LEDs; `PLAY` repeats it. A wrong key shows `TRY AGAIN`; the right key shows `CORRECT` and names the note (`THAT NOTE IS G4.`, etc.). |
| 2.7 | Open Level 2 `MINOR SCALE`. Watch the intro, then toggle A, E, D, G and C natural minor one octave at a time and submit. | Cards show `2 1 2 2 1 2 2`; the A minor demo plays with key LEDs. Toggle tasks ask A, E, D, G and C minor with short blips, selected-key lighting, `SEL` submission and feedback naming the accidentals. |
| 2.8 | Open Level 1 `INTERVALS`. Play the demo, then on the questions press the second note above the named root: P5, MIN3, P8, MAJ3, P4; make one wrong press first. | The demo plays the intervals; prompts like `PRESS P5 ABOVE C4` are answered with the root-offset note (G4, Eb4, C5, E4, F4). A wrong key shows `TRY AGAIN`; the correct key shows feedback naming the interval; the order is P5, MIN3, P8, MAJ3, P4. |
| 2.9 | Open Level 2 `INTERVALS`. Listen to each interval pair, choose with `KNOB1`–`KNOB4` and confirm with `SEL`; make one wrong choice first. | Each question plays a two-note interval and uses its own A–D option order (question 1: `P5`, `MIN3`, `MAJ3`, `P8`); wrong shows `TRY AGAIN`, correct feedback names the interval (`C4 TO G4 IS A FIFTH.`, etc.). |
| 2.10 | Open Level 3 `INTERVALS`. Listen, press keys to compare notes, press a wrong key once, then press the second note for all five questions. | Each question plays a two-note interval with key LEDs dark; keys sound for comparison; a wrong key shows `TRY AGAIN`; the right second note shows feedback naming the interval and notes (`D4 TO A4 IS A FIFTH.`, etc.). |
| 2.11 | Open Level 3 `MODES`. Read all three cards and watch the demo; toggle D Dorian, E Phrygian, F Lydian, G Mixolydian and A Aeolian. | Cards name all seven relative white-key modes; the demo plays selected modes with key LEDs; toggle tasks accept the one-octave white-key mode starting on the named note and feedback names the mode. |
| 2.12 | On every page and lesson state, check the status line and title. Finish a lesson with a failing score, retry, then pass with just enough (4/5 or 2/2 for Progressions). | Status shows only `LESSON MENU`, `FREE PLAY OCT n`, or `L<level> <pos>/<count> CARD` / `Q<q>/<nq>` / `DONE` — never a voice count or CPU meter. Result shows `score/nq`; below the 80% round-up pass mark shows `KEEP PRACTISING` + `SEL: RETRY`, at/above shows `PASSED` + `SEL: MENU`. |
| 2.13 | Finish a lesson in each of Levels 1, 2 and 3; return to menus and confirm `DONE`/best scores on each level page. In `FREE PLAY` change octave, press `HOME`, switch the FM-1 off and on, and reopen each level page and `FREE PLAY`. | Completed lessons show `DONE` (or their saved best `best/nq`) on all three level pages; free play starts at the saved octave shown in `FREE PLAY OCT n`. Progress survives power-off; old v1 settings are ignored without crashing. |
| 2.14 | Regression: in `FREE PLAY` play single notes and full triads, release and check silence/no clicks/clipping; check `OCT-`/`OCT+` shift and MIDI in; from pages check `HOME` tap/hold help and unused buttons; copy the build output from `APP=edufm1 ./build.sh`. | Notes start/stop cleanly and chords do not clip; toggle blips end after about 200 ms; release falls silent. Free play/MIDI/OCT and help/HOME behave as in Round 1; unused controls do nothing. CPU is measured internally with `DSP_CPU_BEGIN/END` (not displayed); record image size/RAM from the build and note any CPU glitches — do not claim CPU headroom until measured on the FM-1. |

## Round 1: v1 regression reference

Rows 1.3–1.7 describe v1 lesson content and are superseded by Round 2 rows 2.2–2.10; rows 1.1–1.2 and 1.8–1.12 remain
useful regression checks (update 1.7/1.8 expectations for the 10-lesson v2 menu and 2/2 progressions pass mark).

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

All rows 1.1–1.12 and 2.1–2.14 are untested on the FM-1 at hand-off; host checks in `apps/edufm1/tests/check.py` pass.
Record the row number with each result and turn failures into fixes and re-test rows.
