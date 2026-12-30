# EduFM-1: music theory and ear training on the FM-1

A beginner's interactive theory trainer: five short lessons with clear explanations, listening examples and quizzes
about notes, scales, intervals and chords, plus a free-play keyboard that names the notes played and the chord it
hears. Built on the Dinghy target with a fixed, clean voice so what the learner hears in a lesson is the same sound
they explore afterwards.

## Target

Dinghy, because edufm1 uses its own simple synth voice and the existing `firmware/lib` modules (`dsp.h`, `uikit.h`,
`splash.h`); it needs none of M-VAVE's FM1 Open engines, samples or Bluetooth.

## Structure: separate lesson engine and lesson data

The implementation keeps these apart, and the review checks it:

- **`apps/edufm1/lesson_data.h`** — pure data, no logic: lesson titles, explanation text, demo note/rhythm sequences
  and question banks (question type, prompt, options, answer, target notes), as `static const` tables using the
  engine's enums and structs. Editing a lesson's content changes only this file; adding a whole lesson also needs
  the app's fixed menu, settings and status wiring updated.
- **`apps/edufm1/lesson_engine.h`** — generic, content-free engine: state machine (intro / demo / question / feedback /
  result), question selection, answer checking (multiple choice and key-based), scoring and progress, emitting events
  (`SHOW_CARD`, `PLAY_DEMO`, `QUESTION_STARTED`, `ANSWER_CORRECT`, `ANSWER_WRONG`, `LESSON_DONE`, …). It hard-codes no
  lesson text, note, title or answer; everything comes through the lesson tables.
- **`apps/edufm1/edufm1.c`** — wiring: feeds the data to the engine, turns engine events into sound through
  `dsp_ring_t`, draws the screens, and saves progress. The free-play keyboard and chord detector live outside the
  lesson engine.

Proof of separation: a host check runs the engine against a small alternate test table of toy lessons with no edufm1
lesson content, and adding a lesson requires no engine change (only the app wiring for the fixed lesson list).

## Sound

- **Voice:** 8 polyphonic voices using `dsp.h` (`dsp_voice_pick`, pitch/phase oscillators, `dsp_env`, `dsp_svf`). Each
  voice is a sine plus a soft triangle layer (predominantly sine for clear pitch), through a fixed gentle low-pass
  and an ADSR with fast attack and a short release; soft clip on the mix. No velocity on the FM-1 keys; notes play at a
  comfortable fixed level.
- **Lessons and free play use the same fixed voice.** There are no sound-design controls in v1: no FX, no wavetables,
  no sample playback.
- **Demo playback:** lesson data holds timed note events; the main loop schedules them into the existing main → ISR
  event ring (`dsp_ring_t`), with short gaps between notes and a release so notes never click. No timing work is added
  to `app_audio()`.
- **Typical sounds:** a C major scale up, two-note intervals, major/minor triads, and four-chord progressions
  (I–IV–V–I and I–V–vi–IV).

## Playing it

The FM-1 has 27 keys, four knobs (`KNOB1..4`), the `SELECT` encoder and 14 buttons. Unused controls do nothing.

| Control | Page | Does |
| --- | --- | --- |
| Keys | anywhere | In lessons: answer key-based questions (find/play the note or chord). In free play: play notes. |
| `HOME` | anywhere | Returns to the lesson menu. Hold `HOME` (~700 ms): help — global page, then the current page's help. |
| `SELECT` encoder | menu | Moves the highlight through lessons 1–5 and `FREE PLAY`. |
| `SEL` | menu / lesson | Confirms the highlighted menu item; advances cards, confirms a multiple-choice answer, continues after feedback, returns to the menu from the result page. |
| `KNOB1`–`KNOB4` | quiz | Each knob selects its option A–D directly (turning KNOB1 picks A, KNOB2 picks B, …); `SEL` confirms. |
| `PLAY` | lesson | Replays the current demo or question sound. Unused in free play and menu. |
| `OCT-` / `OCT+` | free play (and key questions where useful) | Shifts the keyboard octave down/up. |
| `SAVE`, `FX`, `ARP`, etc. | everywhere | Unused (no patches, effects or arpeggiator in v1). |

## The screen

Layout follows `uikit.h`: top row, tabs/header, picture strip (`ui_pic`, 240 px wide), status line at y 202, title at
y 218 with the SAVED flash. The status line shows only the page label in the accent colour; it does not display a
voice count or CPU meter. A full-screen redraw happens on page changes; within a page only changed pieces redraw.

- **Boot:** splash from `splash.h` (~3 s) with the `EduFM-1` name and a short tagline, then the lesson menu.
- **Lesson menu:** `EDUFM-1` title; the five lessons listed with a completion mark/score (`DONE 5/5` etc.) and
  `FREE PLAY` at the end; the highlighted row in the accent colour; status `LESSON MENU`; a short hold hint.
- **Lesson intro cards:** lesson number/title and 1–3 short explanation cards (plain text, fit on screen); hint
  `SEL: NEXT   PLAY: HEAR IT`; status `LESSON 3/5 CARD`.
- **Question page:** prompt line; for multiple choice the knob row shows the four options `A`–`D` (the selected one in
  the accent colour); for key questions the picture area draws the 27-key keyboard with the target region and any
  pressed key highlighted; locality hints; status `LESSON 3/5 Q2/5`.
- **Feedback:** `CORRECT` or `TRY AGAIN`, the right answer named and one short reason (e.g. `C TO G IS A FIFTH`).
  Wrong answers let the learner retry or continue; `SEL` moves on.
- **Result:** score out of 5, `PASSED` (4/5 or more) or `KEEP PRACTISING`, then `SEL` for the menu or retry.
- **Free play:** a drawn keyboard highlighting every held key; a line of the note names played (e.g. `C  E  G`); the
  detected chord in large text (`C MAJOR`, `A MINOR`, or `---`); status `FREE PLAY OCT 0`.
- **Help:** hold `HOME`: global help (`BUTTON  WHAT IT DOES`), then the page's own help; `HOME` goes back.

Keyboard display uses the same key-to-note mapping as the platform's key input, so the lit key and the note name always
agree.

## Free play: note and chord display

- The held keys (and MIDI notes) are tracked with octave; the display shows each held note name and lights its key.
- Chord detection ignores octave: it collects the distinct pitch classes held. Major and minor triads are recognised
  in any inversion; the display names the chord root and quality (`C MAJOR`, `A MINOR`). One held note, fewer than
  three, more than three distinct notes, or any other triad (diminished, augmented, suspended) shows `---`; it never
  guesses.
- Duplicate notes in other octaves (e.g. C3 C4 E4 G4) still read as `C MAJOR`.
- No sound-design knobs; the free-play voice is the fixed lesson voice.

## Saved

- One small settings record through the platform settings path (`store.h` / `settings_save`): per-lesson best score
  and completed flag, and the free-play octave.
- Written only when a lesson finishes and when leaving free play if the octave changed — never per key press, knob
  turn or screen frame. Survives power-off.
- Not saved: in-progress question/card position, held notes, menu highlight.
- No patches: `patchlog.h` and `link.h` are not used in v1.

## MIDI

- In free play: note on/off from USB-MIDI (and the TRS jack) plays the fixed voice and updates the keyboard, note
  names and chord display, same as panel keys.
- In lessons: MIDI notes are ignored; answers come from the panel keys only.
- No MIDI out, no clock or transport behaviour; unused.

## Budgets

- **CPU:** 8 voices × (2 oscillators + SVF + ADSR), no effects, typically at most 3–4 voices sounding. Expected well
  below the reference TastyWaves load (12 voices × 2 wavetable oscillators + SVF ≈ 50 %); measure internally with
  `DSP_CPU_BEGIN/END` (`dsp_cpu_now` / `dsp_cpu_max`); do not display a voice count or CPU meter on the learner screen.
  Do not claim headroom before measuring on the FM-1.
- **Flash:** no wavetables, samples or effects; text, lesson tables and code only, plus the ~1.3 KB splash. Target well
  under 32 KB of the 581,564 B app budget; watch the image-size line on every build.
- **RAM / pool:** no FX delay/reverb buffers; 8 voice states, one event ring, keyboard/held-note state and lesson
  progress — tens of bytes to a few hundred bytes.
- **If it does not fit:** cut the splash first, then shorten demo sequences (fewer repetitions), not voice quality.

## Out of scope

Sound design in free play, effects, arpeggiator/sequencer, patches/presets, web tool and patch backup, MIDI out,
MIDI clock, samples, microphone/pitch detection, non-English text, multiple learner profiles, score history beyond the
best score, SMK-37-specific features, and public release/hub listing (that comes later after it graduates).

## Acceptance criteria (the device test plan)

1. Switch on: the EduFM-1 splash shows, then the lesson menu listing lessons 1–5 and `FREE PLAY`; turning the SELECT
   encoder moves the highlight and `SEL` opens the item.
2. Lesson 1 (notes & octaves): a demo plays C4; the prompt asks `FIND C4`; pressing C4 shows `CORRECT`, a wrong key
   shows `TRY AGAIN`; the keyboard picture lights the key; finishing 5 questions shows the score and saves it.
3. Lesson 2 (steps & major scale): the demo plays the C major scale; quiz questions are answered with the keys/knobs
   and feedback names the right note.
4. Lesson 3 (intervals): `PLAY` repeats the two-note interval; turning `KNOB1`–`KNOB4` selects an option and `SEL`
   confirms; feedback names the interval (e.g. `C TO G IS A FIFTH`).
5. Lesson 4 (major/minor triads): listening questions and key tasks on the keyboard distinguish major from minor;
   feedback explains the right answer.
6. Lesson 5 (progressions): the demo plays I–IV–V–I and I–V–vi–IV; the learner identifies which one was heard.
7. Pass mark: a score of 4/5 or more shows `PASSED`; a lower score shows `KEEP PRACTISING` and can be retried.
8. Progress survives power-off: a completed lesson's mark is still in the menu after switching the FM-1 off and on;
   the free-play octave is kept too (leaving free play with `HOME` saves it).
9. Free play: keys play the clean fixed voice; the screen lights the held keys and lists their note names; holding a
   major triad in any inversion shows the right `… MAJOR` chord, a minor triad `… MINOR`, one note or an unrecognised
   combination shows `---`; `OCT-`/`OCT+` shift the keyboard.
10. A USB-MIDI note in free play sounds and updates the note and chord display; MIDI notes do not answer lesson
    questions.
11. Navigation: `HOME` reaches the menu from every page; holding `HOME` opens the global and page help; unused
    buttons and knobs do nothing.
12. Sound: notes start and stop without clicks, the mix never clips with a full chord, and the voice falls silent
    after the release. CPU is measured internally with `DSP_CPU_BEGIN/END` and image size is recorded from a real build;
    no voice count or CPU meter is shown on the screen.

## Open questions

None blocking. Defaults locked: pass mark 4/5; MIDI input in free play only; wrong answers give `TRY AGAIN` with no
penalty; only major/minor triads are recognised; lesson 5 covers the two progressions above; English only.
