# EduFM-1: music theory and ear training on the FM-1

A beginner's interactive theory and ear trainer: three levels of short lessons with clear explanations, listening
examples and quizzes about notes, scales, intervals, triads, progressions and modes, plus a free-play keyboard that
names the notes played and the chord it hears. Built on the Dinghy target with a fixed, clean voice so what the learner
hears in a lesson is the same sound they explore afterwards.

## Target

Dinghy, because edufm1 uses its own simple synth voice and the existing `firmware/lib` modules (`dsp.h`, `uikit.h`,
`splash.h`); it needs none of M-VAVE's FM1 Open engines, samples or Bluetooth.

## Structure: separate lesson engine and lesson data

The implementation keeps these apart, and the review checks it:

- **`apps/edufm1/lesson_data.h`** — pure data, no logic: level and lesson titles, explanation text, demo note/rhythm
  sequences, question banks (question type, prompt, options, answer, target notes/masks, audio key-LED flag) and the
  chord-progression visual flag, as `static const` tables using the engine's enums and structs. Editing a lesson's
  content changes only this file; adding a whole lesson also needs the app's fixed settings sizing updated.
- **`apps/edufm1/lesson_engine.h`** — generic, content-free engine: state machine (intro / demo / question / feedback /
  result), question handling (multiple choice, key find, hold-build, key toggle with `SEL` submit), answer checking,
  scoring against a lesson's question count, pass mark, and events (`SHOW_CARD`, `PLAY_DEMO`, `QUESTION_STARTED`,
  `ANSWER_CORRECT`, `ANSWER_WRONG`, `LESSON_DONE`, …). It hard-codes no lesson text, note, title or answer; everything
  comes through the lesson tables. It also carries the generic level list and per-audio key-LED flag without using
  them itself.
- **`apps/edufm1/edufm1.c`** — wiring: feeds the data to the engine, turns engine events into sound through
  `dsp_ring_t`, draws the screens and progression chord blocks, drives key LEDs, and saves progress. The free-play
  keyboard and chord detector live outside the lesson engine.

Proof of separation: a host check runs the engine against a small alternate test table of toy lessons with no edufm1
lesson content, and adding a lesson requires no engine change (only data and the app's fixed settings size).

## Levels and lessons

Three level pages, ten lessons total:

| Level | Lesson | What it teaches / asks |
| --- | --- | --- |
| 1 | `NOTES` | Keyboard layout and octave numbers; find named notes on the keys. |
| 1 | `SCALES` | Major scale pattern `2 2 1 2 2 2 1`; toggle a complete one-octave major scale (C, G, F, D, A) and submit with `SEL`. |
| 1 | `INTERVALS` | Interval names and semitone counts; given an interval and root, press the second note. Fixed non-sorted order: P5, MIN3, P8, MAJ3, P4. |
| 1 | `TRIADS` | Major/minor listening questions; hold C major and A minor on the keys, with a wrong key giving `TRY AGAIN`. |
| 1 | `PROGRESSIONS` | I–IV–V–I (`P1`) and I–V–vi–IV (`P2`); two listening questions with visual chord-block rows. |
| 2 | `NOTES BY EAR` | Hear a single note, find it on the keyboard; no note name or key LEDs before the answer. |
| 2 | `MINOR SCALE` | Natural minor pattern `2 1 2 2 1 2 2`; toggle one-octave minor scales (A, E, D, G, C). |
| 2 | `INTERVALS` | Multiple-choice ear exercise: hear a two-note interval and choose its name. Fixed order P5, MIN3, P8, MAJ3, P4. |
| 3 | `MODES` | Relative white-key modes; toggle D Dorian, E Phrygian, F Lydian, G Mixolydian and A Aeolian; cards name all seven modes. |
| 3 | `INTERVALS` | Ear + keyboard task: hear an interval, press the second note on the keyboard. Fixed order P5, MIN3, P8, MAJ3, P4 with different roots. |

`LEVEL 1`, `LEVEL 2` and `LEVEL 3` each contain their lessons followed by `FREE PLAY`. Option B (parallel modes on C)
is parked for a future Level 4 and is not in this version.

## Sound

- **Voice:** 8 polyphonic voices using `dsp.h` (`dsp_voice_pick`, pitch/phase oscillators, `dsp_env`, `dsp_svf`). Each
  voice is a sine plus a soft triangle layer (predominantly sine for clear pitch), through a fixed gentle low-pass
  and an ADSR with fast attack and a short release; soft clip on the mix. No velocity on the FM-1 keys; notes play at a
  comfortable fixed level.
- **Lessons and free play use the same fixed voice.** There are no sound-design controls in v1/v2: no FX, no
  wavetables, no sample playback.
- **Demo playback:** lesson data holds timed note events; the main loop schedules them into the existing main → ISR
  event ring (`dsp_ring_t`), with short gaps between notes and a release so notes never click. No timing work is added
  to `app_audio()`.
- **Scale/mode toggle blip:** turning a key on in a `TOGGLE` question plays a short note blip (about 200 ms) from the
  main loop; turning it off stops that blip. Toggled keys do not sustain.
- **Ear questions:** `NOTES BY EAR`, all multiple-choice interval listening questions, ear keyboard interval
  questions, and major/minor/progression listening questions play their audio with key LEDs dark.
- **Typical sounds:** a C major scale up, two-note intervals, major/minor triads, four-chord progressions
  (I–IV–V–I and I–V–vi–IV), and white-key mode scales.

## Playing it

The FM-1 has 27 keys, four knobs (`KNOB1..4`), the `SELECT` encoder and 14 buttons. Unused controls do nothing.

| Control | Page | Does |
| --- | --- | --- |
| Keys | lesson | In `FIND`/ear-keyboard tasks: press the answer note. In `HOLD`/build tasks: hold all target notes; a key outside the target gives `TRY AGAIN`. In `TOGGLE` scale/mode tasks: press keys to switch them on/off; a short blip sounds when switched on. In free play: play notes. |
| `HOME` | anywhere | Returns to the lesson menu (same level page). Hold `HOME` (~700 ms): help — global page, then the current page's help. |
| `SELECT` encoder | menu | Moves the highlight through the current level's lessons and `FREE PLAY`. |
| `SEL` | menu / lesson | Confirms the highlighted menu item; advances cards, confirms a multiple-choice answer, submits a `TOGGLE` scale/mode answer, continues after feedback, returns to the menu from the result page. |
| `KNOB1`–`KNOB4` | quiz | Each knob selects its option A–D directly (turning KNOB1 picks A, KNOB2 picks B, …); `SEL` confirms. |
| `OCT-` / `OCT+` | menu | Switch to the previous / next level page (`LEVEL 1`–`LEVEL 3`). |
| `PLAY` | lesson | Replays the current demo or question sound; in toggle questions no sound is attached to the question itself. |
| `OCT-` / `OCT+` | free play | Shifts the keyboard octave down/up. |
| `SAVE`, `FX`, `ARP`, etc. | everywhere | Unused (no patches, effects or arpeggiator). |

## The screen

Layout follows `uikit.h`: top row, tabs/header, picture strip (`ui_pic`, 240 px wide), status line at y 202, title at
y 218 with the SAVED flash. The status line shows only the page/level/lesson label in the accent colour; it does not
display a voice count or CPU meter. A full-screen redraw happens on page changes; within a page only changed pieces
redraw.

- **Boot:** splash from `splash.h` (~3 s) with the `EduFM-1` name and a short tagline, then the Level 1 menu.
- **Level menu:** header `EDUFM-1` with `LEVEL n/3`; rows show the level's lesson titles with `DONE` once passed or
  `best/nq` after an attempt, then `FREE PLAY`; the highlighted row is in the accent colour; status `LESSON MENU`; a
  short hint that `OCT-`/`OCT+` change levels.
- **Lesson intro cards:** lesson title and 1–4 short explanation cards (plain text, fit on screen); hint
  `SEL: NEXT   PLAY: HEAR IT`; status `L1 2/5 CARD` (level, lesson within level, state). For the progressions lesson,
  the two progression chord rows are also drawn and their active chord block highlights in time with the intro demo.
- **Question page:** prompt line; for multiple choice the knob row shows the options `A`–`D` (selected in accent); for
  key questions the picture area draws the 27-key keyboard with pressed keys highlighted; for `TOGGLE` questions all
  toggled-on keys are highlighted on screen and on the panel, and `SEL` submits; on wrong submit `TRY AGAIN` appears
  while the selection stays so it can be corrected. Status `L1 2/5 Q1/5` (lesson-local question count).
- **Progressions question:** both progression rows (`P1 [C][F][G][C]` and `P2 [C][G][Am][F]`) are shown with chord
  blocks while the audio plays; neither row nor block is highlighted during the quiz. Chord rows are derived from the
  progression lesson's intro audio data.
- **Feedback:** `CORRECT` or `TRY AGAIN`, the right answer named and one short reason (e.g. `C TO G IS A FIFTH`).
  In progressions feedback the correct row is highlighted; if its audio is replaying, its active block also advances.
  Wrong answers let the learner retry or continue; `SEL` moves on.
- **Result:** `score/nq`, `PASSED` or `KEEP PRACTISING`, then `SEL` for the menu or retry. A lesson passes when the
  score is at least 80% rounded up (`ceil(4*nq/5)`); with 5 questions that is 4/5, with 2 questions it is 2/2.
- **Free play:** a drawn keyboard highlighting every held key; a line of the note names played (e.g. `C  E  G`); the
  detected chord in large text (`C MAJOR`, `A MINOR`, or `---`); status `FREE PLAY OCT 0`.
- **Help:** hold `HOME`: global help (`BUTTON  WHAT IT DOES`), then the page's own help; `HOME` goes back. Help
  mentions `OCT- OCT+` level switching in the menu, toggle key + `SEL` submission, and free-play octave shifting.

Keyboard display uses the same key-to-note mapping as the platform's key input, so the lit key and the note name always
agree.

### Demo key LEDs

While a non-ear demo or question sound plays, the panel key LEDs for the notes sounding light with `fm1_led_key` in
time with the audio; they turn off when the note ends, the demo is cancelled, or the page changes. Ear questions
(notes by ear, interval ear/keyboard, major/minor listening, progression listening) keep the key LEDs dark during
their audio so the answer is not revealed; panel keys still light while the learner presses them. Toggled-on scale/mode
keys stay lit on the panel while the question is active/feedback.

## Free play: note and chord display

- The held keys (and MIDI notes) are tracked with octave; the display shows each held note name and lights its key.
- Chord detection ignores octave: it collects the distinct pitch classes held. Major and minor triads are recognised
  in any inversion; the display names the chord root and quality (`C MAJOR`, `A MINOR`). One held note, fewer than
  three, more than three distinct notes, or any other triad (diminished, augmented, suspended) shows `---`; it never
  guesses.
- Duplicate notes in other octaves (e.g. C3 C4 E4 G4) still read as `C MAJOR`.
- No sound-design knobs; the free-play voice is the fixed lesson voice.

## Saved

- One small settings record through the platform settings path (`store.h` / `settings_save`), version 2: per-lesson
  best score and completed flag for all 10 lessons, and the free-play octave. Record size 15 bytes
  (`ver`, `best[10]`, `done[2]`, `oct`, `pad`). The v1 record (version 1) is not migrated: v1 was never distributed,
  so an old record is ignored and defaults are used.
- Written only when a lesson finishes and when leaving free play if the octave changed — never per key press, knob
  turn, toggle or screen frame. Survives power-off. Saves wait until demos, blips, pending note-offs and held notes
  are quiet.
- Not saved: in-progress question/card position, held/toggled notes, menu highlight, current level page.
- No patches: `patchlog.h` and `link.h` are not used.

## MIDI

- In free play: note on/off from USB-MIDI (and the TRS jack) plays the fixed voice and updates the keyboard, note
  names and chord display, same as panel keys.
- In lessons: MIDI notes are ignored; answers come from the panel keys only.
- No MIDI out, no clock or transport behaviour; unused.

## Budgets

- **CPU:** 8 voices × (2 oscillators + SVF + ADSR), no effects, typically at most 3–4 voices sounding; scale toggle
  blips add short notes but never exceed the voice count. Measure internally with `DSP_CPU_BEGIN/END`
  (`dsp_cpu_now` / `dsp_cpu_max`); do not display a voice count or CPU meter on the learner screen. Do not claim
  headroom before measuring on the FM-1.
- **Flash:** no wavetables, samples or effects; text, lesson tables and code only, plus the ~1.3 KB splash. Target
  well under 32 KB of the 581,564 B app budget; watch the image-size line on every build.
- **RAM / pool:** no FX delay/reverb buffers; 8 voice states, one event ring, keyboard/held-note state, blip slots,
  lesson progress — tens of bytes to a few hundred bytes.
- **If it does not fit:** cut the splash first, then shorten demo sequences (fewer repetitions), not voice quality.

## Out of scope

Sound design in free play, effects, arpeggiator/sequencer, patches/presets, web tool and patch backup, MIDI out,
MIDI clock, samples, microphone/pitch detection, non-English text, multiple learner profiles, score history beyond the
best score, SMK-37-specific features, public release/hub listing, harmonic/melodic minor scales, random question
shuffling, and parallel modes on C (future Level 4 idea).

## Acceptance criteria (the device test plan)

Round 1 rows 1.1–1.12 remain the regression plan for unchanged behavior (notes lesson, free play, MIDI, navigation,
sound). Round 2 covers the v2 behavior below.

1. Switching on shows the splash then the Level 1 menu with `LEVEL 1/3`, lessons 1–5 and `FREE PLAY`; `OCT-`/`OCT+`
   switch to Level 2 (`NOTES BY EAR`, `MINOR SCALE`, `INTERVALS`) and Level 3 (`MODES`, `INTERVALS`), with `FREE PLAY`
   on each page; `SELECT` moves the highlight and `SEL` opens the item.
2. `SCALES`: cards show the major step pattern; the demo plays C major with key LEDs following the notes; a toggle
   question lets the learner switch keys on/off with short blips, selected keys light on screen and panel, wrong `SEL`
   shows `TRY AGAIN` and keeps the selection, correct `SEL` shows feedback and scores; C, G, F, D and A major one-octave
   scales are asked.
3. `TRIADS`: listening questions and hold tasks distinguish major/minor; keeping the `HOLD C MAJOR: C E G` /
   `HOLD A MINOR: A C E` hints, pressing any key outside the target shows `TRY AGAIN`, costs that question's score and
   lets the learner correct; holding the complete triad shows feedback.
4. `PROGRESSIONS`: cards and feedback show visual P1/P2 chord rows with the active chord highlighted during playback;
   the quiz shows both `P1 [C][F][G][C]` and `P2 [C][G][Am][F]` rows statically with no highlight; only two questions
   are asked (one P1, one P2); passing requires 2/2.
5. Demo key LEDs light the keys played on cards/theory demos (scales, minor, modes, intervals demos, triads intro) and
   stay dark during ear-question audio (`NOTES BY EAR`, ear interval questions, major/minor listening, progression
   listening); they clear on note end, cancel and page change.
6. `NOTES BY EAR` (Level 2): each question plays one note; no note name or key LEDs are shown while listening; `PLAY`
   repeats it; pressing a wrong key shows `TRY AGAIN`, pressing the right key shows `CORRECT` and names the note.
7. `MINOR SCALE` (Level 2): cards show `2 1 2 2 1 2 2` and the A minor demo; toggle tasks ask A, E, D, G and C minor
   one-octave scales with short blips, selected-key lighting and `SEL` submission.
8. `INTERVALS` (Level 1): questions state an interval and root (e.g. `PRESS P5 ABOVE C4`); pressing the second note is
   correct, a wrong key shows `TRY AGAIN`; order is the fixed non-sorted P5, MIN3, P8, MAJ3, P4.
9. `INTERVALS` (Level 2): the multiple-choice ear exercise plays an interval pair, four options are chosen with
   `KNOB1`–`KNOB4` and confirmed with `SEL`; wrong shows `TRY AGAIN`; correct feedback names the interval.
10. `INTERVALS` (Level 3): the app plays a two-note interval; the learner presses the second note on the keyboard;
    pressing keys sounds them for comparison; wrong note shows `TRY AGAIN`; correct shows feedback naming the interval
    and notes; no key LEDs during the question audio.
11. `MODES` (Level 3): cards explain modes as the major scale from another note and name all seven relative white-key
    modes; the demo plays selected modes with key LEDs; toggle tasks ask D Dorian, E Phrygian, F Lydian, G Mixolydian
    and A Aeolian (one octave each), with feedback naming the mode.
12. Every lesson screen's status line shows only the level/lesson/question label (e.g. `L2 1/3 Q1/5`) or `LESSON MENU`
    / `FREE PLAY OCT n` — never a voice count or CPU meter; the result screen shows `score/nq` and uses the 80%
    round-up pass mark.
13. Progress survives power-off: best scores and `DONE` marks for completed lessons in all three levels and the
    free-play octave remain after switching the FM-1 off and on; no v1 migration is needed.
14. Sound/navigation regression: notes start/stop without clicks, full chords do not clip, short toggle blips end
    after about 200 ms, release falls silent, free play/MIDI/OCT and help/HOME still work, unused controls do nothing;
    internal CPU is measured with `DSP_CPU_BEGIN/END` and image size is recorded from a real build.

## Open questions

None blocking. Locked defaults: three levels and ten lessons as listed; natural minor only; relative white-key modes
for Level 3, parallel modes on C parked for a future Level 4; fixed non-sorted interval order P5, MIN3, P8, MAJ3, P4
across the three interval lessons; one-octave scale/mode toggles with short blips; progressions two questions with
static P1/P2 rows during the quiz and 2/2 to pass; hints kept on Level 1 hold tasks; settings version 2 with no v1
migration; English only.
