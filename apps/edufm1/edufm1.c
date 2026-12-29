/* SPDX-License-Identifier: GPL-3.0-only */
/* EduFM-1: music theory and ear training on the FM-1. Fixed voice, demo scheduler, menu and lessons (plan step 5). */
#include <stdint.h>
#define FONTS_SPLEEN
#ifndef APP_NAME
#define APP_NAME "EDUFM1"
#endif
#define STORE_MAGIC 0x314D5545u                 /* "EUM1": this app's own settings record */

#include "platform.c"
#include "dsp.h"
#include "uikit.h"
#include "splash.h"
#include "lesson_engine.h"
#include "lesson_data.h"

#ifdef DINGHY_HOST
#define EDU_LOG(...) printf(__VA_ARGS__)
#else
#define EDU_LOG(...) ((void)0)
#endif

/* fixed voice and timing constants (plan parameters) */
#define NV 8u
#define VOICE_CUTOFF_Q8 (105 * 256)
#define VOICE_RESO 16u
#define VOICE_ATK 24u
#define VOICE_DEC 64u
#define VOICE_SUS DSP_Q30
#define VOICE_REL 75u
#define VOICE_AMP_SHIFT 17u
#define VOICE_TRI_SHIFT 2u

/* ---- voices (ISR) */
typedef struct { uint32_t ph1, ph2, age; dsp_env_t env; dsp_svf_t f; uint8_t note, gate; } voice_t;
static voice_t vx[NV];
static uint32_t ages;
static dsp_ring_t ev;                           /* main -> ISR: on << 16 | note << 8 | velocity */
static int32_t mono[HALF_FRAMES];               /* audio ISR mono sum */

static void note_on(uint32_t note)
{
    dsp_vinfo_t vi[NV];
    uint32_t v;
    for (v = 0; v < NV; v++) {
        vi[v].note = vx[v].note;
        vi[v].gate = vx[v].gate;
        vi[v].level = vx[v].env.lvl >> 8;
        vi[v].age = vx[v].age;
    }
    v = dsp_voice_pick(vi, NV, note);
    if (vx[v].env.st == DSP_ENV_IDLE) {         /* from silence: a clean filter */
        vx[v].f.ic1 = vx[v].f.ic2 = 0;
    }
    vx[v].note = (uint8_t)note;
    vx[v].gate = 1;
    vx[v].age = ++ages;
    dsp_env_gate(&vx[v].env, 1);
}

static void note_off(uint32_t note)
{
    uint32_t v;
    for (v = 0; v < NV; v++)
        if (vx[v].note == note && vx[v].gate) {
            vx[v].gate = 0;
            dsp_env_gate(&vx[v].env, 0);
        }
}

static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t v, i, e, s;
    DSP_CPU_BEGIN(t0);
    while (dsp_ring_get(&ev, &e)) {
        uint32_t note = (e >> 8) & 127u;
        if (e >> 16) note_on(note);
        else note_off(note);
    }
    for (i = 0; i < n; i++) mono[i] = 0;
    for (v = 0; v < NV; v++) {
        voice_t *p = &vx[v];
        uint32_t inc;
        if (p->env.st == DSP_ENV_IDLE) continue;
        inc = dsp_note_inc(p->note);
        for (s = 0; s < n; s += DSP_CR) {
            dsp_svf_c c;
            int32_t lvl = dsp_env_step(&p->env, VOICE_ATK, VOICE_DEC, VOICE_SUS, VOICE_REL, 0);
            int32_t amp = lvl >> VOICE_AMP_SHIFT;
            int32_t sh = 0;
            dsp_svf_set(&c, VOICE_CUTOFF_Q8, VOICE_RESO, DSP_LP);
            for (i = s; i < s + DSP_CR && i < n; i++) {
                int32_t osc = (3 * dsp_sine(p->ph1) + dsp_lfo(DSP_LFO_TRI, p->ph2, &sh)) >> VOICE_TRI_SHIFT;
                int32_t sample = (osc * amp) >> 15;
                p->ph1 += inc;
                p->ph2 += inc;
                mono[i] += dsp_svf_run(&p->f, &c, sample);
            }
        }
    }
    for (i = 0; i < n; i++) {
        int32_t y = dsp_softclip(mono[i]);
        out[2u * i] = y;
        out[2u * i + 1u] = y;
    }
    DSP_CPU_END(t0, dsp_cpu_now, dsp_cpu_max);
}

/* ---- demo scheduler (main loop) */
typedef struct {
    const le_note_t *seq;
    uint8_t n, next, playing;
    uint32_t t0;
    uint16_t off_ms[24];
    uint8_t off_note[24], n_off;
} demo_t;
static demo_t demo;

static void demo_cancel(void)
{
    uint8_t i;
    for (i = 0; i < demo.n_off; i++)
        dsp_ring_put(&ev, (uint32_t)demo.off_note[i] << 8);
    demo.n_off = 0;
    demo.playing = 0;
    demo.seq = 0;
    demo.n = 0;
    demo.next = 0;
}

static void demo_start(const le_note_t *s, uint8_t n)
{
    demo_cancel();
    demo.seq = s;
    demo.n = n;
    demo.next = 0;
    demo.t0 = fm1_ms;
    demo.playing = n > 0 ? 1u : 0u;
}

static void demo_step(void)
{
    uint32_t now;
    uint8_t i;
    if (!demo.playing) return;
    now = fm1_ms - demo.t0;
    while (demo.next < demo.n && (uint32_t)demo.seq[demo.next].start_ms <= now) {
        const le_note_t *nt = &demo.seq[demo.next++];
        dsp_ring_put(&ev, 1u << 16 | (uint32_t)nt->note << 8 | 100u);
        if (demo.n_off < 24u) {
            demo.off_note[demo.n_off] = nt->note;
            demo.off_ms[demo.n_off] = (uint16_t)(nt->start_ms + nt->hold_ms);
            demo.n_off++;
        }
    }
    for (i = 0; i < demo.n_off; ) {
        if ((uint32_t)demo.off_ms[i] <= now) {
            dsp_ring_put(&ev, (uint32_t)demo.off_note[i] << 8);
            demo.n_off--;
            demo.off_note[i] = demo.off_note[demo.n_off];
            demo.off_ms[i] = demo.off_ms[demo.n_off];
        } else {
            i++;
        }
    }
    if (demo.next >= demo.n && demo.n_off == 0) demo.playing = 0;
}

/* ---- lesson state and progress (main loop) */
static le_ctx_t eng;
static uint8_t best[5], done, save_pending, wrong_shown;

static void edu_handle_events(void)
{
    uint32_t e = le_take_events(&eng);
    if (!e) return;
    if (e & LE_EV_QUESTION_STARTED) {
        wrong_shown = 0;
        EDU_LOG("EDU lesson %u q %u started\n", eng.lesson, eng.q);
        if ((e & LE_EV_PLAY_DEMO) && eng.audio && eng.naudio) demo_start(eng.audio, eng.naudio);
    } else if (e & LE_EV_PLAY_DEMO) {
        demo_start(eng.audio, eng.naudio);
    }
    if (e & LE_EV_ANSWER_CORRECT) {
        wrong_shown = 0;
        EDU_LOG("EDU lesson %u q %u correct score %u\n", eng.lesson, eng.q, eng.score);
    }
    if (e & LE_EV_ANSWER_WRONG) {
        wrong_shown = 1;
        EDU_LOG("EDU lesson %u q %u wrong\n", eng.lesson, eng.q);
    }
    if (e & LE_EV_LESSON_DONE) {
        if (eng.score > best[eng.lesson]) best[eng.lesson] = eng.score;
        if (eng.score >= 4u) done |= (uint8_t)(1u << eng.lesson);
        save_pending = 1;
        EDU_LOG("EDU lesson %u done score %u pass %u\n", eng.lesson, eng.score, eng.score >= 4u);
    }
}

/* ---- screens (main loop) */
enum { PG_MENU, PG_LESSON, PG_FREE, PG_HELP };

static const uint8_t KEY_X[27] = {8,17,22,31,36,45,50,64,73,78,87,92,106,115,120,129,134,143,148,162,171,176,185,190,204,213,218};
static const uint8_t KEY_BLACK[27] = {0,1,0,1,0,1,0,0,1,0,1,0,0,1,0,1,0,1,0,0,1,0,1,0,0,1,0};

static void draw_keyboard(int32_t y, uint32_t held_bits)
{
    uint32_t k;
    for (k = 0; k < 27u; k++)
        if (!KEY_BLACK[k])
            cv_rect((int32_t)KEY_X[k], y, 14, 80, ((held_bits >> k) & 1u) ? UI_ACC : UI_TXT);
    for (k = 0; k < 27u; k++)
        if (KEY_BLACK[k])
            cv_rect((int32_t)KEY_X[k], y, 10, 52, ((held_bits >> k) & 1u) ? UI_ACC : UI_DIM);
}

static void draw_menu_header(void)
{
    cv_begin(240, UI_KNOB_H, C_BLACK);
    cv_text(12, 6, &FONT_M, "EDUFM-1", UI_ACC);
    cv_text(228 - text_w(&FONT_S, "THEORY & EAR"), 10, &FONT_S, "THEORY & EAR", UI_GRAY);
    cv_blit(0, 0);
}

typedef struct { uint8_t sel, done; const uint8_t *best; } menu_ctx_t;
static const char *const MENU_NAMES[6] = {
    "1 NOTES", "2 SCALE", "3 INTERVALS", "4 TRIADS", "5 PROGRESSIONS", "6 FREE PLAY"
};

static void menu_pic(const void *p)
{
    const menu_ctx_t *c = p;
    uint32_t i;
    for (i = 0; i < 6u; i++) {
        int32_t y = 4 + (int32_t)i * 21;
        uint16_t fg = i == c->sel ? C_BLACK : UI_TXT;
        if (i == c->sel) cv_rect(6, y - 2, 228, 20, UI_ACC);
        cv_text(12, y, &FONT_S, MENU_NAMES[i], fg);
        if (i < 5u) {
            char r[8];
            if (c->done & (1u << i)) ui_copy(r, "DONE", sizeof r);
            else if (c->best[i]) {
                char *d = ui_num(r, c->best[i]);
                *d++ = '/';
                *d++ = '5';
                *d = 0;
            } else r[0] = 0;
            if (r[0])
                cv_text(228 - text_w(&FONT_S, r), y, &FONT_S, r, i == c->sel ? C_BLACK : UI_GRAY);
        }
    }
}

typedef struct {
    const le_lesson_t *l;
    uint8_t state, card, q, wrong, score;
    uint32_t held_bits;
} lesson_ctx_t;

static void lesson_pic(const void *p)
{
    const lesson_ctx_t *c = p;
    if (c->state == LE_ST_CARD) {
        const le_card_t *cd = &c->l->cards[c->card];
        uint32_t i;
        for (i = 0; i < cd->n; i++)
            cv_text(12, 8 + (int32_t)i * 20, &FONT_S, cd->lines[i], UI_TXT);
        cv_text((240 - text_w(&FONT_S, "SEL: NEXT   PLAY: HEAR IT")) / 2, 110, &FONT_S,
                "SEL: NEXT   PLAY: HEAR IT", UI_GRAY);
    } else if (c->state == LE_ST_QUESTION || c->state == LE_ST_FEEDBACK) {
        const le_question_t *q = &c->l->qs[c->q];
        cv_text((240 - text_w(&FONT_S, q->prompt)) / 2, 8, &FONT_S, q->prompt, UI_TXT);
        if (q->kind != LE_Q_CHOICE) draw_keyboard(60, c->held_bits);
        if (c->state == LE_ST_FEEDBACK) {
            if (q->kind == LE_Q_CHOICE) {
                cv_text((240 - text_w(&FONT_M, "CORRECT")) / 2, 44, &FONT_M, "CORRECT", UI_ACC);
                cv_text((240 - text_w(&FONT_S, q->explain)) / 2, 80, &FONT_S, q->explain, UI_TXT);
            } else {
                cv_text((240 - text_w(&FONT_S, "CORRECT")) / 2, 26, &FONT_S, "CORRECT", UI_ACC);
                cv_text((240 - text_w(&FONT_S, q->explain)) / 2, 43, &FONT_S, q->explain, UI_TXT);
            }
        } else if (c->wrong) {
            if (q->kind == LE_Q_CHOICE)
                cv_text((240 - text_w(&FONT_M, "TRY AGAIN")) / 2, 44, &FONT_M, "TRY AGAIN", UI_WARN);
            else
                cv_text((240 - text_w(&FONT_S, "TRY AGAIN")) / 2, 26, &FONT_S, "TRY AGAIN", UI_WARN);
        }
    } else if (c->state == LE_ST_RESULT) {
        char sc[8], *d;
        const char *verdict = c->score >= 4u ? "PASSED" : "KEEP PRACTISING";
        const char *hint = c->score >= 4u ? "SEL: MENU" : "SEL: RETRY";
        d = ui_num(sc, c->score);
        *d++ = '/';
        *d++ = '5';
        *d = 0;
        cv_text((240 - text_w(&FONT_L, sc)) / 2, 8, &FONT_L, sc, UI_TXT);
        cv_text((240 - text_w(&FONT_M, verdict)) / 2, 56, &FONT_M, verdict, c->score >= 4u ? UI_ACC : UI_WARN);
        cv_text((240 - text_w(&FONT_S, hint)) / 2, 104, &FONT_S, hint, UI_GRAY);
    }
}

static void app_main(void)
{
    uint32_t prev_keys = 0, k, page = PG_MENU, last_page = ~0u, menu_sel = 0, help_ret = PG_MENU;
    uint32_t drawn_top = ~0u, drawn_pic = ~0u, drawn_held = ~0u, t_status = ~0u, g;
    uint8_t held_key[27];
    int32_t e;
    char drawn_title[24] = "", drawn_status[24] = "";
    ui_gesture_t g_home = {0};

    for (k = 0; k < 27u; k++) held_key[k] = 0;
#ifdef DINGHY_HOST
    if (getenv("DINGHY_SPLASH"))
#endif
        splash_play("EduFM-1", "learn by listening");
    le_init(&eng, &EDU_BOOK);
    lcd_fill(0, 0, 240, 240, C_BLACK);

    for (;;) {
        uint32_t keys, down, up, b, rel, base = 53u, held_bits = 0;
        platform_poll();
        keys = fm1_in.notes;
        down = keys & ~prev_keys;
        up = prev_keys & ~keys;
        prev_keys = keys;
        for (k = 0; k < 27u; k++) {
            if ((down >> k) & 1u) {
                uint8_t note = (uint8_t)(base + k);
                held_key[k] = note;
                dsp_ring_put(&ev, 1u << 16 | (uint32_t)note << 8 | 100u);
                if (page == PG_LESSON) {
                    le_key(&eng, note, 1u);
                    edu_handle_events();
                }
            }
            if (((up >> k) & 1u) && held_key[k]) {
                uint8_t note = held_key[k];
                dsp_ring_put(&ev, (uint32_t)note << 8);
                held_key[k] = 0;
                if (page == PG_LESSON) {
                    le_key(&eng, note, 0);
                    edu_handle_events();
                }
            }
            if (held_key[k]) held_bits |= 1u << k;
        }

        b = fm1_input_edges(&rel);
        g = ui_gesture(&g_home, b, fm1_in.buttons, BTN_HOME, fm1_ms, 700u);
        if (g == UI_G_TAP) {
            if (page == PG_HELP) page = help_ret;
            else {
                if (page == PG_LESSON || page == PG_FREE) demo_cancel();
                page = PG_MENU;
            }
        } else if (g == UI_G_HOLD && page != PG_HELP) {
            help_ret = page;
            if (page == PG_LESSON || page == PG_FREE) demo_cancel();
            page = PG_HELP;
        }

        if (b & (1u << BTN_SEL)) {
            if (page == PG_MENU) {
                if (menu_sel < 5u) {
                    page = PG_LESSON;
                    wrong_shown = 0;
                    le_start(&eng, (uint8_t)menu_sel);
                    edu_handle_events();
                } else page = PG_FREE;
            } else if (page == PG_LESSON) {
                uint8_t st = eng.state;
                if (st == LE_ST_CARD || st == LE_ST_QUESTION || st == LE_ST_FEEDBACK || st == LE_ST_RESULT) {
                    le_sel(&eng);
                    edu_handle_events();
                    if (eng.state == LE_ST_IDLE) {
                        demo_cancel();
                        page = PG_MENU;
                    }
                }
            } else if (page == PG_HELP) page = help_ret;
        }

        if (b & (1u << BTN_PLAY)) {
            if (page == PG_LESSON) {
                le_play(&eng);
                edu_handle_events();
            }
        }

        if ((e = fm1_enc_take(ENC_SELECT)) != 0 && page == PG_MENU) {
            int32_t m = (int32_t)menu_sel + e;
            m %= 6;
            if (m < 0) m += 6;
            menu_sel = (uint32_t)m;
        }
        for (k = 0; k < 4u; k++) {
            if ((e = fm1_enc_take(ENC_KNOB1 + k)) != 0) {
                if (page == PG_LESSON && eng.state == LE_ST_QUESTION) {
                    le_knob(&eng, (uint8_t)k);
                    edu_handle_events();
                }
            }
        }

        demo_step();

        for (k = 0; k < 27u; k++) fm1_led_key(KEY_LED(k), held_key[k] != 0);
        fm1_led_key(BTN_PLAY, demo.playing != 0);

        if (page != last_page) {
            lcd_fill(0, 0, 240, 240, C_BLACK);
            last_page = page;
            drawn_top = ~0u;
            drawn_pic = ~0u;
            drawn_held = ~0u;
            t_status = ~0u;
            drawn_title[0] = 0;
            drawn_status[0] = 0;
        }

        if (page == PG_MENU) {
            if (drawn_top != 1u) {
                draw_menu_header();
                drawn_top = 1u;
            }
        } else if (page == PG_LESSON && (eng.state == LE_ST_QUESTION || eng.state == LE_ST_FEEDBACK) &&
                   eng.book->lessons[eng.lesson].qs[eng.q].kind == LE_Q_CHOICE) {
            const le_question_t *q = &eng.book->lessons[eng.lesson].qs[eng.q];
            uint32_t tk = 0x100u | ((uint32_t)eng.lesson << 8) | ((uint32_t)eng.q << 12) |
                          ((uint32_t)eng.sel << 16) | ((uint32_t)q->nopt << 20);
            if (tk != drawn_top) {
                for (k = 0; k < 4u; k++) {
                    if (k < q->nopt) {
                        char lab[2];
                        lab[0] = (char)('A' + k);
                        lab[1] = 0;
                        ui_knob(k, lab, q->options[k], 256u, k == eng.sel ? UI_K_TOUCHED : 0u);
                    } else ui_knob(k, "", "", 0, 0);
                }
                drawn_top = tk;
            }
        } else if (drawn_top != 2u) {
            lcd_fill(0, 0, 240, UI_KNOB_H, C_BLACK);
            drawn_top = 2u;
        }

        if (page == PG_MENU) {
            uint32_t pk = menu_sel | ((uint32_t)done << 4);
            for (k = 0; k < 5u; k++) pk |= (uint32_t)best[k] << (9u + 3u * k);
            if (pk != drawn_pic) {
                menu_ctx_t c = { (uint8_t)menu_sel, done, best };
                ui_pic(UI_Y_BODY, UI_BODY_H, menu_pic, &c);
                drawn_pic = pk;
            }
        } else if (page == PG_LESSON) {
            const le_lesson_t *l = &eng.book->lessons[eng.lesson];
            const le_question_t *q = &l->qs[eng.q];
            uint32_t pk = (uint32_t)eng.state | ((uint32_t)eng.lesson << 4) | ((uint32_t)eng.card << 8) |
                          ((uint32_t)eng.q << 12) | ((uint32_t)wrong_shown << 16) | ((uint32_t)eng.score << 17);
            uint32_t kb = (eng.state == LE_ST_QUESTION || eng.state == LE_ST_FEEDBACK) && q->kind != LE_Q_CHOICE;
            if (pk != drawn_pic || (kb && held_bits != drawn_held)) {
                lesson_ctx_t c;
                c.l = l;
                c.state = eng.state;
                c.card = eng.card;
                c.q = eng.q;
                c.wrong = wrong_shown;
                c.score = eng.score;
                c.held_bits = held_bits;
                ui_pic(UI_Y_BODY, UI_BODY_H, lesson_pic, &c);
                drawn_pic = pk;
                if (kb) drawn_held = held_bits;
            }
        }

        {
            char left[24], *d = left;
            if (page == PG_MENU) ui_cat(left, "LESSON MENU");
            else if (page == PG_LESSON) {
                d = ui_cat(d, "LESSON ");
                d = ui_num(d, (int32_t)(eng.lesson + 1u));
                d = ui_cat(d, "/5 ");
                if (eng.state == LE_ST_CARD) d = ui_cat(d, "INTRO");
                else if (eng.state == LE_ST_QUESTION || eng.state == LE_ST_FEEDBACK) {
                    d = ui_cat(d, "Q ");
                    d = ui_num(d, (int32_t)(eng.q + 1u));
                    ui_cat(d, "/5");
                } else if (eng.state == LE_ST_RESULT) ui_cat(d, "DONE");
                else ui_cat(d, "READY");
            } else if (page == PG_FREE) ui_cat(left, "FREE PLAY");
            else ui_cat(left, "HELP");
            if (t_status == ~0u || !ui_eq(left, drawn_status) || fm1_ms - t_status >= 250u) {
                uint32_t nv = 0;
                for (k = 0; k < NV; k++) if (vx[k].env.st != DSP_ENV_IDLE) nv++;
                ui_status(UI_Y_LINEA, left, nv, NV, dsp_cpu_now / 10u, 0);
                ui_copy(drawn_status, left, sizeof drawn_status);
                t_status = fm1_ms;
            }
        }

        {
            const char *want = "EDUFM-1";
            if (page == PG_LESSON) want = eng.book->lessons[eng.lesson].title;
            else if (page == PG_FREE) want = "FREE PLAY";
            else if (page == PG_HELP) want = "HELP";
            if (!ui_eq(want, drawn_title)) {
                ui_title(UI_Y_PATCH, want, 0, 0);
                ui_copy(drawn_title, want, sizeof drawn_title);
            }
        }
    }
}
