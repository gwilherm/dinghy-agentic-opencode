# EduFM-1 v2: plan

(spec: `specs/edufm1.md`)

## Start

Baseline is v1 at tag `edufm1-v1.0` (commit `2d94899`, branch `edu-fm1`): the working app, engine, data,
tests and v1 device test report already exist. Keep the v1 tag and test report untouched. This plan adds the v2
levels, lessons, toggle engine, LEDs, progressions visuals and settings changes.

- **Keep:** the separate content-free `lesson_engine.h` and pure `static const` `lesson_data.h`, the fixed integer voice
  and `DSP_CPU_BEGIN/END` measurement, the `platform.c` + `dsp.h` include pattern, `FONTS_SPLEEN`, `uikit.h` layout,
  split-screen/redraw-only-changes rules, host scripts and `APP=edufm1 sh tests/run_host.sh <script>`.
- **Cut/replace:** the v1 `SCALE` choice/find questions, v1 intervals lesson shape, 5-question progressions duplicate
  questions, `EDU_SET_VERSION 1` 9-byte record, single flat menu, global `LESSON n/5` status and hard-coded `/5` and
  `>= 4` pass checks.
- **Add:** 3 level pages, 10 lessons, `LE_Q_TOGGLE`, build wrong-key handling, generalized `nq`/pass mark, explicit
  per-audio LED flags, demo key LEDs, toggle blips, progression chord rows with active-block animation, settings
  version 2, and the v2 tests/device rows.

Every source file starts with `/* SPDX-License-Identifier: GPL-3.0-only */`. No changes to `firmware/`,
`firmware/lib/` or `tests/` are expected. No outward release/push/hub/website work in this plan.

## Parameters and limits

No user synth parameters in v2; the voice constants stay as in v1. New compile-time constants:

| constant | value | meaning |
| --- | --- | --- |
| `EDU_SET_VERSION` | `2u` | settings record version; v1 records ignored (not migrated) |
| `edu_set_t` | 15 bytes | `ver(1) best[10](10) done[2](2) oct(1) pad(1)`; `_Static_assert(sizeof == 15)` |
| `EDU_N_LESSONS` | `10` | total lessons in `EDU_BOOK` |
| `EDU_N_LEVELS` | `3` | level pages |
| `BLIP_MS` | `200u` | short toggle-on blip length |
| `BLIP_N` | `4u` | simultaneous blip slots (main-loop scheduled, never in ISR) |
| `LE_QF_PROG` | `2u` | question visual flag: draw P1/P2 progression chord rows |
| `LE_LF_PROG` | `1u` | lesson visual flag: draw P1/P2 rows on the lesson cards |

Lesson tables have 10 lessons in 3 contiguous level ranges:
`EDU_LEVELS[3] = {{"LEVEL 1",0,5},{"LEVEL 2",5,3},{"LEVEL 3",8,2}}`.
Pass mark for a lesson with `nq` questions: `le_pass_mark(l) = (4*nq + 4) / 5` (ceil(80%)); 5 questions -> 4/5,
2 questions -> 2/2.

Text limits remain: lesson title <=12, each card line <=28, prompt/explain <=28, option <=5, 1..4 lines per card.
All lesson strings ASCII. Titles: `NOTES`, `SCALES`, `INTERVALS`, `TRIADS`, `PROGRESSIONS`, `NOTES BY EAR`,
`MINOR SCALE`, `MODES`.

## Files

- `apps/edufm1/lesson_engine.h` — content-free engine with v2 types/state machine.
- `apps/edufm1/lesson_data.h` — pure `static const` tables for 3 levels and 10 lessons.
- `apps/edufm1/edufm1.c` — fixed voice ISR, demo scheduler/LEDs, toggle blips, lesson/menu/free screens,
  progression visuals, settings.
- `apps/edufm1/app.json` — update `about` text; keep identity `FM-1_998`, `data_family` `EDUFM`.
- `apps/edufm1/README.md` — v2 controls/levels/build/test/install notes.
- `apps/edufm1/DEVICE-TEST-PLAN.md` — Round 2 rows 2.1–2.14 plus unchanged Round 1 regression note.
- `apps/edufm1/tests/engine_check.c` — toy-data engine tests for v2.
- `apps/edufm1/tests/engine_data_check.c` — data invariants for 10 lessons/3 levels.
- `apps/edufm1/tests/*.txt` — host scripts (updated/additions below).
- `apps/edufm1/tests/check.py` — runs all host checks and checks their logs/screens/WAV.

## Steps

### 1. [implementer] Lesson engine v2 types and behavior

Change `apps/edufm1/lesson_engine.h` (keep it free of any lesson text, note, title or answer):

```c
enum { LE_Q_CHOICE, LE_Q_FIND, LE_Q_BUILD, LE_Q_TOGGLE };
enum { LE_QF_PROG = 2u };          /* question: draw progression rows */
enum { LE_LF_PROG = 1u };          /* lesson: draw progression rows on cards */
/* existing event/state enums stay; add no new events unless needed */

typedef struct {
    uint8_t kind, nopt, answer, target;
    uint16_t pcs;                  /* LE_Q_BUILD: 12-bit pitch-class mask */
    uint32_t keys;                 /* LE_Q_TOGGLE: 27-bit key mask relative to MIDI 53 */
    const char *prompt, *const *options, *explain;
    const le_note_t *audio; uint8_t naudio;
    uint8_t leds;                  /* 1: key LEDs follow this audio; 0: ear audio, LEDs dark */
    uint8_t flags;                 /* LE_QF_PROG */
} le_question_t;

typedef struct {
    const char *title;
    const le_card_t *cards; uint8_t ncards;
    const le_note_t *intro_audio; uint8_t nintro;
    const le_question_t *qs; uint8_t nq;
    uint8_t intro_leds;            /* 1: key LEDs follow intro audio */
    uint8_t flags;                 /* LE_LF_PROG */
} le_lesson_t;

typedef struct { const char *title; uint8_t first, count; } le_level_t;
typedef struct {
    const le_lesson_t *lessons; uint8_t n;
    const le_level_t *levels; uint8_t nlevels;
} le_book_t;
```

Add `uint32_t key_mask; uint8_t audio_leds;` to `le_ctx_t` (append after existing fields). Add helper:

```c
static inline uint8_t le_pass_mark(const le_lesson_t *l)
{
    if (!l || !l->nq) return 0;
    return (uint8_t)((4u * l->nq + 4u) / 5u);
}
```

Behaviour changes:
- `le_clear_held`: also zero `key_mask`.
- `le_enter`: set `audio_leds = l->intro_leds ? 1u : 0u` when intro audio is loaded, else 0; `le_begin_question`:
  clear `key_mask`; set `audio_leds = q->leds ? 1u : 0u` when question audio is loaded, else 0; include
  `LE_EV_PLAY_DEMO` only when audio exists as before (question can have audio with `leds = 0` for ear tests).
- `le_play`: when queueing demo audio set `audio_leds` from `l->intro_leds` (cards) or `q->leds`
  (question/feedback).
- `le_sel` on `LE_ST_RESULT`: pass when `score >= le_pass_mark(l)`; otherwise retry via `le_enter`.
- `le_sel` on `LE_ST_QUESTION`:
  - `LE_Q_CHOICE` as before.
  - `LE_Q_TOGGLE`: compare `key_mask == q->keys`; on match go to feedback/correct/score as a choice; on mismatch set
    `first_try = 0`, stay in `LE_ST_QUESTION`, queue `LE_EV_ANSWER_WRONG`, and keep `key_mask`/selection intact.
  - `LE_Q_FIND`/`LE_Q_BUILD`: do nothing.
- `le_knob`: only `LE_Q_CHOICE` as before.
- `le_key` in `LE_ST_QUESTION`:
  - `LE_Q_FIND`: down checks exact MIDI note target as before; wrong down clears `first_try` and emits
    `LE_EV_ANSWER_WRONG` once (only while `first_try` was 1).
  - `LE_Q_BUILD`: rebuild `pc_mask` on down/up. On down: if `pc_mask == q->pcs` -> feedback/correct/score as before;
    else if `(pc_mask & ~q->pcs) != 0` -> set `first_try = 0` and queue `LE_EV_ANSWER_WRONG` (a key outside the target
    triad is wrong), staying on the question. No wrong event for partial target subsets.
  - `LE_Q_TOGGLE`: on down only (ignore up), if `note` is 53..79 toggle bit `(note - 53)` in `key_mask`; no immediate
    answer/event. Selection is only confirmed by `le_sel`.
- All other state/key behaviour stays as v1.

Update `apps/edufm1/tests/engine_check.c` (toy book only):
- Add one `le_level_t` entry referencing the toy lesson; assert the level fields are carried.
- Make a toy `LE_Q_TOGGLE` question with `keys`; test wrong `SEL` stays in question with `key_mask` kept and
  `LE_EV_ANSWER_WRONG`; then toggle to the exact mask and `SEL` gives correct/score.
- Test `LE_Q_BUILD` with an extra wrong key emits wrong, loses `first_try` score, then removing it and completing the
  target still gives correct (score not incremented for that question); test an inversion/other octave still matches
  `pcs`.
- Add a 2-question toy lesson: `le_pass_mark == 2`, score 1 fails/retries, score 2 passes; also assert a 4-question
  toy lesson pass mark is 4.
- Test `audio_leds` is 1 for a question with `leds = 1`, 0 for `leds = 0` ear audio (event still `PLAY_DEMO`), and
  intro `audio_leds` follows `intro_leds`.
- Keep ending line `all edufm1 engine checks passed`.

Command:
`mkdir -p build/host && cc -O1 -Wall -Wextra -Iapps/edufm1 -o build/host/edufm1_engine_check apps/edufm1/tests/engine_check.c && build/host/edufm1_engine_check`
`! grep -Eiq 'C4|octave|interval|triad|progression|scale|edufm' apps/edufm1/lesson_engine.h`
`APP=edufm1 ./build.sh`

Done: toy engine checks pass, grep finds no lesson content, app still builds (old data step may follow with missing
fields zero-initialized).

### 2. [implementer] Lesson data v2: 3 levels, 10 lessons

Rewrite `apps/edufm1/lesson_data.h` as pure `static const` tables using the v2 engine structs. All questions/lessons
include explicit `keys`, `leds`, `flags`, `intro_leds` fields. Fixed answer key masks are 27-bit masks relative to
MIDI 53 (`F3` = bit 0, `C4` = bit 7, ... `G5` = bit 26).

Levels/book:

```c
static const le_level_t EDU_LEVELS[3] = {
    { "LEVEL 1", 0, 5 },
    { "LEVEL 2", 5, 3 },
    { "LEVEL 3", 8, 2 }
};
static const le_lesson_t EDU_LESSONS[10] = { ... };
static const le_book_t EDU_BOOK = { EDU_LESSONS, 10, EDU_LEVELS, 3 };
```

Lesson-by-lesson exact content (`@` = MIDI note @ start_ms + hold_ms; all `le_note_t` use these values):

**0 `NOTES`** (Level 1)
- Cards and intro audio stay as v1 (`l0_c1`, `l0_c2`, 60@0+300,64@400+300,67@800+300,72@1200+300), `intro_leds=1`,
  `flags=0`.
- Five `LE_Q_FIND` questions stay exactly as v1 (`FIND C4/E4/G4/A4/C5`, targets 60/64/67/69/72, explains same), no
  audio, `leds=0`, `flags=0`.

**1 `SCALES`** (Level 1) — replaces v1 `SCALE`
- Card 1 lines: `A SEMITONE IS ONE KEY.`, `A WHOLE STEP IS TWO KEYS.`, `MAJOR SCALE STEPS:`, `2 2 1 2 2 2 1`.
- Card 2 lines: `C MAJOR: C D E F G A B C.`, `E-F AND B-C ARE HALF STEPS.`, `TOGGLE KEYS. SEL TO SUBMIT.`,
  `PLAY: HEAR THE SCALE.`
- Intro audio C major C4-C5: 60@0+250, 62@300+250, 64@600+250, 65@900+250, 67@1200+250, 69@1500+250,
  71@1800+250, 72@2100+250; `intro_leds=1`, `flags=0`.
- Five `LE_Q_TOGGLE` questions (`nopt=0 answer=0 target=0 pcs=0 leds=0 flags=0`):
  1. prompt `TOGGLE C MAJOR: C4-C5`, keys `0x000D5A80u`, explain `C MAJOR HAS NO SHARPS.`
  2. prompt `TOGGLE G MAJOR: G3-G4`, keys `0x00006AD4u`, explain `G MAJOR HAS F#.`
  3. prompt `TOGGLE F MAJOR: F3-F4`, keys `0x00001AB5u`, explain `F MAJOR HAS Bb.`
  4. prompt `TOGGLE D MAJOR: D4-D5`, keys `0x00356A00u`, explain `D MAJOR HAS F# AND C#.`
  5. prompt `TOGGLE A MAJOR: A3-A4`, keys `0x0001AB50u`, explain `A MAJOR HAS F#, C#, G#.`

**2 `INTERVALS`** (Level 1) — interval name/keyboard task
- Card 1: `AN INTERVAL IS THE DISTANCE`, `BETWEEN TWO NOTES.`, `COUNT THE STEPS TO FIND IT.`
- Card 2: `P5 = SEVEN SEMITONES.`, `MIN3 = THREE.  MAJ3 = FOUR.`, `P4 = FIVE.  P8 = TWELVE.`, `PRESS THE SECOND NOTE.`
- Intro audio (P5, MIN3, P8, MAJ3, P4 in that fixed order): 60@0+250,67@300+250, 60@900+250,63@1200+250,
  60@1800+250,72@2100+250, 60@2700+250,64@3000+250, 60@3600+250,65@3900+250; `intro_leds=1`.
- Five `LE_Q_FIND` questions, fixed order P5, MIN3, P8, MAJ3, P4, no audio (`leds=0 flags=0`):
  1. prompt `PRESS P5 ABOVE C4`, target 67, explain `C4 TO G4 IS A FIFTH.`
  2. prompt `PRESS MIN3 ABOVE C4`, target 63, explain `C4 TO Eb4 IS A MINOR 3RD.`
  3. prompt `PRESS P8 ABOVE C4`, target 72, explain `C4 TO C5 IS AN OCTAVE.`
  4. prompt `PRESS MAJ3 ABOVE C4`, target 64, explain `C4 TO E4 IS A MAJOR 3RD.`
  5. prompt `PRESS P4 ABOVE C4`, target 65, explain `C4 TO F4 IS A FOURTH.`

**3 `TRIADS`** (Level 1) — keep v1 cards/intro/questions, change LED and build semantics
- Cards and intro audio (60/64/67@0+500, 57/60/64@900+500) stay v1, `intro_leds=1`.
- Listening questions 1–3 stay v1 (`MAJOR OR MINOR?`, audio leds = 0 because ear), build questions 4–5 keep hints
  `HOLD C MAJOR: C E G` (`pcs=0x091`) and `HOLD A MINOR: A C E` (`pcs=0x211`), `leds=0`. Explain strings stay v1.

**4 `PROGRESSIONS`** (Level 1) — remove duplicates, visual flag, 2 questions
- Cards stay v1 exactly, `intro_leds=1`, `flags=LE_LF_PROG`.
- Intro audio stays v1 24 notes (P1 C/F/G/C at 0/600/1200/1800; P2 C/G/Am/F at 2800/3400/4000/4600; hold 450).
- Exactly two `LE_Q_CHOICE` questions (`nq=2`), options `P1`,`P2`, audio = 12 notes (chord starts 0/600/1200/1800,
  hold 450), `leds=0` (ear audio), `flags=LE_QF_PROG`:
  1. P1 audio, answer 0, prompt `WHICH PROGRESSION?`, explain `P1: I-IV-V-I.`
  2. P2 audio, answer 1, prompt `WHICH PROGRESSION?`, explain `P2: I-V-vi-IV.`

**5 `NOTES BY EAR`** (Level 2)
- Card 1: `LISTEN TO ONE NOTE.`, `FIND IT ON THE KEYS.`, `PRESS PLAY TO HEAR IT AGAIN.`
- Card 2: `SHARPS ARE THE BLACK KEYS.`, `LISTEN FIRST, THEN PRESS.`, `NO HINTS. TRUST YOUR EAR.`
- No intro audio (`intro_audio=0,nintro=0,intro_leds=0`).
- Five `LE_Q_FIND` questions, each audio a single note at 0+500, `leds=0`, prompt `FIND THE NOTE YOU HEAR`:
  1. target 67, audio 67, explain `THAT NOTE IS G4.`
  2. target 65, audio 65, explain `THAT NOTE IS F4.`
  3. target 73, audio 73, explain `THAT NOTE IS C#5.`
  4. target 62, audio 62, explain `THAT NOTE IS D4.`
  5. target 69, audio 69, explain `THAT NOTE IS A4.`

**6 `MINOR SCALE`** (Level 2)
- Card 1: `NATURAL MINOR STEPS:`, `2 1 2 2 1 2 2`, `A MINOR USES WHITE KEYS:`, `A B C D E F G A`
- Card 2: `THE HALF STEPS ARE`, `B-C AND E-F.`, `TOGGLE KEYS. SEL TO SUBMIT.`, `PLAY: HEAR THE SCALE.`
- Intro audio A natural minor A3-A4: 57@0+250,59@300+250,60@600+250,62@900+250,64@1200+250,65@1500+250,
  67@1800+250,69@2100+250; `intro_leds=1`.
- Five `LE_Q_TOGGLE` questions:
  1. prompt `TOGGLE A MINOR: A3-A4`, keys `0x00015AD0u`, explain `A MINOR HAS NO SHARPS.`
  2. prompt `TOGGLE E MINOR: E4-E5`, keys `0x00AD6800u`, explain `E MINOR HAS F#.`
  3. prompt `TOGGLE D MINOR: D4-D5`, keys `0x002B5A00u`, explain `D MINOR HAS Bb.`
  4. prompt `TOGGLE G MINOR: G3-G4`, keys `0x000056B4u`, explain `G MINOR HAS Bb AND Eb.`
  5. prompt `TOGGLE C MINOR: C4-C5`, keys `0x000AD680u`, explain `C MINOR HAS Eb, Ab, Bb.`

**7 `INTERVALS`** (Level 2) — multiple-choice ear exercise
- Card 1: `AN INTERVAL IS THE DISTANCE`, `BETWEEN TWO NOTES.`, `LISTEN AND NAME IT.`
- Card 2: `P5 = SEVEN SEMITONES.`, `MIN3 = THREE.  MAJ3 = FOUR.`, `P4 = FIVE.  P8 = TWELVE.`, `PLAY: HEAR EACH PAIR.`
- Intro audio = same five pairs/order as Level 1 intervals demo (P5, MIN3, P8, MAJ3, P4), `intro_leds=1`.
- Five `LE_Q_CHOICE` questions, all prompt `WHICH INTERVAL?`, audio pair = `root@0+350, second@300+350`, `leds=0`
  (ear audio), fixed order P5, MIN3, P8, MAJ3, P4:
  1. audio 60→67 (P5), options `P5`,`MIN3`,`MAJ3`,`P8`, answer 0, explain `C4 TO G4 IS A FIFTH.`
  2. audio 60→63 (MIN3), options `MAJ3`,`MIN3`,`P4`,`P5`, answer 1, explain `C4 TO Eb4 IS A MINOR 3RD.`
  3. audio 60→72 (P8), options `P8`,`P5`,`P4`,`MAJ3`, answer 0, explain `C4 TO C5 IS AN OCTAVE.`
  4. audio 60→64 (MAJ3), options `MIN3`,`MAJ3`,`P4`,`P5`, answer 1, explain `C4 TO E4 IS A MAJOR 3RD.`
  5. audio 60→65 (P4), options `MAJ3`,`P4`,`MIN3`,`P5`, answer 1, explain `C4 TO F4 IS A FOURTH.`

**8 `MODES`** (Level 3)
- Card 1: `MODES ARE THE MAJOR SCALE`, `STARTED ON ANOTHER NOTE.`, `ALL USE THE SAME WHITE KEYS.`, `C IONIAN = C MAJOR.`
- Card 2: `D DORIAN  E PHRYGIAN`, `F LYDIAN  G MIXOLYDIAN`, `A AEOLIAN = NATURAL MINOR`, `B LOCRIAN`
- Card 3: `ALL ARE WHITE-KEY MODES.`, `TOGGLE KEYS. SEL TO SUBMIT.`, `PLAY: HEAR EACH MODE.`
- Intro audio D Dorian D4-D5: 62@0+250,64@300+250,65@600+250,67@900+250,69@1200+250,71@1500+250,
  72@1800+250,74@2100+250; `intro_leds=1`.
- Five `LE_Q_TOGGLE` questions:
  1. prompt `TOGGLE D DORIAN: D4-D5`, keys `0x002D5A00u`, explain `D DORIAN: D E F G A B C D.`
  2. prompt `TOGGLE E PHRYGIAN: E4-E5`, keys `0x00AD5800u`, explain `E PHRYGIAN STARTS ON E.`
  3. prompt `TOGGLE F LYDIAN: F4-F5`, keys `0x01AD5000u`, explain `F LYDIAN STARTS ON F.`
  4. prompt `TOGGLE G MIXOLYDIAN: G4-G5`, keys `0x05AD4000u`, explain `G MIXOLYDIAN STARTS ON G.`
  5. prompt `TOGGLE A AEOLIAN: A3-A4`, keys `0x00015AD0u`, explain `A AEOLIAN IS A MINOR.`

**9 `INTERVALS`** (Level 3) — ear + keyboard task
- Card 1: `LISTEN TO THE INTERVAL.`, `THEN PRESS THE SECOND NOTE.`, `USE PLAY TO HEAR IT AGAIN.`
- Card 2: `THE ROOT PLAYS FIRST.`, `THE SECOND NOTE FOLLOWS.`, `FIND IT ON THE KEYS.`
- Intro audio (fixed order P5, MIN3, P8, MAJ3, P4, roots D4/E4/F4/G4/A3): 62@0+250,69@300+250,
  64@900+250,67@1200+250, 65@1800+250,77@2100+250, 67@2700+250,71@3000+250, 57@3600+250,62@3900+250;
  `intro_leds=1`.
- Five `LE_Q_FIND` questions, prompt all `PRESS THE SECOND NOTE`, each audio pair root@0+350, second@300+350 with
  `leds=0` (ear, LEDs dark), targets/explains:
  1. audio 62→69 (P5, D4→A4), target 69, explain `D4 TO A4 IS A FIFTH.`
  2. audio 64→67 (MIN3, E4→G4), target 67, explain `E4 TO G4 IS A MINOR 3RD.`
  3. audio 65→77 (P8, F4→F5), target 77, explain `F4 TO F5 IS AN OCTAVE.`
  4. audio 67→71 (MAJ3, G4→B4), target 71, explain `G4 TO B4 IS A MAJOR 3RD.`
  5. audio 57→62 (P4, A3→D4), target 62, explain `A3 TO D4 IS A FOURTH.`

Update `apps/edufm1/tests/engine_data_check.c` to assert:
- `EDU_BOOK.n == 10`, `EDU_BOOK.nlevels == 3`; level ranges contiguous, cover 0..9, each level has 1..5 lessons;
  lesson titles <=12 (the three `INTERVALS` lessons intentionally share a title across levels).
- Every lesson has 1..4 cards, each 1..4 lines of <=28 chars; `nq` 1..5; exact expected `nq` per lesson:
  `[5,5,5,5,2,5,5,5,5,5]`; for every question prompt/explain <=28, `nopt` 2..4 for CHOICE with `answer < nopt`
  and each option <=5, `FIND` target 53..79, `BUILD` has exactly 3 pitch-class bits in `pcs` within 0xFFF,
  `TOGGLE` has nonzero `keys & ~0x07FFFFFFu == 0` and exactly 8 bits set; no options/audio assumptions where empty.
- Every non-empty audio array exists; all notes 53..79; all `start+hold <= 7000`; `naudio <= 24`; `intro_leds` and
  `leds` are 0 or 1; `LE_Q_TOGGLE` has no audio; progression lesson is `nq==2`, cards have `LE_LF_PROG`, questions
  have `LE_QF_PROG`; ear questions have `leds == 0` (at least every question with audio in lessons 3,4,5,7,8/9 as
  applicable; simplest assert `leds==0` for all questions that have audio except none have `leds=1` in v2, and
  every lesson with intro audio has `intro_leds==1`).
- Print `all edufm1 data checks passed`.

Command:
`cc -O1 -Wall -Wextra -Iapps/edufm1 -o build/host/edufm1_data_check apps/edufm1/tests/engine_data_check.c && build/host/edufm1_data_check`
`APP=edufm1 ./build.sh`

Done: `all edufm1 data checks passed`, app builds; `lesson_data.h` contains only `static const` tables.

### 3. [panel-ui] Demo key LEDs, toggle blips and toggle key input

Change `apps/edufm1/edufm1.c`:

- Demo LEDs:
  - `demo_t` gets `uint8_t leds;`; change signature to `demo_start(const le_note_t *s, uint8_t n, uint8_t leds)`.
  - `demo_cancel` clears `playing`, `n_off`, `seq`, `n`, `next`, `leds`; existing pending note-offs still sent
    through `note_emit_off`.
  - Add helper `uint32_t demo_led_bits(void)`: if `!demo.playing || !demo.leds` return 0; scan `demo.off_note[0..n_off)`
    (these are the notes currently sounding, added on note-on and removed on note-off) and set bit `note - 53` when
    53 <= note <= 79; return the 27-bit mask. (Two simultaneous same-note events still stay lit until the last off.)
  - `edu_handle_events`: every `demo_start` call becomes `demo_start(eng.audio, eng.naudio, eng.audio_leds)`.
    `eng.audio_leds` is set by the engine from `intro_leds`/question `leds`; ear audio has `leds=0`, so demo LEDs stay
    dark while ear audio still plays. `LE_EV_QUESTION_STARTED` resets wrong_shown as before.
- Toggle blips (main loop, never in ISR):
  ```c
  #define BLIP_N 4u
  #define BLIP_MS 200u
  typedef struct { uint8_t note, active; uint32_t off_ms; } blip_t;
  static blip_t blips[BLIP_N];
  ```
  Add `blip_start(note)`, `blip_stop(note)`, `blip_step()`, `blip_cancel()`, `blip_any()`:
  - `blip_start`: stop an existing active slot with same note; pick a free slot, else the active slot with the
    earliest `off_ms` (send its note-off first); send `note_emit(1<<16 | note<<8 | 100u)`, set `off_ms = fm1_ms +
    BLIP_MS`, active=1.
  - `blip_stop`: for matching active note send `note_emit_off(note)`, clear active.
  - `blip_step` every main-loop pass: for active slots with `off_ms <= fm1_ms`, `note_emit_off(note)`, clear active.
  - `blip_cancel`: stop all active slots; clear.
  - `blip_any`: returns 1 if any slot active.
  - `blip_step()` is called near `demo_step()` each loop; `blip_cancel()` is called on leaving lesson pages (`HOME` tap/hold,
    help entry, page change), on `LE_EV_QUESTION_STARTED`, and on result/idle transitions.
- Toggle key input in `app_main` panel-key handling:
  - Determine before handling whether the current page/engine state is a `LE_Q_TOGGLE` question:
    `page == PG_LESSON && eng.state == LE_ST_QUESTION && q->kind == LE_Q_TOGGLE`.
  - On a panel key down in that state: `was = (eng.key_mask >> (note - 53)) & 1u; le_key(&eng, note, 1u);
    edu_handle_events(); now = (eng.key_mask >> (note - 53)) & 1u; if (!was && now) blip_start(note); else if (was && !now) blip_stop(note);`
    Do not set `held_key[k]`, do not send a sustained note-on; the blip is the only sound.
  - On key up in toggle question: call `le_key(&eng, note, 0u)` (no-op) and do not send note-off (the blip step owns
    its note-off).
  - All other lesson/free keys keep the v1 held-key path (`held_key`, sustained note, `le_key`).
- Unified key LEDs: replace the single `for k fm1_led_key(KEY_LED(k), held_key[k] != 0)` with:
  - `demo_bits = demo_led_bits();`
  - `toggle_bits`: when page is `PG_LESSON`, state is `LE_ST_QUESTION` or `LE_ST_FEEDBACK`, and current question is
    `LE_Q_TOGGLE`, use `eng.key_mask`; else 0.
  - For each k: `on = held_key[k] != 0 || ((demo_bits|toggle_bits) >> k & 1u); fm1_led_key(KEY_LED(k), on);`.
  - Keep `BTN_PLAY` lit while `demo.playing`; OCT LEDs as before.
- Toggle screen in `lesson_pic`:
  - Treat `LE_Q_TOGGLE` like the other key questions (not a choice): draw prompt at y=6 and keyboard at y=54.
    Pass `held_bits` = `eng.key_mask` for toggle questions (instead of panel held bits); selected toggled keys are
    highlighted by `draw_keyboard`. On `LE_ST_FEEDBACK` draw `CORRECT` at y=22 and explain at y=38 (keyboard remains
    visible); on wrong `TRY AGAIN` at y=22; on question with no wrong just prompt+keyboard.
  - Redraw key: compute `show_bits = q->kind == LE_Q_TOGGLE ? eng.key_mask : held_bits;` and treat key questions
    (`q->kind != LE_Q_CHOICE`) as needing redraw when `show_bits != drawn_held`; ensure `pk` includes lesson/question/
    state/wrong/score as before.
- Quiet save condition: add `&& !blip_any()` so saves wait for blips to finish (also ensure `last_note_ms` updates
  through existing `note_emit`/`note_emit_off` paths).

Command:
`APP=edufm1 ./build.sh`
`APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/smoke.txt`

Done: build succeeds; smoke host run completes with boot screenshot; no ISR changes.

### 4. [panel-ui] Level menu, generalized status/result and progression visuals

Change `apps/edufm1/edufm1.c`:

- Level page state:
  - In `app_main`: `uint32_t level = 0, menu_sel = 0;` (menu_sel is relative to the current level page).
    Current level `const le_level_t *lv = &EDU_BOOK.levels[level];` has `lv->first`/`lv->count`; menu item count is
    `lv->count + 1` (last item is `FREE PLAY`).
  - `BTN_OCT_DOWN`/`BTN_OCT_UP` edges in `PG_MENU` (only when current page menu) change level: `BTN_OCT_DOWN` if
    `level > 0` decrements, `BTN_OCT_UP` if `level + 1 < EDU_BOOK.nlevels` increments; clamp at ends (no wrap); reset
    `menu_sel = 0`; invalidate `drawn_top`/`drawn_pic` so header and rows redraw. In `PG_FREE` keep existing octave
    shift behavior; in `PG_LESSON` these buttons do nothing.
  - Encoder `ENC_SELECT` in `PG_MENU`: wrap `menu_sel` modulo `(plv->count + 1)` with negative adjustment.
  - `BTN_SEL` in `PG_MENU`: if `menu_sel < lv->count`, start lesson `lv->first + menu_sel` and set `page =
    PG_LESSON`; else `page = PG_FREE`. On returning to menu from a lesson keep the lesson's level page active.
- Menu header/rows:
  - Replace `draw_menu_header()` with `draw_menu_header(uint32_t level, uint32_t nlevels)` drawing `EDUFM-1` left
    and `LEVEL n/3` right (built with `ui_cat`/`ui_num`, e.g. `LEVEL 1/3`).
  - `menu_ctx_t` carries current level index, `first`, `count`, `menu_sel`, `done[2]` pointer, `best[10]` pointer and
    `EDU_BOOK` lessons pointer. `menu_pic` draws `count+1` rows using the lesson table titles (no hard-coded v1
    `MENU_NAMES`): rows y = `2 + i*18`, selected filled accent with black text; label is `(i+1)` + space + lesson
    title for lessons, `(count+1) FREE PLAY` for the last row; right side for lessons: `DONE` when the lesson's done
    bit is set, else `best/nq` when `best[gi] > 0` (gi = first+i, `nq = lessons[gi].nq`); no score text for unattempted.
    Draw hint `OCT- OCT+: LEVEL` centered at y=116 in `UI_GRAY` (fits below 6 rows: last row y=92).
  - Menu redraw key: include level, menu_sel, both done bytes and all 10 best values (e.g. mix them in a small
    uint32 key loop) so any page/score change redraws.
- Lesson screen status/result/help:
  - Find lesson's level/position from `EDU_BOOK.levels`: loop levels where `lesson >= first && lesson < first+count`;
    `pos = lesson - first`, `n = count`.
  - Status line labels:
    - Menu: `LESSON MENU`.
    - Lesson: `L<level+1> <pos+1>/<n> CARD`, `L<level+1> <pos+1>/<n> Q<q+1>/<nq>`,
      `L<level+1> <pos+1>/<n> DONE` (state question/feedback uses `Q`; nq from lesson->nq). Example `L2 1/3 Q1/5`.
    - Free play: `FREE PLAY OCT n` as before.
  - Result screen in `lesson_pic`: pass `nq` and computed `pass` (or `pass_mark`) in `lesson_ctx_t`; draw
    `score/nq` (e.g. `2/2` or `4/5`), verdict `PASSED` when `score >= le_pass_mark(l)` else `KEEP PRACTISING`, hint
    `SEL: MENU` / `SEL: RETRY`. `app_main` logs `pass` with `le_pass_mark(l)` instead of `>=4`; settings update uses
    same pass mark (step 5).
  - Help: update `HELP_GLOBAL` line `OCT- OCT+  OCTAVE (FREE)` to `OCT- OCT+  LEVEL / OCTAVE`; add a line
    `TOGGLE  KEYS + SEL` in `HELP_PAGE` (keep total lines within `ui_help` limits); update help wording to mention
    level switching in menu.
- Progression visuals in `lesson_pic`:
  - Add app helpers (main loop only, no ISR):
    - `prog_fill_rows(const le_lesson_t *l, char rows[2][4][4])`: scan `l->intro_audio[0..nintro)` grouped by equal
      `start_ms` (data has 8 groups of 3 notes: P1 four then P2 four); compute each group's 12-bit pitch-class mask;
      map masks to compact labels via fixed table: C major `0x091` -> `"C"`, F major `0x221` -> `"F"`, G major
      `0x884` -> `"G"`, A minor `0x211` -> `"Am"`, else `"?"`; store into `rows[0][0..3]` (P1) and `rows[1][0..3]`
      (P2).
    - `prog_active_group(const le_note_t *seq, uint8_t n, uint32_t elapsed_ms)`: scan seq in order, increment a
      group index whenever `start_ms` changes; if `elapsed_ms` is within `[start_ms, start_ms+hold_ms)` of that group,
      return group index (0..7 for intro, 0..3 for question), else -1.
  - Compute in `app_main` for the current lesson (only when `l->flags & LE_LF_PROG` or current question has
    `LE_QF_PROG`):
    - On `LE_ST_CARD` with intro demo playing: `g = prog_active_group(l->intro_audio, l->nintro, fm1_ms - demo.t0)`;
      active row = `g/4`, active chord = `g%4` when g>=0; no row highlight.
    - On `LE_ST_QUESTION`: no active highlight and no row highlight, even while question audio plays.
    - On `LE_ST_FEEDBACK`: row highlight = `q->answer`; active chord = `g` (in that row) only if `demo.playing &&
      demo.seq == q->audio` and `g = prog_active_group(q->audio, q->naudio, fm1_ms - demo.t0) >= 0`; otherwise no active
      chord. Audio replay via `PLAY` uses the same `demo.seq/elapsed` path and advances the block again.
  - Draw `draw_prog_rows(rows, y0, hl_row, active_row, active_chord)`:
    labels `P1`/`P2` at x=8; four boxes x = 38 + i*40, width 36, height 18; box normal filled `UI_DIM` with black text,
    active chord filled `UI_ACC` with black text; highlighted row label in `UI_ACC` and a 4px `UI_ACC` bar at x=2;
    non-highlighted label `UI_TXT`. Row spacing 24 px.
  - Layout:
    - Progression cards (`l->flags & LE_LF_PROG`): draw card lines at y=2 + i*15 (so 4 lines fit), rows at y=64 and
      y=88, and keep hint `SEL: NEXT   PLAY: HEAR IT` at y=110.
    - Progression question/feedback (`q->flags & LE_QF_PROG`): prompt at y=4; rows at y=24 and y=48; `TRY AGAIN`
      at y=78 or `CORRECT` at y=78 with explain at y=96. Both rows are always visible during question and feedback;
      question has `hl_row=-1` and `active=-1`.
  - Include progression visual state in the lesson redraw key so active chord animation redraws when group changes
    (e.g. include active group / demo playing / demo.seq identity in `pk` or redraw when `demo.playing` active group
    changes).
- Update `app.json` `about` to mention three levels, ten lessons and ear training; keep identity `FM-1_998`.

Create `apps/edufm1/tests/menu.txt`:
```
100 shot menu-l1
160 btn 1
220 shot menu-l2
280 btn 1
340 shot menu-l3
400 btn 0
460 shot menu-l2-back
520 btn 0
580 shot menu-l1-back
640 end
```

Commands:
`APP=edufm1 ./build.sh`
`APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/menu.txt`
`.venv/bin/python tools/shots.py sheet build/host/edufm1-menu.png build/host/edufm1-menu-*.png`
Inspect the contact sheet: Level 1 lists 5 lessons + FREE PLAY, Level 2 lists 3 + FREE PLAY, Level 3 lists 2 + FREE
PLAY; header shows `LEVEL n/3`; screens fit 240x240.

Done: build succeeds; menu screenshots show the three level pages and `LEVEL n/3`; no lesson text overflows.

### 5. [panel-ui] Settings v2: ten lessons, pass marks, octave

Change `apps/edufm1/edufm1.c`:
- Replace the record:
  ```c
  #define EDU_SET_VERSION 2u
  typedef struct { uint8_t ver, best[10], done[2]; int8_t oct; uint8_t pad; } edu_set_t;
  _Static_assert(sizeof(edu_set_t) == 15u, "edu_set_t must be 15 bytes");
  ```
- `edu_set_done`: zero `done[0]`,`done[1]`; for `i = 0..EDU_BOOK.n-1` (10) if `best[i] >=
  le_pass_mark(&EDU_BOOK.lessons[i])`: set `done[i/8] |= 1u << (i%8)`. Add small helper `edu_set_done_bit(const
  edu_set_t *s, uint32_t i)` returning `(s->done[i>>3] >> (i&7)) & 1u`.
- `edu_set_load`: zero defaults (`ver=2`, all best 0, done bytes 0, oct 0); load into temp; accept only `ver == 2`,
  `oct` in `EDU_OCT_MIN..EDU_OCT_MAX`, and every `best[i] <= EDU_BOOK.lessons[i].nq`; on success copy temp, force
  `ver=2`, `pad=0`, recompute done. Log:
  `EDU load best b0 b1 b2 b3 b4 b5 b6 b7 b8 b9 done %02X %02X oct %d` (done[0], done[1], signed oct).
  v1 records are ignored (defaults).
- `edu_set_save`: recompute done, force ver/pad, `settings_save(s, sizeof *s)`, log:
  `EDU save best b0..b9 done %02X %02X oct %d rc %d`.
- `edu_handle_events` `LE_EV_LESSON_DONE`: compute `pass = eng.score >= le_pass_mark(&EDU_BOOK.lessons[eng.lesson])`;
  update `best[eng.lesson]` if higher; set done bit if pass (helper `edu_set_set_done(s, eng.lesson)` or recompute in
  `edu_set_done` before checking?) — update `done` bits consistently per lesson; mark `save_pending` if best or done
  changed; log `EDU lesson %u done score %u pass %u` using the generalized pass.
- Menu uses `edu_set_done_bit` and `best[gi]` as built in step 4; result uses generalized pass.
- Quiet save condition includes `!blip_any()` (from step 3). Save triggers remain only lesson done and leaving free
  play with octave dirty, never per key/knob/toggle.
- `set.done` references everywhere updated to `set.done[0..1]` / helper.

Update `apps/edufm1/tests/persist1.txt` / `persist2.txt` as needed for the 10-best log format and to verify done marks
across the level pages (at minimum completing lesson 0 in Level 1 plus one toggle lesson in Level 2 and one in Level
3, or completing a Level 2/3 lesson in each run; scripts can be extended with `btn 1` level switches and competently
timed key toggles; keep free-play octave change + HOME before end).

Commands:
`rm -f build/host/edufm1.flash`
`DINGHY_FLASH=build/host/edufm1.flash APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/persist1.txt`
`DINGHY_FLASH=build/host/edufm1.flash APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/persist2.txt`
Check the logs contain `EDU save best ...` with ten values and `done XX XX`, and run 2 `EDU load best` shows the
same saved best/done/oct.

Done: run 1 saves a 15-byte version-2 record (`rc 0`), run 2 loads it with matching best/done and oct; v1 flash data
is ignored (test by starting with no flash/defaults).

### 6. [test-writer] Host tests, check script, device plan and README

Change:
- Update/add host scripts under `apps/edufm1/tests/`:
  - `smoke.txt` unchanged but expected load line now `EDU load best 0 0 0 0 0 0 0 0 0 0 done 00 00 oct 0`.
  - `audio.txt` unchanged (free play is still `enc 0 5`, `btn 3` on Level 1); keep WAV pitch/chord/silence checks.
  - `menu.txt` from step 4 (level headers and page contents shots).
  - `lessons1.txt`, `lessons2.txt`, `lessons3.txt` walking all 10 lessons with exact v2 answers:
    - Level 1: `NOTES` (find targets), `SCALES` (toggle masks via `keys <mask>` then release `keys 0` and `btn 3`
      submit; include one wrong submit with a partial mask to check `TRY AGAIN` and kept selection, then complete;
      include one toggle-off/re-toggle for blip behavior if convenient), `INTERVALS` (find targets 67/63/72/64/65),
      `TRIADS` (choice answers + hold C major/A minor; include an extra outside key down to get `TRY AGAIN` then
      complete), `PROGRESSIONS` (two questions P1/P2, 2/2 pass; screenshots during question showing both rows static
      and during card/feedback with active block).
    - Level 2: `NOTES BY EAR` (single-note audio then find targets 67/65/73/62/69), `MINOR SCALE` (toggle masks),
      `INTERVALS` (4-option choice answers 0/1/0/1/1 with audio).
    - Level 3: `MODES` (toggle masks), `INTERVALS` (find targets 69/67/77/71/62 with ear audio; wrong key once).
    - Use existing host syntax (`enc 0 N` select menu item, `enc 2..5` knobs, `btn 0/1` OCT-/OCT+, `btn 3` SEL,
      `btn 8` HOME, `btn 12` PLAY, `keys <mask>`); switch levels with `btn 1` / `btn 0` in menu; include `PLAY`
      replay on one question and `HOME` return. Take screenshots for: menu levels, Scales toggle question/wrong/ok,
      Progressions card/question/feedback, Notes by Ear question, Minor Scale question, Intervals L1/L2/L3, Modes.
  - `free.txt` unchanged in behavior; update expected load log line in `check.py`.
  - `blips.txt` for toggle blip timing:
    ```
    100 enc 0 1
    160 btn 3
    220 btn 3
    280 btn 3
    2900 keys 0x80
    3800 keys 0
    4200 end
    ```
    This enters `SCALES`, advances its two cards to Q1, waits for the intro demo to finish, toggles C4 on at 2900
    ms and holds the key until 3800 ms. Check WAV: 2900–3150 ms has signal (peak > 1000), 3500–3900 ms is silent
    (< 100 peak, proving the 200 ms blip does not sustain while the key stays held), and 4000–4200 ms is silent.
  - `persist1.txt`/`persist2.txt` updated per step 5 (ten best values, done across both bytes, Level 2/3 DONE marks,
    octave saved and reloaded).
- Update `apps/edufm1/tests/check.py`:
  - Expected load/save log strings include 10 `best` numbers and `done %02X %02X`; update smoke/audio/lessons/free/
    persist/splash checks accordingly.
  - Run all engine checks (`engine_check`, `engine_data_check`) and host scripts `smoke`, `audio`, `menu`,
    `lessons1`, `lessons2`, `lessons3`, `free`, `blips`, `persist1`+`persist2`, `splash`.
  - Check lesson logs for each of the 10 lessons: `EDU lesson <global> done score 5 pass 1` except progression
    `EDU lesson 4 done score 2 pass 1`; wrong lines for scales/build/triads/ear/find; expected screenshots exist.
  - WAV checks: existing audio pitch/peak/silence; blips timing above; optionally check a progression demo/ear WAV is
    not clipped.
  - Keep exit 1 on any failure and print `PASS ...` lines; final line/exit 0 when all pass.
- Update `apps/edufm1/DEVICE-TEST-PLAN.md`:
  - Keep install lines and reporting note. Retain Round 1 rows 1.1–1.12 as the v1 regression section, noting rows
    whose lesson steps changed are superseded by Round 2 (or keep only the unchanged regression rows: notes, free
    play/MIDI, navigation/help, sound/build); do not alter the v1 test report file.
  - Add Round 2 rows 2.1–2.14 matching `specs/edufm1.md` acceptance criteria 1–14: boot/level pages and OCT-/OCT+
    level switch; Scales toggle + blips + wrong-keeps-selection; Triads outside-key TRY AGAIN; Progressions two
    questions/static rows/feedback highlight; demo LEDs on vs ear dark; Notes by Ear; Minor Scale; Intervals L1;
    Intervals L2; Intervals L3 ear + keyboard; Modes; status/result/pass; persistence of all levels; sound/free
    play/MIDI/navigation/internal CPU/image regression. Mention `blips` stop about 200 ms; mention LEDs follow
    demos and clear on cancel/page change; keep "untested at hand-off" note.
- Update `apps/edufm1/README.md`: three levels/ten lessons, controls table (`OCT-`/`OCT+` level pages in menu,
  octave in free play; keys + `SEL` for toggle; knob1-4 choices), build/host/check/install commands, settings v2
  note, and v1 report reference.

Commands:
`python3 apps/edufm1/tests/check.py`
`APP=edufm1 ./build.sh`

Done: `check.py` exits 0 with all checks passing; device test plan has Round 2 rows for all 14 acceptance criteria;
README commands are valid.

### 7. [rules-reviewer] Review the v2 diff

Change: run `rules-reviewer` on the diff from baseline/tag (ignore `.serena/project.yml`): fix findings.
- Verify `lesson_engine.h` has no lesson content and `lesson_data.h` has no functions/logic; verify level/lesson
  separation and fixed settings sizing.
- Verify integer-only code (no float/double, no 64-bit division), audio ISR safety (no flash/screen/platform/wait in
  `app_audio`), blips/demo/LEDs all main-loop only, flash writes only when quiet and not per key/knob/toggle/question,
  ring/volatile correctness, redraw-only-changes, licensing headers, identity placeholder `FM-1_998`.
- Verify ear questions never light key LEDs (`leds=0`), toggle selection and panel LEDs stay lit through feedback and
  clear on next question/page switch, progressions have no duplicate questions and static quiz rows, and status line
  never shows voice count/CPU.
- Re-run `APP=edufm1 ./build.sh` and `python3 apps/edufm1/tests/check.py`; run `sh tests/run_lib.sh` if any
  `firmware/lib` file changed (not expected).

Command: the product of the review fixes; `APP=edufm1 ./build.sh` and `python3 apps/edufm1/tests/check.py`.

Done: no unresolved blocking findings; both commands pass.

### 8. [build-verifier] Final v2 build and host verification

Change: none. Report exact output of:
`APP=edufm1 ./build.sh`
`python3 apps/edufm1/tests/check.py`

Done: build succeeds; package line and image size/RAM/free flash are reported; all host checks pass; status is
stated as "built, host checks pass, not run on the FM-1" with device round 2 rows ready for the user.

## Acceptance criteria -> steps -> tests

| criterion (spec) | steps | host check | device row |
| --- | --- | --- | --- |
| 1 level pages/boot/menu | 4, 6 | menu.txt + check.py | 2.1 |
| 2 Scales toggle/blips | 1, 2, 3, 6 | engine_check + lessons1 + blips | 2.2 |
| 3 Triads outside-key wrong | 1, 2, 3, 6 | engine_check + lessons1 | 2.3 |
| 4 Progressions visual/2 questions | 1, 2, 4, 6 | lessons1 logs/screens | 2.4 |
| 5 Demo key LEDs (on vs ear dark) | 3, 4, 6 | host scripts/screens + device | 2.5 |
| 6 Notes by Ear | 2, 3, 4, 6 | lessons2 + engine_data | 2.6 |
| 7 Minor Scale toggle | 2, 3, 4, 6 | lessons2 + blips | 2.7 |
| 8 Intervals Level 1 | 2, 4, 6 | lessons1 + engine_data | 2.8 |
| 9 Intervals Level 2 ear choice | 2, 3, 4, 6 | lessons2 + engine_data | 2.9 |
| 10 Intervals Level 3 ear+keyboard | 2, 3, 4, 6 | lessons3 + engine_data | 2.10 |
| 11 Modes | 2, 3, 4, 6 | lessons3 + engine_data | 2.11 |
| 12 status/result/pass mark | 1, 4, 5, 6 | engine_check + menu/lessons screens | 2.12 |
| 13 progress persists all levels | 5, 6 | persist1/persist2 + check.py | 2.13 |
| 14 sound/MIDI/free/CPU/image | 3, 5, 6, 8 | audio + blips + free + build | 2.14 |

## Future ideas (not in v2)

- Level 4 with parallel modes on C (Option B) and/or a mode-ey question type; not implemented here.
- Advanced free-play chord detection beyond major/minor triads; not part of v2.
