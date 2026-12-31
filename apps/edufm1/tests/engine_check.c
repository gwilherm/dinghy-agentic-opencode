/* SPDX-License-Identifier: GPL-3.0-only */
/* engine_check.c: host check of lesson_engine.h on a small toy book. */
#include <stdio.h>
#include "lesson_engine.h"

static int fails;

#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        fails++; \
    } \
} while (0)

static const char *const card1_lines[] = { "TOY CARD ONE", "SECOND LINE" };
static const char *const card2_lines[] = { "TOY CARD TWO" };
static const le_card_t cards[] = {
    { card1_lines, 2 },
    { card2_lines, 1 },
};
static const char *const short_lines[] = { "SHORT CARD" };
static const le_card_t short_cards[] = { { short_lines, 1 } };

static const le_note_t intro_audio[] = {
    { 60, 0, 100 }, { 64, 150, 100 },
};

static const char *const q1_options[] = { "A", "B" };
static const char *const q4_options[] = { "X", "Y" };
static const char *const q5_options[] = { "A", "B" };

static const le_note_t q2_audio[] = { { 64, 0, 200 } };

static const le_question_t questions[] = {
    { LE_Q_CHOICE, 2, 0, 0, 0, 0, "TOY CHOICE ONE", q1_options, "EXPLAIN ONE", 0, 0, 0, 0 },
    { LE_Q_FIND, 2, 0, 64, 0, 0, "TOY FIND", q1_options, "EXPLAIN TWO", q2_audio, 1, 0, 0 },
    { LE_Q_BUILD, 0, 0, 0, 0x091, 0, "TOY BUILD", 0, "EXPLAIN THREE", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x00000005u, "TOY TOGGLE", 0, "EXPLAIN FOUR", 0, 0, 0, 0 },
};

static const le_question_t short_qs[] = {
    { LE_Q_CHOICE, 2, 0, 0, 0, 0, "SHORT ONE", q4_options, "SHORT EXPLAIN ONE", 0, 0, 0, 0 },
    { LE_Q_CHOICE, 2, 1, 0, 0, 0, "SHORT TWO", q5_options, "SHORT EXPLAIN TWO", 0, 0, 0, 0 },
};

static const le_lesson_t lessons[] = {
    { "TOY", cards, 2, intro_audio, 2, questions, 4, 1, 0 },
    { "SHORT", short_cards, 1, 0, 0, short_qs, 2, 0, 0 },
};
static const le_level_t levels[] = {
    { "TOY LEVEL", 0, 2 },
};
static const le_book_t book = { lessons, 2, levels, 1 };

/* play the cards and answer every question on the first try */
static void pass_lesson(le_ctx_t *c)
{
    uint32_t e;
    uint8_t i;

    le_start(c, 0);
    e = le_take_events(c);
    CHECK(e == (LE_EV_SHOW_CARD | LE_EV_PLAY_DEMO));
    CHECK(c->audio_leds == 1);
    for (i = 0; i + 1u < book.lessons[0].ncards; i++) {
        le_sel(c);
        e = le_take_events(c);
        CHECK(e == LE_EV_SHOW_CARD);
    }
    le_sel(c);
    e = le_take_events(c);
    CHECK(e == LE_EV_QUESTION_STARTED);

    /* question 0: choice */
    CHECK(c->state == LE_ST_QUESTION && c->q == 0 && c->score == 0);
    le_knob(c, 0);
    le_sel(c);
    e = le_take_events(c);
    CHECK(e == LE_EV_ANSWER_CORRECT);
    CHECK(c->state == LE_ST_FEEDBACK && c->last_correct == 1 && c->score == 1);

    /* question 1: find */
    le_sel(c);
    e = le_take_events(c);
    CHECK(e == (LE_EV_QUESTION_STARTED | LE_EV_PLAY_DEMO));
    CHECK(c->state == LE_ST_QUESTION && c->q == 1 && c->first_try == 1);
    CHECK(c->audio_leds == 0);
    le_key(c, 64, 1);
    e = le_take_events(c);
    CHECK(e == LE_EV_ANSWER_CORRECT);
    CHECK(c->state == LE_ST_FEEDBACK && c->last_correct == 1 && c->score == 2);
    le_key(c, 64, 0);

    /* question 2: build in another inversion/octave */
    le_sel(c);
    e = le_take_events(c);
    CHECK(e == LE_EV_QUESTION_STARTED);
    le_key(c, 64, 1);
    le_key(c, 67, 1);
    le_key(c, 72, 1);
    e = le_take_events(c);
    CHECK(e == LE_EV_ANSWER_CORRECT);
    CHECK(c->state == LE_ST_FEEDBACK && c->last_correct == 1 && c->score == 3);

    /* question 3: toggle */
    le_sel(c);
    e = le_take_events(c);
    CHECK(e == LE_EV_QUESTION_STARTED);
    le_key(c, 53, 1);
    le_key(c, 53, 0);
    le_key(c, 55, 1);
    le_key(c, 55, 0);
    CHECK(c->key_mask == 0x00000005u);
    le_sel(c);
    e = le_take_events(c);
    CHECK(e == LE_EV_ANSWER_CORRECT);
    CHECK(c->state == LE_ST_FEEDBACK && c->last_correct == 1 && c->score == 4);

    le_sel(c);
    e = le_take_events(c);
    CHECK(e == LE_EV_LESSON_DONE);
    CHECK(c->state == LE_ST_RESULT && c->score == 4);
    le_sel(c);
    e = le_take_events(c);
    CHECK(e == 0);
    CHECK(c->state == LE_ST_IDLE);
}

int main(void)
{
    le_ctx_t c;
    uint32_t e;

    le_init(&c, &book);
    CHECK(c.book == &book);
    CHECK(c.state == LE_ST_IDLE);
    CHECK(c.score == 0 && c.events == 0 && c.audio == 0 && c.naudio == 0);
    CHECK(le_take_events(&c) == 0);
    CHECK(book.nlevels == 1);
    CHECK(book.levels == levels && levels[0].first == 0 && levels[0].count == 2);
    CHECK(le_pass_mark(&book.lessons[0]) == 4);
    CHECK(le_pass_mark(&book.lessons[1]) == 2);

    /* ignored calls while idle and invalid lesson index */
    le_sel(&c);
    le_knob(&c, 0);
    le_key(&c, 60, 1);
    le_play(&c);
    le_start(&c, 2);
    CHECK(c.state == LE_ST_IDLE && le_take_events(&c) == 0);

    /* start: first card, intro audio with LEDs */
    le_start(&c, 0);
    e = le_take_events(&c);
    CHECK(e == (LE_EV_SHOW_CARD | LE_EV_PLAY_DEMO));
    CHECK(c.state == LE_ST_CARD && c.lesson == 0 && c.card == 0 && c.q == 0);
    CHECK(c.score == 0 && c.first_try == 1 && c.sel == 0);
    CHECK(c.audio == intro_audio && c.naudio == 2 && c.audio_leds == 1);
    CHECK(le_take_events(&c) == 0);

    /* card navigation and replay */
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_SHOW_CARD);
    CHECK(c.state == LE_ST_CARD && c.card == 1);
    le_play(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_PLAY_DEMO);
    CHECK(c.audio == intro_audio && c.naudio == 2 && c.audio_leds == 1);
    le_key(&c, 60, 1);
    le_knob(&c, 0);
    CHECK(le_take_events(&c) == 0 && c.state == LE_ST_CARD && c.card == 1);

    /* last card -> question 0 */
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_QUESTION_STARTED);
    CHECK(c.state == LE_ST_QUESTION && c.q == 0 && c.sel == 0 && c.first_try == 1);
    CHECK(c.audio == 0 && c.naudio == 0 && c.audio_leds == 0);

    /* choice: knob bounds and wrong then right */
    le_knob(&c, 1);
    CHECK(c.sel == 1 && le_take_events(&c) == 0);
    le_knob(&c, 2);
    CHECK(c.sel == 1);
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_ANSWER_WRONG);
    CHECK(c.state == LE_ST_QUESTION && c.first_try == 0 && c.last_correct == 0);
    CHECK(c.score == 0);
    le_knob(&c, 0);
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_ANSWER_CORRECT);
    CHECK(c.state == LE_ST_FEEDBACK && c.last_correct == 1 && c.score == 0);
    le_key(&c, 60, 1);
    le_play(&c);
    CHECK(le_take_events(&c) == 0);

    /* question 1: find, audio LEDs dark, wrong once then right */
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == (LE_EV_QUESTION_STARTED | LE_EV_PLAY_DEMO));
    CHECK(c.state == LE_ST_QUESTION && c.q == 1 && c.first_try == 1);
    CHECK(c.audio == q2_audio && c.naudio == 1 && c.audio_leds == 0);
    le_sel(&c);
    le_knob(&c, 1);
    CHECK(c.state == LE_ST_QUESTION && c.sel == 0 && le_take_events(&c) == 0);
    le_key(&c, 60, 1);
    e = le_take_events(&c);
    CHECK(e == LE_EV_ANSWER_WRONG);
    CHECK(c.state == LE_ST_QUESTION && c.first_try == 0 && c.score == 0);
    CHECK(c.pc_held[0] == 1 && c.pc_mask == 0x001);
    le_key(&c, 62, 1);
    e = le_take_events(&c);
    CHECK(e == 0);
    CHECK(c.state == LE_ST_QUESTION && c.pc_mask == 0x005);
    le_key(&c, 60, 0);
    le_key(&c, 62, 0);
    CHECK(c.pc_mask == 0);
    le_play(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_PLAY_DEMO);
    CHECK(c.audio == q2_audio && c.naudio == 1 && c.audio_leds == 0);
    le_key(&c, 64, 1);
    e = le_take_events(&c);
    CHECK(e == LE_EV_ANSWER_CORRECT);
    CHECK(c.state == LE_ST_FEEDBACK && c.last_correct == 1 && c.score == 0);
    le_key(&c, 67, 1);
    le_play(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_PLAY_DEMO);
    CHECK(c.state == LE_ST_FEEDBACK && c.q == 1 && c.audio_leds == 0);

    /* question 2: build, partial, outside key wrong, then complete loses first-try score */
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_QUESTION_STARTED);
    CHECK(c.state == LE_ST_QUESTION && c.q == 2 && c.first_try == 1);
    CHECK(c.pc_mask == 0 && c.audio == 0 && c.naudio == 0);
    le_key(&c, 60, 1);
    le_key(&c, 64, 1);
    e = le_take_events(&c);
    CHECK(e == 0 && c.state == LE_ST_QUESTION && c.pc_mask == 0x011 && c.score == 0);
    le_key(&c, 62, 1);
    e = le_take_events(&c);
    CHECK(e == LE_EV_ANSWER_WRONG);
    CHECK(c.state == LE_ST_QUESTION && c.first_try == 0 && c.pc_mask == 0x015);
    le_key(&c, 62, 0);
    le_key(&c, 67, 1);
    e = le_take_events(&c);
    CHECK(e == LE_EV_ANSWER_CORRECT);
    CHECK(c.state == LE_ST_FEEDBACK && c.last_correct == 1 && c.score == 0);
    le_key(&c, 60, 0);
    CHECK(c.state == LE_ST_FEEDBACK && le_take_events(&c) == 0);

    /* question 3: toggle, wrong submit keeps selection, then correct loses first-try score */
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_QUESTION_STARTED);
    CHECK(c.state == LE_ST_QUESTION && c.q == 3 && c.first_try == 1 && c.key_mask == 0);
    le_key(&c, 53, 1);
    le_key(&c, 53, 0);
    CHECK(c.key_mask == 0x00000001u);
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_ANSWER_WRONG);
    CHECK(c.state == LE_ST_QUESTION && c.key_mask == 0x00000001u && c.score == 0);
    le_key(&c, 55, 1);
    le_key(&c, 55, 0);
    CHECK(c.key_mask == 0x00000005u);
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_ANSWER_CORRECT);
    CHECK(c.state == LE_ST_FEEDBACK && c.score == 0 && c.key_mask == 0x00000005u);

    /* result: score 0 < 4 fails and restarts the lesson */
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_LESSON_DONE);
    CHECK(c.state == LE_ST_RESULT && c.score == 0);
    le_key(&c, 60, 1);
    CHECK(c.state == LE_ST_RESULT && le_take_events(&c) == 0);
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == (LE_EV_SHOW_CARD | LE_EV_PLAY_DEMO));
    CHECK(c.state == LE_ST_CARD && c.card == 0 && c.q == 0 && c.score == 0);
    CHECK(c.first_try == 1 && c.sel == 0 && c.last_correct == 0);
    CHECK(c.pc_mask == 0 && c.key_mask == 0 && c.audio == intro_audio && c.naudio == 2);

    /* second pass: all first-try correct -> score 4 -> idle */
    pass_lesson(&c);

    /* short lesson: 2 questions, pass mark 2; score 1 fails, score 2 passes */
    le_start(&c, 1);
    e = le_take_events(&c);
    CHECK(e == LE_EV_SHOW_CARD && c.audio_leds == 0);
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_QUESTION_STARTED && c.q == 0);
    le_knob(&c, 0);
    le_sel(&c);
    CHECK(le_take_events(&c) == LE_EV_ANSWER_CORRECT && c.score == 1);
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_QUESTION_STARTED && c.q == 1);
    le_knob(&c, 0);
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_ANSWER_WRONG && c.first_try == 0);
    le_knob(&c, 1);
    le_sel(&c);
    CHECK(le_take_events(&c) == LE_EV_ANSWER_CORRECT && c.score == 1);
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_LESSON_DONE && c.state == LE_ST_RESULT && c.score == 1);
    le_sel(&c);
    e = le_take_events(&c);
    CHECK(e == LE_EV_SHOW_CARD && c.state == LE_ST_CARD && c.score == 0);
    le_sel(&c);
    CHECK(le_take_events(&c) == LE_EV_QUESTION_STARTED);
    le_knob(&c, 0);
    le_sel(&c);
    CHECK(le_take_events(&c) == LE_EV_ANSWER_CORRECT && c.score == 1);
    le_sel(&c);
    CHECK(le_take_events(&c) == LE_EV_QUESTION_STARTED);
    le_knob(&c, 1);
    le_sel(&c);
    CHECK(le_take_events(&c) == LE_EV_ANSWER_CORRECT && c.score == 2);
    le_sel(&c);
    CHECK(le_take_events(&c) == LE_EV_LESSON_DONE && c.score == 2);
    le_sel(&c);
    CHECK(le_take_events(&c) == 0 && c.state == LE_ST_IDLE);

    printf("%s\n", fails ? "engine checks FAILED" : "all edufm1 engine checks passed");
    return fails ? 1 : 0;
}
