# EduFM-1: plan

(spec: `specs/edufm1.md`)

## Start

`tools/new_app.sh edufm1 "EduFM-1"` (from `apps/kitchensink`).

- **Keep:** the `platform.c` + `dsp.h` include pattern, `FONTS_SPLEEN`, host-mode splash gate, `ui_picture`/`ui_gesture`/`ui_pic` conventions, `DEVICE-TEST-PLAN.md` format, `APP=edufm1 sh tests/run_host.sh <script>` invocation.
- **Cut:** `fx.h`, `arpseq.h`, `patchlog.h`, `link.h`, all kitchensink parameters, FX/ARP/SAVE/preset code, and the copied `smoke.txt` contents.
- **Add:** `lesson_engine.h`, `lesson_data.h`, `tests/engine_check.c`, `tests/engine_data_check.c`, the app host scripts and `check.py`.

Every new file starts with `/* SPDX-License-Identifier: GPL-3.0-only */`.

## Parameters

No user synth parameters in v1. The voice constants and data limits are fixed and compile-time:

| constant | value | meaning |
| --- | --- | --- |
| `STORE_MAGIC` | `0x314D5545u` ("EUM1") | app's own settings magic (define before `platform.c`) |
| `NV` | `8` | voices |
| `VOICE_CUTOFF_Q8` | `105 * 256` | fixed LP cutoff (~3.7 kHz) |
| `VOICE_RESO` | `16` | fixed resonance (0..127) |
| `VOICE_ATK` | `24` | ADSR attack index (~3 ms) |
| `VOICE_DEC` | `64` | ADSR decay index (~80 ms, sustain full) |
| `VOICE_SUS` | `DSP_Q30` | full sustain |
| `VOICE_REL` | `75` | ADSR release index (~175 ms) |
| `VOICE_AMP_SHIFT` | `17` | Q30 envelope -> Q15 per-voice amp (full = 8192) |
| `VOICE_TRI_SHIFT` | `2` | triangle is `1/4` of a quarter mix, sine `3/4` |
| `EDU_OCT_MIN`, `EDU_OCT_MAX` | `-2`, `2` | free-play octave range |
| `SAVE_QUIET_MS` | `300` | wait after last note before a settings save |

Screen text limits: all lesson strings ASCII, `prompt`/`explain` and each card line at most **28** characters, option strings at most **5** characters, lesson titles at most **12** characters.

## Files

- `apps/edufm1/lesson_engine.h` — generic, content-free lesson engine (types + state machine).
- `apps/edufm1/lesson_data.h` — pure `static const` lesson tables (edufm1 content only).
- `apps/edufm1/edufm1.c` — platform include, fixed voice ISR, demo player, chord detector, screens/controls, settings.
- `apps/edufm1/app.json` — name `EDUFM1`, title `EduFM-1`, identity `FM-1_998` (placeholder), data_family `EDUFM`, colour `#FFC857`.
- `apps/edufm1/README.md` — what it is, build/host/install commands.
- `apps/edufm1/DEVICE-TEST-PLAN.md` — numbered Do/Expect rows.
- `apps/edufm1/tests/engine_check.c` — engine-on-toy-data host check (no edufm1 content).
- `apps/edufm1/tests/engine_data_check.c` — edufm1 data invariants host check.
- `apps/edufm1/tests/smoke.txt`, `lessons.txt`, `free.txt`, `audio.txt`, `persist1.txt`, `persist2.txt`, `splash.txt` — host scripts.
- `apps/edufm1/tests/check.py` — runs the host scripts, checks logs/screens/WAV, returns non-zero on failure.

No changes to `firmware/`, `firmware/lib/`, or `tests/` are planned, except the minimal `tests/host.c` change that
persists the settings sector through `DINGHY_FLASH` at `SETTINGS_AT` so settings survive a host power cycle.

## Steps

### 1. [implementer] Scaffold and minimal EduFM-1 screen

Change:
1. Run `tools/new_app.sh edufm1 "EduFM-1"`.
2. Replace `apps/edufm1/app.json` with:
   ```json
   {
     "name": "EDUFM1",
     "title": "EduFM-1",
     "identity": "FM-1_998",
     "data_family": "EDUFM",
     "colour": "#FFC857",
     "about": "Music theory and ear training for beginners: five guided lessons and a chord-detecting free-play keyboard. FM-1_998 is a placeholder until release."
   }
   ```
3. Replace `apps/edufm1/edufm1.c` with a minimal app: `<stdint.h>`, `#define FONTS_SPLEEN`, `#ifndef APP_NAME ... "EDUFM1"`, `#define STORE_MAGIC 0x314D5545u`, `#include "platform.c"`, `#include "dsp.h"`, `#include "uikit.h"`, `#include "splash.h"`; `app_audio()` writes zeros; `app_main()` runs the host-gated splash (`#ifdef DINGHY_HOST if (getenv("DINGHY_SPLASH")) #endif splash_play("EduFM-1", "learn by listening");`), fills the screen, draws `EDUFM-1` with `FONT_L`, and loops on `platform_poll()`.
4. Replace `apps/edufm1/tests/smoke.txt` with:
   ```
   100 shot boot
   200 end
   ```
5. Replace `apps/edufm1/README.md` with a short stub naming the app and the commands (`APP=edufm1 ./build.sh`, host, install).

Command:
`APP=edufm1 ./build.sh`
`APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/smoke.txt`
`DINGHY_SPLASH=1 APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/smoke.txt`

Done: build prints the `.fwsc` and image line; `build/host/edufm1-boot.png` exists and shows `EDUFM-1`; the splash run also completes without errors.

### 2. [implementer] Lesson engine header and toy-data test

Change: create `apps/edufm1/lesson_engine.h` with no platform, sound, screen or edufm1 content, and this contract:

```c
/* types (exact names) */
enum { LE_Q_CHOICE, LE_Q_FIND, LE_Q_BUILD };
enum {
    LE_EV_SHOW_CARD = 1u, LE_EV_PLAY_DEMO = 2u, LE_EV_QUESTION_STARTED = 4u,
    LE_EV_ANSWER_CORRECT = 8u, LE_EV_ANSWER_WRONG = 16u, LE_EV_LESSON_DONE = 32u
};
enum { LE_ST_IDLE, LE_ST_CARD, LE_ST_QUESTION, LE_ST_FEEDBACK, LE_ST_RESULT };

typedef struct { uint8_t note; uint16_t start_ms, hold_ms; } le_note_t;
typedef struct { const char *const *lines; uint8_t n; } le_card_t;
typedef struct {
    uint8_t kind, nopt, answer, target;
    uint16_t pcs;                        /* BUILD: 12-bit pitch-class mask */
    const char *prompt, *const *options, *explain;
    const le_note_t *audio; uint8_t naudio;   /* one le_note_t array per question audio */
} le_question_t;
typedef struct {
    const char *title;
    const le_card_t *cards; uint8_t ncards;
    const le_note_t *intro_audio; uint8_t nintro;
    const le_question_t *qs; uint8_t nq;
} le_lesson_t;
typedef struct { const le_lesson_t *lessons; uint8_t n; } le_book_t;

typedef struct {
    const le_book_t *book;
    uint8_t state, lesson, card, q, sel, first_try, last_correct, score;
    uint8_t pc_held[12];
    uint16_t pc_mask;
    uint32_t events;
    const le_note_t *audio; uint8_t naudio;
} le_ctx_t;

/* API (exact names) */
void le_init(le_ctx_t *c, const le_book_t *book);
void le_start(le_ctx_t *c, uint8_t lesson);
void le_sel(le_ctx_t *c);
void le_knob(le_ctx_t *c, uint8_t k);
void le_key(le_ctx_t *c, uint8_t note, uint8_t down);
void le_play(le_ctx_t *c);
uint32_t le_take_events(le_ctx_t *c);
```

Behaviour:
- `le_init`: zero the context, set `state = LE_ST_IDLE`, store `book`.
- `le_start(i)`: set lesson `i`, card 0, q 0, score 0, first_try 1, state `LE_ST_CARD`; queue `LE_EV_SHOW_CARD`; if `intro_audio` has notes set `audio/naudio` and queue `LE_EV_PLAY_DEMO`.
- `le_sel`:
  - `LE_ST_CARD`: next card (`LE_EV_SHOW_CARD`); after the last card enter question 0 (`LE_ST_QUESTION`, `sel = 0`, `first_try = 1`, `q = 0`, queue `LE_EV_QUESTION_STARTED`; if the question has audio queue `LE_EV_PLAY_DEMO` and set `audio/naudio`).
  - `LE_ST_QUESTION` + `LE_Q_CHOICE`: if `sel == answer`, go to `LE_ST_FEEDBACK`, `last_correct = 1`, add 1 to `score` when `first_try`, queue `LE_EV_ANSWER_CORRECT`; else `first_try = 0`, stay in `LE_ST_QUESTION`, queue `LE_EV_ANSWER_WRONG`.
  - `LE_ST_QUESTION` + `LE_Q_FIND`/`LE_Q_BUILD`: do nothing (`SEL` only confirms choices).
  - `LE_ST_FEEDBACK`: if more questions, advance `q`, enter `LE_ST_QUESTION` with `sel = 0`, `first_try = 1`, zero the held-note counts, queue `LE_EV_QUESTION_STARTED` (+ `LE_EV_PLAY_DEMO` and `audio/naudio` when that question has audio); else enter `LE_ST_RESULT`, queue `LE_EV_LESSON_DONE`.
  - `LE_ST_RESULT`: if `score >= 4`, set `state = LE_ST_IDLE`; otherwise call the reset-to-start path of `le_start` for the same lesson.
- `le_knob(c, k)`: only in `LE_ST_QUESTION` + `LE_Q_CHOICE` with `k < nopt`: set `sel = k`. No event.
- `le_key(c, note, down)`: only in `LE_ST_QUESTION` for `LE_Q_FIND`/`LE_Q_BUILD` (reset held counts when entering questions). On down, increment `pc_held[note % 12]`, rebuild `pc_mask`; on up decrement if > 0 and rebuild. `LE_Q_FIND`: on down, if `note == target` -> feedback/correct/score as a choice; otherwise if `first_try` set `first_try = 0` and queue `LE_EV_ANSWER_WRONG` once. `LE_Q_BUILD`: when the rebuilt `pc_mask == pcs` -> feedback/correct/score (no wrong event while building). In `LE_ST_FEEDBACK`/`RESULT` ignore keys.
- `le_play`: in `LE_ST_CARD` with `nintro` queue `LE_EV_PLAY_DEMO` with intro audio; in `LE_ST_QUESTION`/`LE_ST_FEEDBACK` with `naudio` queue `LE_EV_PLAY_DEMO` with the question audio.
- `le_take_events`: return `c->events`, then set it to 0.

Create `apps/edufm1/tests/engine_check.c`: a toy book with one lesson, two cards, 4 questions (choice with a wrong then right answer, find wrong then right, build partial then complete, one more choice) and no edufm1 text; assert every event, score, feedback, result pass/retry and idle transition with `CHECK` lines, ending with `all edufm1 engine checks passed`.

Command:
`mkdir -p build/host && cc -O1 -Wall -Wextra -Iapps/edufm1 -o build/host/edufm1_engine_check apps/edufm1/tests/engine_check.c && build/host/edufm1_engine_check`
`! grep -Eiq 'C4|octave|interval|triad|progression|scale|edufm' apps/edufm1/lesson_engine.h`

Done: the toy test prints `all edufm1 engine checks passed`; the grep finds no lesson content in `lesson_engine.h`.

### 3. [implementer] Lesson data tables and data check

Change: create `apps/edufm1/lesson_data.h` containing only `static const` data using the engine types, the five lessons below, `static const le_lesson_t EDU_LESSONS[5]`, and `static const le_book_t EDU_BOOK = { EDU_LESSONS, 5 };`. Note syntax `N@start+hold` = MIDI note `N` in all `le_note_t` entries; chord notes share `start`. All prompts/cards/options/explains must match these exact strings (check lengths against the limits).

**Lesson 0 — title `"NOTES"`**
- Card 1 lines: `"THE KEYBOARD HAS 27 KEYS"`, `"FROM F3 UP TO G5."`, `"7 LETTERS REPEAT: A TO G."`, `"THE NUMBER SAYS THE OCTAVE."`
- Card 2 lines: `"C4 IS MIDDLE C."`, `"PLAY: HEAR C4 E4 G4 C5."`, `"THEN FIND THE NOTES ASKED."`
- Intro audio: `60@0+300, 64@400+300, 67@800+300, 72@1200+300`.
- Questions (all `LE_Q_FIND`, no audio): `FIND C4` target 60, explain `"C4 IS MIDDLE C."`; `FIND E4` target 64, explain `"E4 IS THE E ABOVE C4."`; `FIND G4` target 67, explain `"G4 IS A FIFTH ABOVE C4."`; `FIND A4` target 69, explain `"A4 IS THE 440 HZ A."`; `FIND C5` target 72, explain `"C5 IS ONE OCTAVE ABOVE C4."`.

**Lesson 1 — title `"SCALE"`**
- Card 1 lines: `"A SEMITONE IS ONE KEY."`, `"A WHOLE STEP IS TWO KEYS."`, `"MAJOR SCALE STEPS:"`, `"2 2 1 2 2 2 1"`
- Card 2 lines: `"C MAJOR: C D E F G A B C."`, `"E-F AND B-C ARE HALF STEPS."`, `"PLAY: HEAR THE SCALE."`
- Intro audio: `60@0+250, 62@300+250, 64@600+250, 65@900+250, 67@1200+250, 69@1500+250, 71@1800+250, 72@2100+250`.
- Questions:
  1. `LE_Q_CHOICE` prompt `"WHICH PAIR IS A WHOLE STEP?"`, options `"C-D","E-F","B-C","F#-G"`, answer 0, no audio, explain `"C TO D IS TWO KEYS."`
  2. `LE_Q_FIND` prompt `"FIND D4"`, target 62, explain `"D4 IS 2 KEYS ABOVE C4."`
  3. `LE_Q_CHOICE` prompt `"C D E _ : WHAT COMES NEXT?"`, options `"F","F#","G","E"`, answer 0, no audio, explain `"C MAJOR USES F NATURAL."`
  4. `LE_Q_FIND` prompt `"FIND F4"`, target 65, explain `"F4 IS A HALF STEP ABOVE E4."`
  5. `LE_Q_FIND` prompt `"FIND C5"`, target 72, explain `"C5 COMPLETES THE SCALE."`

**Lesson 2 — title `"INTERVALS"`**
- Card 1 lines: `"AN INTERVAL IS THE DISTANCE"`, `"BETWEEN TWO NOTES."`, `"COUNT THE STEPS, OR HEAR IT."`
- Card 2 lines: `"P8 = TWELVE SEMITONES."`, `"P5 = SEVEN.  P4 = FIVE."`, `"MAJ3 = FOUR.  MIN3 = THREE."`, `"PLAY: HEAR EACH ONE."`
- Intro audio: `60@0+250, 72@300+250, 60@900+250, 67@1200+250, 60@1800+250, 65@2100+250, 60@2700+250, 64@3000+250, 60@3600+250, 63@3900+250`.
- Questions (all `LE_Q_CHOICE`, prompt `"WHICH INTERVAL?"`, audio is a pair `60@0+350, <second>@300+350`):
  1. options `"P8","P5","P4","MAJ3"`, answer 0, second `72`, explain `"C4 TO C5 IS AN OCTAVE."`
  2. options `"P4","P5","P8","MAJ3"`, answer 1, second `67`, explain `"C4 TO G4 IS A FIFTH."`
  3. options `"MAJ3","MIN3","P4","P5"`, answer 2, second `65`, explain `"C4 TO F4 IS A FOURTH."`
  4. options `"MIN3","MAJ3","P4","P5"`, answer 1, second `64`, explain `"C4 TO E4 IS A MAJOR 3RD."`
  5. options `"MAJ3","P4","MIN3","P5"`, answer 2, second `63`, explain `"C4 TO Eb4 IS A MINOR 3RD."`

**Lesson 3 — title `"TRIADS"`**
- Card 1 lines: `"A TRIAD IS THREE NOTES:"`, `"ROOT, THIRD, AND FIFTH."`, `"C E G IS C MAJOR."`, `"A C E IS A MINOR."`
- Card 2 lines: `"MAJOR HAS A MAJOR THIRD (4)."`, `"MINOR HAS A MINOR THIRD (3)."`, `"PLAY: HEAR BOTH."`
- Intro audio: `60@0+500, 64@0+500, 67@0+500, 57@900+500, 60@900+500, 64@900+500`.
- Questions:
  1. `LE_Q_CHOICE` prompt `"MAJOR OR MINOR?"`, options `"MAJOR","MINOR"`, answer 0, audio `60@0+600, 64@0+600, 67@0+600`, explain `"C E G IS C MAJOR."`
  2. `LE_Q_CHOICE` prompt `"MAJOR OR MINOR?"`, options `"MAJOR","MINOR"`, answer 1, audio `57@0+600, 60@0+600, 64@0+600`, explain `"A C E IS A MINOR."`
  3. `LE_Q_CHOICE` prompt `"MAJOR OR MINOR?"`, options `"MAJOR","MINOR"`, answer 1, audio `64@0+600, 67@0+600, 71@0+600`, explain `"E G B IS E MINOR."`
  4. `LE_Q_BUILD` prompt `"HOLD C MAJOR: C E G"`, `pcs = 0x091` (C, E, G), no audio, explain `"C E G IS C MAJOR."`
  5. `LE_Q_BUILD` prompt `"HOLD A MINOR: A C E"`, `pcs = 0x211` (A, C, E), no audio, explain `"A C E IS A MINOR."`

**Lesson 4 — title `"PROGRESSIONS"`**
- Card 1 lines: `"CHORDS IN A LOOP MAKE A"`, `"PROGRESSION."`, `"IN C MAJOR:"`, `"I=C  IV=F  V=G  vi=Am"`
- Card 2 lines: `"P1 = I-IV-V-I  (C F G C)"`, `"P2 = I-V-vi-IV  (C G Am F)"`, `"PLAY: HEAR EACH ONE."`
- Chord note sets: C = `60,64,67`; F = `65,69,72`; G = `67,71,74`; Am = `57,60,64` (each chord held 450 ms, starts 600 ms apart; progression notes share each chord's start).
- Intro audio: P1 `C@0, F@600, G@1200, C@1800` (12 notes), then P2 `C@2800, G@3400, Am@4000, F@4600` (12 notes; `naudio = 24`).
- Questions (all `LE_Q_CHOICE`, prompt `"WHICH PROGRESSION?"`, options `"P1","P2"`, audio = one progression at chord starts `0, 600, 1200, 1800`, hold 450):
  1. P1 `C F G C`, answer 0, explain `"P1: I-IV-V-I."`
  2. P2 `C G Am F`, answer 1, explain `"P2: I-V-vi-IV."`
  3. P1, answer 0, explain `"P1: I-IV-V-I."`
  4. P2, answer 1, explain `"P2: I-V-vi-IV."`
  5. P1, answer 0, explain `"P1: I-IV-V-I."`

Create `apps/edufm1/tests/engine_data_check.c`: include `lesson_engine.h` and `lesson_data.h`; assert `EDU_BOOK.n == 5`, every lesson title <=12 and 1..4 cards with 1..4 lines each and every line <=28, every lesson has 5 questions, every question has prompt/explain <=28 and option count `nopt` in 2..4 for CHOICE with `answer < nopt` and each option <=5, `FIND` targets 53..79, `BUILD` has exactly 3 pitch-class bits in `pcs` and `pcs & ~0xFFF == 0`, all audio notes 53..79 and `start+hold` <= 7000, `naudio` <= 24, and every audio array present when `naudio > 0`. Print `all edufm1 data checks passed`.

Command:
`cc -O1 -Wall -Wextra -Iapps/edufm1 -o build/host/edufm1_data_check apps/edufm1/tests/engine_data_check.c && build/host/edufm1_data_check`

Done: `all edufm1 data checks passed`; `lesson_data.h` contains no functions, only `static const` tables.

### 4. [synth-dsp] Fixed voice, audio ISR and demo scheduler

Change in `apps/edufm1/edufm1.c`:
- Voice struct: `typedef struct { uint32_t ph1, ph2, age; dsp_env_t env; dsp_svf_t f; uint8_t note, gate; } voice_t;`, `static voice_t vx[NV];`, `static uint32_t ages;`, `static dsp_ring_t ev;`.
- Event format matches kitchensink: `on << 16 | note << 8 | velocity`; note-off is `note << 8`.
- `app_audio`: `DSP_CPU_BEGIN/END(t0, dsp_cpu_now, dsp_cpu_max)` around the block (internal measurement only; no voice count or CPU is sent to the screen); drain `ev` with `note_on`/`note_off` using `dsp_voice_pick`; for each non-idle voice run the `DSP_CR = 32` loop: `dsp_env_step(&env, VOICE_ATK, VOICE_DEC, VOICE_SUS, VOICE_REL, 0)`, `dsp_svf_set(&c, VOICE_CUTOFF_Q8, VOICE_RESO, DSP_LP)`, per sample `osc = (3 * dsp_sine(ph1) + dsp_lfo(DSP_LFO_TRI, ph2, &sh)) >> 2`, `amp = env.lvl >> VOICE_AMP_SHIFT`, sample `= (osc * amp) >> 15`, phase increments `dsp_note_inc(note)` (use `ph1` and `ph2` equal phase), filter per voice `dsp_svf_run`; sum all voices into a mono sample, `dsp_softclip(sum)`, write the same to L and R (`out[2*i] = out[2*i+1] = ...`). No flash/screen/platform calls in the ISR. `DSP_LFO_TRI` needs a local `int32_t sh = 0` (unused for TRI).
- Demo scheduler (main loop helpers, not ISR):
  ```c
  typedef struct { const le_note_t *seq; uint8_t n, next, playing; uint32_t t0; uint16_t off_ms[24]; uint8_t off_note[24], n_off; } demo_t;
  ```
  `demo_start(const le_note_t *s, uint8_t n)` cancels any active demo (sends note-offs for `off_note[0..n_off)`), resets tracking, sets `t0 = fm1_ms`, `playing = n > 0`; `demo_cancel()` sends all pending note-offs; `demo_step()` runs every main-loop pass: for notes whose `start_ms <= fm1_ms - t0` send note-on via `dsp_ring_put` and add to pending offs (note on `start_ms + hold_ms`); send note-off when its off time is reached; when all notes have been started and all offs sent, set `playing = 0`. Use velocity `100`. Never keep more than 24 pending notes; data limit above guarantees this.
- Panel keys in the main loop (for now, prefixed minimal): `base = 53` in lessons or `53 + 12 * oct` in free play; bit k of `fm1_in.notes` is MIDI `base + k`; on down `dsp_ring_put(1u<<16 | note<<8 | 100)`, on up `dsp_ring_put(note<<8)`.

Command:
create `apps/edufm1/tests/audio.txt` (enter `FREE PLAY` first; keys on the menu are silent):
```
1 enc 0 5
2 btn 3
100 keys 0x10000
700 keys 0
1100 keys 0x4880
1800 keys 0
2500 end
```
run `APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/audio.txt`, then a short Python check (in the command) on `build/host/edufm1.wav`: the 0.1..0.6 s segment has 440 Hz ±1 % zero-crossing rate, the 1.1..1.7 s chord peak is <= 32767 and > 5000, and the 2.0..2.5 s segment is silent (< 100 peak).

Done: WAV checks pass; the build prints no new warnings; `DINGHY_PERF=1 APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/audio.txt` prints an instructions/sample line.

### 5. [panel-ui] Menu, lesson flow, screens and controls

Change in `apps/edufm1/edufm1.c`:
- Include `lesson_engine.h` then `lesson_data.h`. Keep `le_ctx_t eng;` and `le_init(&eng, &EDU_BOOK);`.
- App modes: `enum { PG_MENU, PG_LESSON, PG_FREE, PG_HELP };` and menu selection `menu_sel` 0..5 (0..4 lessons, 5 `FREE PLAY`); default 0.
- Controls (use `fm1_input_edges(&rel)` edges `b`, `fm1_in.buttons`, `fm1_ms`, `ui_gesture` with 700 ms for HOME):
  - `HOME` tap: if in `PG_HELP` return to previous page; else go to `PG_MENU` (later step 7 saves octave here). `HOME` hold: remember return mode, go to `PG_HELP`.
  - `ENC_SELECT` (`fm1_enc_take(ENC_SELECT)`): in `PG_MENU`, `menu_sel = (menu_sel + e) mod 6`.
  - `BTN_SEL` edge: in `PG_MENU`, if `menu_sel < 5` start lesson `le_start(&eng, menu_sel)`, mode `PG_LESSON`; if `menu_sel == 5` mode `PG_FREE`. In `PG_LESSON` while the engine state is `LE_ST_CARD`/`LE_ST_QUESTION`/`LE_ST_FEEDBACK`/`LE_ST_RESULT`, call `le_sel(&eng)`; if the state becomes `LE_ST_IDLE` after a pass, go to `PG_MENU`. In `PG_HELP` return.
  - `ENC_KNOB1..4` (`fm1_enc_take(ENC_KNOB1 + k)` when nonzero): in `PG_LESSON` `LE_ST_QUESTION` call `le_knob(&eng, k)`.
  - `BTN_PLAY` edge: in `PG_LESSON` call `le_play(&eng)`.
  - Note keys: maintain `uint8_t held_key[27]`, `prev_keys`; base 53 in lessons; on down/up send ring events (as step 4); in `PG_LESSON` call `le_key(&eng, note, 1/0)`; send KEY_LED(k) lit for held keys.
- Event handling: after any engine call, `uint32_t e = le_take_events(&eng);`:
  - `LE_EV_PLAY_DEMO`: `demo_start(eng.audio, eng.naudio)`.
  - `LE_EV_LESSON_DONE`: update score in memory (`best[lesson]`, `done`), set `save_pending` (step 7), and `printf` log line.
  - `LE_EV_QUESTION_STARTED`: `demo_start` only if that event also had `LE_EV_PLAY_DEMO` (the engine sets `audio`); print `EDU lesson %u q %u started` (1-based lesson/q in log is okay; fix exact: `EDU lesson %u q %u started` with 0-based indices `eng.lesson`, `eng.q`).
  - `LE_EV_ANSWER_CORRECT`: `printf("EDU lesson %u q %u correct score %u\n", eng.lesson, eng.q, eng.score);`
  - `LE_EV_ANSWER_WRONG`: set `wrong_shown = 1`; `printf("EDU lesson %u q %u wrong\n", eng.lesson, eng.q);` (cleared on `LE_EV_ANSWER_CORRECT` or `LE_EV_QUESTION_STARTED`).
  - `LE_EV_LESSON_DONE`: `printf("EDU lesson %u done score %u pass %u\n", eng.lesson, eng.score, eng.score >= 4);`
- Screen helpers (honor `uikit.h` layout; redraw only when a draw key changes; clear full screen on page change):
  - `PG_MENU`: top band y0..35 custom draw header `EDUFM-1` + `THEORY & EAR`; body `ui_pic(UI_Y_BODY, UI_BODY_H, menu_pic, &ctx)` drawing 6 rows from `menu_sel`: rows 0..4 `1 NOTES`, `2 SCALE`, `3 INTERVALS`, `4 TRIADS`, `5 PROGRESSIONS`, row 5 `6 FREE PLAY`; selected row highlighted with `UI_ACC` background; right side shows `DONE` or `best/5` for completed/attempted lessons; status `"LESSON MENU"`; title `"EDUFM-1"`.
  - `PG_LESSON`, `LE_ST_CARD`: title = lesson title; body `ui_pic` draws the card's lines left-aligned starting y=UI_Y_BODY+8 with 20 px line spacing, plus bottom hint `"SEL: NEXT   PLAY: HEAR IT"` (<=28 chars? `"SEL: NEXT  PLAY: HEAR IT"` 25); status `"LESSON n/5 CARD"` (n 1-based); title `lesson->title`.
  - `PG_LESSON`, `LE_ST_QUESTION`/`LE_ST_FEEDBACK`: top row: for `LE_Q_CHOICE`, draw `nopt` knob columns with `ui_knob(k, "ABCD"+k, q->options[k], 256, k == eng.sel ? UI_K_TOUCHED : 0)` and blank the unused columns (`ui_knob(k, "", "", 0, 0)`); for FIND/BUILD leave the top row empty (black). Body `ui_pic` draws the prompt centered at y=UI_Y_BODY+8 for choice, or +6 for FIND/BUILD; for FIND/BUILD draws the 27-key keyboard from step 6 geometry at `UI_Y_BODY+54` (white keys end at the body bottom), highlight `held_key` bits; in `LE_ST_FEEDBACK` draw `CORRECT` in `UI_ACC` and `q->explain` below in `UI_TXT` (at relative y 22 and 38 for key questions); while `LE_ST_QUESTION` with `wrong_shown` draw `TRY AGAIN` in `UI_WARN` at the same position (the learner can retry the question). Status `"LESSON n/5 Qk/5"` (1-based; 15 chars fits the status line); title = lesson title.
  - `PG_LESSON`, `LE_ST_RESULT`: body draws score `3/5`, `PASSED` or `KEEP PRACTISING`, and hint `SEL: MENU` (passed) or `SEL: RETRY` (failed); status `"LESSON n/5 DONE"`; title = lesson title.
  - Status: draw a left-only 14 px strip at y `UI_Y_LINEA` with `left` at x 4 in `FONT_S`/`UI_ACC`, redrawn only when the label changes; do not use `ui_status` or show a voice count/CPU meter. `ui_title` every change with `lesson->title`/`"EDUFM-1"` and no flash.
  - LEDs: panel key `KEY_LED(k)` lit while held; `BTN_PLAY` lit while `demo.playing`; OCT LEDs only in free play later.
- `HOST_PARAM` not needed; all host tests drive real keys/knobs/buttons.

Create host scripts `apps/edufm1/tests/lessons.txt` walking all five lessons using the exact answers from step 3 (choice: `enc 2+k 1` then `btn 3`; find: `keys <mask>` then `keys 0`; build: `keys <mask>` then `keys 0`; `btn 3` advances cards/feedback/result; `enc 0 N` selects lesson; `btn 3` enters; include `shot` names `menu`, `l1-card`, `l1-q`, `l1-ok`, `l1-done`, `l3-q`, `l4-build`, `l5-q`, plus one wrong choice and one wrong key to test `TRY AGAIN`; finish by returning HOME to menu).

Commands:
`APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/lessons.txt`
`.venv/bin/python tools/shots.py sheet build/host/edufm1-lessons.png build/host/edufm1-*.png`
Then inspect the sheet.

Done: the log has `EDU lesson 0 done score 5 pass 1` through `EDU lesson 4 done score 5 pass 1`, a `wrong` line for the wrong answers, all expected screenshots exist, and the contact sheet shows every screen readable on 240x240.

### 6. [panel-ui] Free play: keyboard, note names, chord detector and MIDI

Change in `apps/edufm1/edufm1.c`:
- `oct` `int8_t` default 0, range `EDU_OCT_MIN..EDU_OCT_MAX`; in `PG_FREE`, `BTN_OCT_DOWN`/`BTN_OCT_UP` edges change `oct`, cancel held notes (send note-offs, clear `held_key`/`ext_held`), mark `oct_dirty = 1`; set OCT LEDs lit when `oct < 0` / `oct > 0`.
- In `PG_FREE`, notes come from panel keys (`base = 53 + 12*oct`) and `midi_get(&st, &d1, &d2)`: `(st & 0xF0) == 0x90 && d2` is note-on with velocity `d2`, `(st & 0xF0) == 0x80` or `0x90` with `d2 == 0` is note-off; maintain `uint8_t ext_held[128]` and send ring events (`1<<16 | note<<8 | vel`; off `note<<8`). In `PG_LESSON`/other modes ignore MIDI notes (do not send ring, do not call `le_key`). Use `st` channel low nibble ignored.
- Track `uint8_t held_note[128]` (set on any down from keys or MIDI, cleared on up/off; clear when leaving `PG_FREE` with note-offs).
- Free-play screen:
  - Top band y0..35 custom draw (no knob row): detect chord, draw `C MAJOR` / `A MINOR` centered with `FONT_L`, colour `UI_ACC` when found else `UI_DIM`, `"---"` when none.
  - Body `ui_pic(UI_Y_BODY, UI_BODY_H, free_pic, &ctx)`: line of held note names at y `UI_Y_BODY + 4` (`FONT_S`, built ascending from MIDI 0..127, cap 28 chars; `"PLAY THE KEYS"` when none), then the 27-key keyboard at `y = UI_Y_BODY + 36`, highlight each key whose mapped MIDI note is in `held_note` with `UI_ACC` (white key `UI_TXT`, black key `UI_DIM`).
  - Status shows the octave (`"FREE PLAY OCT d"`, d signed `-2..2`; omit the space before a negative digit to stay in 15 chars); title `"FREE PLAY"`.
- Keyboard geometry (used by both lesson and free-play pictures), exact arrays:
  ```c
  static const uint8_t KEY_X[27] = {8,17,22,31,36,45,50,64,73,78,87,92,106,115,120,129,134,143,148,162,171,176,185,190,204,213,218};
  static const uint8_t KEY_BLACK[27] = {0,1,0,1,0,1,0,0,1,0,1,0,0,1,0,1,0,1,0,0,1,0,1,0,0,1,0};
  ```
  White keys: `w=14, h=80` at `KEY_X[k]`; black keys: `w=10, h=52` at `KEY_X[k]`; draw all white keys first, then all black keys; `y` is the keyboard top; held keys are filled `UI_ACC`. Key `k` is MIDI `53 + 12*oct + k`, bit `k` corresponds to panel key `k`.
- Chord detector (app-side helper, not lesson engine): build 12-bit pitch-class mask from `held_note[]`; if it has exactly 3 bits, test for each root `r = 0..11`: major mask `1<<r | 1<<((r+4)%12) | 1<<((r+7)%12)`, minor mask `1<<r | 1<<((r+3)%12) | 1<<((r+7)%12)`; on a match format `PC_NAME[r] + " MAJOR"` / `" MINOR"` with `PC_NAME[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}`; else `"---"`. Duplicate octaves collapse naturally in the pitch-class mask.
- Print logs on change (for host checks): when chord result changes `printf("EDU free chord %s\n", chord_text);`; when the held note set changes `printf("EDU free notes %s chord %s\n", notes_text, chord_text);` (use `"---"` no notes text when none).
- On leaving `PG_FREE` (HOME tap or entering help), send note-offs for all held notes, clear held state, cancel demo.

Create `apps/edufm1/tests/free.txt`: menu select lesson 5 then `FREE PLAY` (`enc 0 5`, `btn 3`); hold C major keys `0x4880` (C4/E4/G4) shot `c-major`; release; hold A minor `0x890` (A3/C4/E4) shot `a-minor`; release; hold C major inversion `0x84800` (E4/G4/C5, keys 11/14/19) shot `c-major-inv`; release; hold C4 alone `0x80` shot `single`; release; hold C4/C#4/D4 `0x380` shot `no-chord`; release; MIDI note-on `midi 0x90 60 100` then `midi 0x80 60 0` (log `chord C MAJOR`? hold E4/G4 keys together with MIDI C4 to test combined sources if convenient); `btn 1` (OCT+) shot `oct-up`; `btn 8` HOME; end.

Command:
`APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/free.txt`
`.venv/bin/python tools/shots.py sheet build/host/edufm1-free.png build/host/edufm1-*.png`

Done: log contains `EDU free chord C MAJOR`, `A MINOR`, a second `C MAJOR` for the inversion, `EDU free chord ---` for single and no-chord cases, and a note from MIDI; screenshots show the chord text, note names and lit keys; contact sheet inspected.

### 7. [panel-ui] Settings: progress and octave survive power-off

Change in `apps/edufm1/edufm1.c`:
- Define:
  ```c
  #define EDU_SET_VERSION 1u
  typedef struct { uint8_t ver, best[5], done; int8_t oct; uint8_t pad; } edu_set_t;
  ```
  (write/read the struct zero-initialised; 9 bytes).
- `edu_set_load(edu_set_t *s)`: zero, set `ver = EDU_SET_VERSION`, `settings_load((uint8_t *)s, sizeof *s)` into a temporary first (copy only on success), accept only `ver == EDU_SET_VERSION`, `oct` in `-2..2`, every `best[i] <= 5`; recompute `done` from `best[i] >= 4`; on failure keep defaults (`best` 0, `done` 0, `oct` 0). `printf("EDU load best %u %u %u %u %u done %02X oct %d\n", ...)` after load.
- `edu_set_save(edu_set_t *s)`: set `s->done` from best, call `settings_save(s, sizeof *s)`, `printf("EDU save best ... oct ... rc %d\n", rc)` (only log on success/failure); call from main loop only when quiet.
- Save triggers: on `LE_EV_LESSON_DONE`, update `best[eng.lesson]` if `eng.score` higher, set `done` bit if `eng.score >= 4`, set `save_pending = 1` if anything changed. On leaving `PG_FREE` with `oct_dirty`, store `set.oct = oct`, set `save_pending = 1`. Do not save per key/knob/question.
- Quiet save rule: main loop runs a pending save only when `!demo.playing && demo.n_off == 0 && no panel/ext key held && fm1_ms - last_note_ms >= SAVE_QUIET_MS`; update `last_note_ms` whenever a note-on/off is sent by demo or keys; after saving clear `save_pending` and `oct_dirty`. If save fails set `ui_msg(&msg, "SAVE FAILED", fm1_ms, 900)`.
- On boot after `edu_set_load`, set `oct = set.oct`, and menu completion marks use `set.best[]`.

Create `apps/edufm1/tests/persist1.txt` and `persist2.txt`: run 1 completes lesson 0 correctly (wait 600 ms after result for quiet save), enters free play, OCT+ once, HOME, end; run 2 just enters menu and ends (shot `menu-loaded`), then free play to check `oct 1`? `persist2.txt` can start, shot `menu-loaded`, enter free play, end.

Commands:
`rm -f build/host/edufm1.flash`
`DINGHY_FLASH=build/host/edufm1.flash APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/persist1.txt`
`DINGHY_FLASH=build/host/edufm1.flash APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/persist2.txt`

Done: run 1 logs `EDU save best 5 0 0 0 0 ... oct 1 rc 0`; run 2 logs `EDU load best 5 0 0 0 0 done 01 oct 1`; `build/host/edufm1-menu-loaded.png` shows lesson 1 marked done and free-play status shows OCT 1.

### 8. [panel-ui] Help pages, LEDs, splash, polish

Change in `apps/edufm1/edufm1.c`:
- Help: hold HOME (`ui_gesture` 700 ms) enters `PG_HELP`; tap HOME in help returns to the previous mode. Two 14-line arrays:
  - `HELP_GLOBAL`: title `"EDUFM-1  HELP"`; `"HOME  MENU"`, `"  HOLD: THIS HELP"`, `"SEL  SELECT / CONFIRM"`, `"KNOB1-4  ANSWER A-D"`, `"PLAY  REPLAY SOUND"`, `"OCT- OCT+  OCTAVE (FREE)"`, `"KEYS  PLAY / FIND A NOTE"`, `"SELECT KNOB  MOVE IN MENU"`, blank, `"ALL SOUND IS ONE VOICE"`, `" LEARN BY LISTENING"`.
  - `HELP_PAGE` for lessons: `"EDUFM-1  LESSON HELP"`, `"SEL  NEXT / CONFIRM"`, `"CHOICE  KNOB1-4 + SEL"`, `"FIND  PRESS THE KEY"`, `"BUILD  HOLD THE NOTES"`, `"PLAY  REPLAY SOUND"`, `"HOME  MENU"`, `"  HOLD HOME: THIS HELP"`.
  - `HELP_FREE`: `"EDUFM-1  FREE PLAY"`, `"KEYS  PLAY NOTES"`, `"CHORD  MAJOR OR MINOR TRIAD"`, `"OCT- OCT+  SHIFT OCTAVE"`, `"MIDI IN  PLAYS NOTES"`, `"HOME  MENU"`, `"  HOLD HOME: THIS HELP"`.
  Show `HELP_GLOBAL` first then page help? Use one gesture level: on hold HOME show `HELP_GLOBAL`; pressing `SEL` toggles to page help (`HELP_PAGE`/`HELP_FREE`) and back; tap HOME returns to previous page. (Keep it simple and tested.)
- Splash: ensure only runs at boot (`app_main` start, host-gated by `DINGHY_SPLASH`), name `"EduFM-1"`, tagline `"learn by listening"`.
- LEDs: panel keys lit while held; `BTN_PLAY` lit while demo playing; `BTN_OCT_DOWN`/`BTN_OCT_UP` reflect `oct < 0`/`oct > 0` in free play (both off elsewhere).
- Status/title: redraw the left-only status strip only when its label changes; redraw title only when changed; redraw knobs/cards/body only when the relevant state key changes (`ui_pic` draw keys include selected option, question, feedback state, chord/note hash).
- Add `apps/edufm1/tests/splash.txt`: `1800 shot splash`, `3500 shot after-splash`, `3600 end`; run with `DINGHY_SPLASH=1` and inspect.

Command:
`APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/lessons.txt`
`DINGHY_SPLASH=1 APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/splash.txt`
`.venv/bin/python tools/shots.py sheet build/host/edufm1-all.png build/host/edufm1-*.png`

Done: help pages shown and readable; hold HOME works; splash screenshots show animation and then the menu; no redraw flicker; contact sheet inspected.

### 9. [test-writer] Final host tests, check script and device test plan

Change:
- Add `apps/edufm1/tests/check.py` (stdlib only, Python 3): remove `build/host/edufm1.flash`, run in order via `subprocess.run(["sh", "tests/run_host.sh", script], env=...)` with `APP=edufm1` and for persistence `DINGHY_FLASH=build/host/edufm1.flash`: `engine_check` compile+run, `engine_data_check` compile+run, `smoke.txt`, `audio.txt` (WAV pitch/peak/silence checks using `wave`/`struct`), `lessons.txt` (all five `done score 5 pass 1` lines, `wrong` lines, key screenshots exist), `free.txt` (chord log lines and shots), `persist1.txt` + `persist2.txt` (save/load log lines), `splash.txt` with `DINGHY_SPLASH=1` (shots exist). Print `PASS ...` per check and exit 1 on any failure.
- Ensure the host scripts cover: all 5 lessons with one wrong choice and one wrong key; `PLAY` replay (press 12 during a question); `HOME` from a lesson and from free play; OCT shift/stop note-offs; MIDI note in free play and ignored in lesson; build chord partial/full; chord inversions and unrecognised sets.
- Replace `apps/edufm1/DEVICE-TEST-PLAN.md` with rows 1.1–1.12 matching the spec's acceptance criteria 1–12 (numbered Do/Expect table, install line `APP=edufm1 ./build.sh`, `tools/install_fw.sh build/edufm1.fwsc`, rows covering boot/menu, all five lessons, pass/retry, progress survives power-off, free-play chord display including inversion/MIDI/OCT, navigation/help, sound/internal CPU/image size; note untested rows).
- Update `apps/edufm1/README.md` with what it is, controls table summary, build/host test commands, and `tools/install_fw.sh build/edufm1.fwsc`.

Command:
`python3 apps/edufm1/tests/check.py`
`APP=edufm1 ./build.sh`

Done: `check.py` exits 0 with all checks passing; device test plan has all rows mapped; README commands are valid.

### 10. [rules-reviewer] Review the whole diff

Change: run `rules-reviewer` on the diff from the spec commit; fix findings:
- verify `lesson_engine.h` has no edufm1 lesson content and `lesson_data.h` has no functions/logic;
- verify integer-only code (no float/double, no 64-bit division), ISR safety (no flash/screen/wait in `app_audio`), flash saves only when quiet and not per key/knob, volatile/ring correctness, redraw-only-changes, licensing headers and identity placeholder;
- re-run `APP=edufm1 ./build.sh`, `python3 apps/edufm1/tests/check.py`, `sh tests/run_lib.sh` if any firmware/lib file changed.

Command: the product of the review fixes; `APP=edufm1 ./build.sh` and `python3 apps/edufm1/tests/check.py`.

Done: no unresolved blocking findings; both commands pass.

### 11. [build-verifier] Final build and host verification

Change: none. Report the exact output of:
`APP=edufm1 ./build.sh`
`python3 apps/edufm1/tests/check.py`

Done: build succeeds; package line and image size/free flash are reported; all host checks pass; status is stated as "built, host checks pass, not run on the FM-1".

## Acceptance criteria -> steps -> tests

| criterion (spec) | steps | host check | device row |
| --- | --- | --- | --- |
| 1 boot/splash/menu | 1, 5, 8 | smoke, splash, menu shot | 1.1 |
| 2 lesson 1 notes/octaves | 5 | lessons log + shots | 1.2 |
| 3 lesson 2 scale | 5 | lessons log + shots | 1.3 |
| 4 lesson 3 intervals | 5 | lessons log + shots | 1.4 |
| 5 lesson 4 triads | 5, 6 | lessons/free logs + shots | 1.5 |
| 6 lesson 5 progressions | 5 | lessons log + shots | 1.6 |
| 7 pass/retry | 2, 5 | engine_check + lessons | 1.7 |
| 8 progress/octave persist | 7 | persist1/persist2 logs | 1.8 |
| 9 free play keyboard/chords | 6 | free log + shots | 1.9 |
| 10 MIDI in free play | 6 | free log | 1.10 |
| 11 navigation/help/unused controls | 5, 8 | lessons/free logs + shots | 1.11 |
| 12 sound/internal CPU/image | 4, 10, 11 | audio WAV check + build output | 1.12 |

## Future improvements (post-v1, not part of the current steps)

- **Advanced chord detection in free play:** extend `chord_name()` beyond major/minor triads with pitch-class masks for
  diminished (`0,3,6`), augmented (`0,4,8`), sus2 (`0,2,7`), sus4 (`0,5,7`) and optionally four-note chords such as
  maj7, m7, 7, m7b5, dim7, 6 and add9.
- Resolve ambiguous pitch-class sets with a clear priority or lowest-held-note root hint: `C6` vs `Am7`, `Csus2` vs
  `Gsus4`, and symmetric augmented/diminished chords.
- Keep this out of the v1 spec's major/minor-only acceptance criteria; update the free-play screen, logs, host scripts
  and device test plan when it is scheduled.
