/* SPDX-License-Identifier: GPL-3.0-only */
/* engine_data_check.c: host checks on EduFM-1 lesson_data.h invariants. */
#include <stdio.h>
#include <string.h>
#include "lesson_engine.h"
#include "lesson_data.h"

static int fails;

#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        fails++; \
    } \
} while (0)

static unsigned popcount32(uint32_t m)
{
    unsigned n = 0;
    while (m) {
        n += (unsigned)(m & 1u);
        m >>= 1;
    }
    return n;
}

static void check_audio(const le_note_t *a, uint8_t n, const char *where)
{
    uint8_t i;
    CHECK(n <= 24);
    if (n > 0) {
        CHECK(a != 0);
        if (!a) return;
    }
    for (i = 0; i < n; i++) {
        if (a[i].note < 53 || a[i].note > 79) {
            printf("FAIL %s audio %u: note %u out of range\n", where, i, a[i].note);
            fails++;
        }
        if ((unsigned)a[i].start_ms + (unsigned)a[i].hold_ms > 7000u) {
            printf("FAIL %s audio %u: start+hold over 7000\n", where, i);
            fails++;
        }
    }
}

int main(void)
{
    static const uint8_t want_nq[10] = { 5, 5, 5, 5, 2, 5, 5, 5, 5, 5 };
    uint8_t li, ci, qi, oi, lv;
    uint8_t covered[10] = { 0 };

    CHECK(EDU_BOOK.n == 10);
    CHECK(EDU_BOOK.lessons == EDU_LESSONS);
    CHECK(EDU_BOOK.nlevels == 3);
    CHECK(EDU_BOOK.levels == EDU_LEVELS);

    for (lv = 0; lv < EDU_BOOK.nlevels; lv++) {
        const le_level_t *lev = &EDU_BOOK.levels[lv];
        CHECK(lev->title != 0);
        if (lev->title) CHECK(strlen(lev->title) <= 12);
        CHECK(lev->count >= 1 && lev->count <= 5);
        for (li = 0; li < lev->count; li++) {
            uint8_t gi = (uint8_t)(lev->first + li);
            CHECK(gi < EDU_BOOK.n);
            if (gi < EDU_BOOK.n) {
                CHECK(!covered[gi]);
                covered[gi] = 1;
            }
        }
    }
    for (li = 0; li < EDU_BOOK.n; li++) CHECK(covered[li]);
    CHECK(EDU_LEVELS[0].first == 0 && EDU_LEVELS[0].count == 5);
    CHECK(EDU_LEVELS[1].first == 5 && EDU_LEVELS[1].count == 3);
    CHECK(EDU_LEVELS[2].first == 8 && EDU_LEVELS[2].count == 2);

    for (li = 0; li < EDU_BOOK.n; li++) {
        const le_lesson_t *l = &EDU_BOOK.lessons[li];
        CHECK(l->title != 0);
        if (!l->title) continue;
        CHECK(strlen(l->title) <= 12);
        CHECK(l->ncards >= 1 && l->ncards <= 4);
        CHECK(l->cards != 0);
        for (ci = 0; ci < l->ncards; ci++) {
            const le_card_t *card = &l->cards[ci];
            CHECK(card->n >= 1 && card->n <= 4);
            CHECK(card->lines != 0);
            for (oi = 0; oi < card->n; oi++) {
                CHECK(card->lines[oi] != 0);
                CHECK(card->lines[oi] && strlen(card->lines[oi]) <= 28);
            }
        }
        if (l->nintro > 0) {
            CHECK(l->intro_audio != 0);
            CHECK(l->intro_leds == 1);
        } else {
            CHECK(l->intro_audio == 0);
            CHECK(l->intro_leds == 0);
        }
        check_audio(l->intro_audio, l->nintro, "intro");
        CHECK(l->nq == want_nq[li]);
        CHECK(l->nq >= 1 && l->nq <= 5);
        CHECK(l->qs != 0);
        if (li == 4) CHECK(l->flags == LE_LF_PROG);
        else CHECK(l->flags == 0);
        for (qi = 0; qi < l->nq; qi++) {
            const le_question_t *q = &l->qs[qi];
            CHECK(q->kind <= LE_Q_TOGGLE);
            CHECK(q->prompt != 0);
            CHECK(q->prompt && strlen(q->prompt) <= 28);
            CHECK(q->explain != 0);
            CHECK(q->explain && strlen(q->explain) <= 28);
            CHECK(q->leds <= 1);
            if (q->kind == LE_Q_CHOICE) {
                CHECK(q->nopt >= 2 && q->nopt <= 4);
                CHECK(q->answer < q->nopt);
                CHECK(q->options != 0);
                for (oi = 0; oi < q->nopt; oi++) {
                    CHECK(q->options[oi] != 0);
                    CHECK(q->options[oi] && strlen(q->options[oi]) <= 5);
                }
            } else if (q->kind == LE_Q_FIND) {
                CHECK(q->target >= 53 && q->target <= 79);
            } else if (q->kind == LE_Q_BUILD) {
                CHECK((q->pcs & ~(uint16_t)0x0FFFu) == 0);
                CHECK(popcount32(q->pcs) == 3);
            } else {
                CHECK(q->keys != 0);
                CHECK((q->keys & ~0x07FFFFFFu) == 0);
                CHECK(popcount32(q->keys) == 8);
                CHECK(q->nopt == 0 && q->answer == 0 && q->target == 0 && q->pcs == 0);
                CHECK(q->audio == 0 && q->naudio == 0);
            }
            if (q->audio != 0 || q->naudio > 0) {
                CHECK(q->audio != 0);
                CHECK(q->leds == 0);
            }
            check_audio(q->audio, q->naudio, "question");
            if (li == 4) CHECK(q->flags == LE_QF_PROG);
            else CHECK(q->flags == 0);
        }
    }

    printf("%s\n", fails ? "edufm1 data checks FAILED" : "all edufm1 data checks passed");
    return fails ? 1 : 0;
}
