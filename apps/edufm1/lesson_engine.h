/* SPDX-License-Identifier: GPL-3.0-only */
/* lesson_engine.h: a generic, content-free guided-lesson state machine. It holds no lesson text, notes or answers;
 * the content lives in the lesson tables passed through le_book_t. Pure C, no platform, sound or screen calls.
 *
 *   init -> start(lesson) -> cards -> questions -> feedback -> result (pass -> idle, fail -> restart)
 *   le_sel advances / confirms; le_knob picks a choice; le_key answers key questions; le_play re-emits audio;
 *   le_take_events returns and clears the event bits the caller turns into sound, screen and saved progress. */
#pragma once
#include <stdint.h>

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
    uint16_t pcs;                        /* LE_Q_BUILD: 12-bit pitch-class mask */
    const char *prompt, *const *options, *explain;
    const le_note_t *audio; uint8_t naudio;   /* one le_note_t array per question sound */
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

static inline void le_zero(le_ctx_t *c)
{
    uint8_t *p = (uint8_t *)c;
    uint32_t i;
    for (i = 0; i < sizeof *c; i++) p[i] = 0;
}

static inline void le_clear_held(le_ctx_t *c)
{
    uint8_t i;
    for (i = 0; i < 12u; i++) c->pc_held[i] = 0;
    c->pc_mask = 0;
}

static inline void le_rebuild_mask(le_ctx_t *c)
{
    uint8_t i;
    uint16_t m = 0;
    for (i = 0; i < 12u; i++) if (c->pc_held[i]) m |= (uint16_t)(1u << i);
    c->pc_mask = m;
}

/* put the context at the start of a lesson and return the events that begin it */
static inline uint32_t le_enter(le_ctx_t *c, uint8_t lesson)
{
    const le_lesson_t *l = &c->book->lessons[lesson];
    uint32_t e = LE_EV_SHOW_CARD;
    c->lesson = lesson;
    c->card = 0;
    c->q = 0;
    c->sel = 0;
    c->first_try = 1;
    c->last_correct = 0;
    c->score = 0;
    le_clear_held(c);
    c->state = LE_ST_CARD;
    if (l->intro_audio && l->nintro) {
        c->audio = l->intro_audio;
        c->naudio = l->nintro;
        e |= LE_EV_PLAY_DEMO;
    } else {
        c->audio = 0;
        c->naudio = 0;
    }
    return e;
}

static inline void le_begin_question(le_ctx_t *c)
{
    const le_question_t *q = &c->book->lessons[c->lesson].qs[c->q];
    c->state = LE_ST_QUESTION;
    c->sel = 0;
    c->first_try = 1;
    c->last_correct = 0;
    le_clear_held(c);
    c->events |= LE_EV_QUESTION_STARTED;
    if (q->audio && q->naudio) {
        c->audio = q->audio;
        c->naudio = q->naudio;
        c->events |= LE_EV_PLAY_DEMO;
    } else {
        c->audio = 0;
        c->naudio = 0;
    }
}

static inline void le_init(le_ctx_t *c, const le_book_t *book)
{
    le_zero(c);
    c->book = book;
    c->state = LE_ST_IDLE;
}

static inline void le_start(le_ctx_t *c, uint8_t lesson)
{
    if (!c->book || lesson >= c->book->n) return;
    c->events = le_enter(c, lesson);
}

static inline void le_sel(le_ctx_t *c)
{
    if (!c->book) return;
    switch (c->state) {
    case LE_ST_CARD:
        if (c->card + 1u < c->book->lessons[c->lesson].ncards) {
            c->card++;
            c->events |= LE_EV_SHOW_CARD;
        } else {
            c->q = 0;
            le_begin_question(c);
        }
        break;
    case LE_ST_QUESTION:
        if (c->book->lessons[c->lesson].qs[c->q].kind == LE_Q_CHOICE) {
            const le_question_t *q = &c->book->lessons[c->lesson].qs[c->q];
            if (c->sel == q->answer) {
                c->state = LE_ST_FEEDBACK;
                c->last_correct = 1;
                if (c->first_try) c->score++;
                c->events |= LE_EV_ANSWER_CORRECT;
            } else {
                c->first_try = 0;
                c->events |= LE_EV_ANSWER_WRONG;
            }
        }
        break;
    case LE_ST_FEEDBACK:
        if (c->q + 1u < c->book->lessons[c->lesson].nq) {
            c->q++;
            le_begin_question(c);
        } else {
            c->state = LE_ST_RESULT;
            c->events |= LE_EV_LESSON_DONE;
        }
        break;
    case LE_ST_RESULT:
        if (c->score >= 4u) c->state = LE_ST_IDLE;
        else c->events |= le_enter(c, c->lesson);
        break;
    default:
        break;
    }
}

static inline void le_knob(le_ctx_t *c, uint8_t k)
{
    if (!c->book || c->state != LE_ST_QUESTION) return;
    if (c->book->lessons[c->lesson].qs[c->q].kind != LE_Q_CHOICE) return;
    if (k < c->book->lessons[c->lesson].qs[c->q].nopt) c->sel = k;
}

static inline void le_key(le_ctx_t *c, uint8_t note, uint8_t down)
{
    const le_question_t *q;
    uint8_t pc = (uint8_t)(note % 12u);
    if (!c->book || c->state != LE_ST_QUESTION) return;
    q = &c->book->lessons[c->lesson].qs[c->q];
    if (q->kind != LE_Q_FIND && q->kind != LE_Q_BUILD) return;
    if (down) {
        if (c->pc_held[pc] < 255u) c->pc_held[pc]++;
        le_rebuild_mask(c);
        if (q->kind == LE_Q_FIND) {
            if (note == q->target) {
                c->state = LE_ST_FEEDBACK;
                c->last_correct = 1;
                if (c->first_try) c->score++;
                c->events |= LE_EV_ANSWER_CORRECT;
            } else if (c->first_try) {
                c->first_try = 0;
                c->events |= LE_EV_ANSWER_WRONG;
            }
        } else if (c->pc_mask == q->pcs) {
            c->state = LE_ST_FEEDBACK;
            c->last_correct = 1;
            if (c->first_try) c->score++;
            c->events |= LE_EV_ANSWER_CORRECT;
        }
    } else if (c->pc_held[pc]) {
        c->pc_held[pc]--;
        le_rebuild_mask(c);
    }
}

static inline void le_play(le_ctx_t *c)
{
    const le_lesson_t *l;
    if (!c->book) return;
    l = &c->book->lessons[c->lesson];
    if (c->state == LE_ST_CARD) {
        if (l->intro_audio && l->nintro) {
            c->audio = l->intro_audio;
            c->naudio = l->nintro;
            c->events |= LE_EV_PLAY_DEMO;
        }
    } else if (c->state == LE_ST_QUESTION || c->state == LE_ST_FEEDBACK) {
        const le_question_t *q = &l->qs[c->q];
        if (q->audio && q->naudio) {
            c->audio = q->audio;
            c->naudio = q->naudio;
            c->events |= LE_EV_PLAY_DEMO;
        }
    }
}

static inline uint32_t le_take_events(le_ctx_t *c)
{
    uint32_t e = c->events;
    c->events = 0;
    return e;
}
