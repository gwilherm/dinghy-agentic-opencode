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
#define EDU_OCT_MIN (-2)
#define EDU_OCT_MAX 2
#define SAVE_QUIET_MS 300u
#define SAVE_RETRY_MS 1000u
#define EDU_SET_VERSION 2u
#define EDU_N_LESSONS 10u
#define EDU_N_LEVELS 3u
#define BLIP_N 4u
#define BLIP_MS 200u
typedef struct { uint8_t ver, best[10], done[2]; int8_t oct; uint8_t pad; } edu_set_t;
_Static_assert(sizeof(edu_set_t) == 15u, "edu_set_t must be 15 bytes");

/* ---- voices (ISR) */
typedef struct { uint32_t ph1, ph2, age; dsp_env_t env; dsp_svf_t f; uint8_t note, gate; } voice_t;
static voice_t vx[NV];
static uint32_t ages;
static dsp_ring_t ev;                           /* main -> ISR: on << 16 | note << 8 | velocity */
static uint32_t last_note_ms;                   /* main loop: last note-on/off accepted for the ISR */
static int32_t mono[HALF_FRAMES];               /* audio ISR mono sum */
#define EV_PENDING_N 64u
static uint32_t ev_pending[EV_PENDING_N];       /* main loop overflow queue; flushed into ev in order */
static uint8_t ev_pending_head, ev_pending_tail;
static uint32_t off_pending[4];                 /* note-offs that did not fit the queues yet */

static int note_emit(uint32_t e)
{
    if (ev_pending_head != ev_pending_tail || dsp_ring_put(&ev, e) != 0) {
        uint8_t next = (uint8_t)((ev_pending_tail + 1u) % EV_PENDING_N);
        if (next == ev_pending_head) return 0;
        ev_pending[ev_pending_tail] = e;
        ev_pending_tail = next;
    }
    last_note_ms = fm1_ms;
    return 1;
}

static void note_emit_off(uint32_t note)
{
    note &= 127u;
    if (!note_emit(note << 8))
        off_pending[note >> 5] |= 1u << (note & 31u);
}

static int off_pending_any(void)
{
    return (off_pending[0] | off_pending[1] | off_pending[2] | off_pending[3]) != 0;
}

static void pending_offs_flush(void)
{
    uint32_t n;
    for (n = 0; n < 128u; n++) {
        uint32_t bit = 1u << (n & 31u);
        if (!(off_pending[n >> 5] & bit)) continue;
        if (!note_emit(n << 8)) break;
        off_pending[n >> 5] &= ~bit;
    }
}

static void ev_flush(void)
{
    while (ev_pending_head != ev_pending_tail) {
        if (dsp_ring_put(&ev, ev_pending[ev_pending_head]) != 0) break;
        ev_pending_head = (uint8_t)((ev_pending_head + 1u) % EV_PENDING_N);
    }
}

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

/* ---- demo scheduler and toggle blips (main loop) */
typedef struct {
    const le_note_t *seq;
    uint8_t n, next, playing, leds;
    uint32_t t0;
    uint16_t off_ms[24];
    uint8_t off_note[24], n_off;
} demo_t;
static demo_t demo;

static void demo_cancel(void)
{
    uint8_t i;
    for (i = 0; i < demo.n_off; i++)
        note_emit_off(demo.off_note[i]);
    demo.n_off = 0;
    demo.playing = 0;
    demo.seq = 0;
    demo.n = 0;
    demo.next = 0;
    demo.leds = 0;
}

static void demo_start(const le_note_t *s, uint8_t n, uint8_t leds)
{
    demo_cancel();
    demo.seq = s;
    demo.n = n;
    demo.next = 0;
    demo.t0 = fm1_ms;
    demo.playing = n > 0 ? 1u : 0u;
    demo.leds = leds ? 1u : 0u;
}

static void demo_step(void)
{
    uint32_t now;
    uint8_t i;
    if (!demo.playing) return;
    now = fm1_ms - demo.t0;
    while (demo.next < demo.n && (uint32_t)demo.seq[demo.next].start_ms <= now) {
        const le_note_t *nt = &demo.seq[demo.next];
        if (!note_emit(1u << 16 | (uint32_t)nt->note << 8 | 100u)) break;
        demo.next++;
        if (demo.n_off < 24u) {                 /* n <= 24 and engine_data_check enforce this bound */
            demo.off_note[demo.n_off] = nt->note;
            demo.off_ms[demo.n_off] = (uint16_t)(nt->start_ms + nt->hold_ms);
            demo.n_off++;
        }
    }
    for (i = 0; i < demo.n_off; ) {
        if ((uint32_t)demo.off_ms[i] <= now) {
            note_emit_off(demo.off_note[i]);
            demo.n_off--;
            demo.off_note[i] = demo.off_note[demo.n_off];
            demo.off_ms[i] = demo.off_ms[demo.n_off];
        } else {
            i++;
        }
    }
    if (demo.next >= demo.n && demo.n_off == 0) demo.playing = 0;
}

static uint32_t demo_led_bits(void)
{
    uint32_t mask = 0;
    uint8_t i;
    if (!demo.playing || !demo.leds) return 0;
    for (i = 0; i < demo.n_off; i++) {
        uint8_t note = demo.off_note[i];
        if (note >= 53u && note <= 79u) mask |= 1u << (note - 53u);
    }
    return mask;
}

typedef struct { uint8_t note, active; uint32_t off_ms; } blip_t;
static blip_t blips[BLIP_N];

static void blip_stop(uint8_t note)
{
    uint8_t i;
    for (i = 0; i < BLIP_N; i++)
        if (blips[i].active && blips[i].note == note) {
            note_emit_off(note);
            blips[i].active = 0;
        }
}

static void blip_start(uint8_t note)
{
    uint8_t i, slot = 0, found = 0;
    uint32_t best = 0xFFFFFFFFu;
    for (i = 0; i < BLIP_N; i++)
        if (blips[i].active && blips[i].note == note) {
            note_emit_off(note);
            blips[i].active = 0;
        }
    for (i = 0; i < BLIP_N; i++) {
        if (!blips[i].active) {
            slot = i;
            found = 1;
            break;
        }
        if (blips[i].off_ms < best) {
            best = blips[i].off_ms;
            slot = i;
        }
    }
    if (!found && blips[slot].active) note_emit_off(blips[slot].note);
    if (note_emit(1u << 16 | (uint32_t)note << 8 | 100u)) {
        blips[slot].note = note;
        blips[slot].off_ms = fm1_ms + BLIP_MS;
        blips[slot].active = 1;
    } else {
        blips[slot].active = 0;
    }
}

static void blip_step(void)
{
    uint8_t i;
    for (i = 0; i < BLIP_N; i++)
        if (blips[i].active && (int32_t)(fm1_ms - blips[i].off_ms) >= 0) {
            note_emit_off(blips[i].note);
            blips[i].active = 0;
        }
}

static void blip_cancel(void)
{
    uint8_t i;
    for (i = 0; i < BLIP_N; i++)
        if (blips[i].active) {
            note_emit_off(blips[i].note);
            blips[i].active = 0;
        }
}

static int blip_any(void)
{
    uint8_t i;
    for (i = 0; i < BLIP_N; i++)
        if (blips[i].active) return 1;
    return 0;
}

/* ---- lesson state and settings (main loop) */
static le_ctx_t eng;
static edu_set_t set;
static uint8_t save_pending, wrong_shown, oct_dirty, save_retry_wait;
static uint32_t last_save_fail_ms;

static void edu_set_zero(edu_set_t *s)
{
    uint8_t *p = (uint8_t *)s;
    uint32_t i;
    for (i = 0; i < sizeof *s; i++) p[i] = 0;
}

static uint8_t edu_set_done_bit(const edu_set_t *s, uint32_t i)
{
    return (uint8_t)((s->done[i >> 3] >> (i & 7u)) & 1u);
}

static void edu_set_done(edu_set_t *s)
{
    uint32_t i;
    s->done[0] = 0;
    s->done[1] = 0;
    for (i = 0; i < EDU_N_LESSONS && i < EDU_BOOK.n; i++)
        if (s->best[i] >= le_pass_mark(&EDU_BOOK.lessons[i]))
            s->done[i >> 3] |= (uint8_t)(1u << (i & 7u));
}

static void edu_set_load(edu_set_t *s)
{
    edu_set_t t;
    uint32_t i;
    int ok;
    edu_set_zero(s);
    s->ver = EDU_SET_VERSION;
    edu_set_zero(&t);
    ok = settings_load((uint8_t *)&t, sizeof t) == 0;
    if (ok && t.ver != EDU_SET_VERSION) ok = 0;
    if (ok && (t.oct < EDU_OCT_MIN || t.oct > EDU_OCT_MAX)) ok = 0;
    if (ok)
        for (i = 0; i < EDU_N_LESSONS && i < EDU_BOOK.n; i++)
            if (t.best[i] > EDU_BOOK.lessons[i].nq) ok = 0;
    if (ok) {
        *s = t;
        s->ver = EDU_SET_VERSION;
        s->pad = 0;
        edu_set_done(s);
    }
    EDU_LOG("EDU load best %u %u %u %u %u %u %u %u %u %u done %02X %02X oct %d\n",
            s->best[0], s->best[1], s->best[2], s->best[3], s->best[4],
            s->best[5], s->best[6], s->best[7], s->best[8], s->best[9],
            (uint32_t)s->done[0], (uint32_t)s->done[1], (int32_t)s->oct);
}

static int edu_set_save(edu_set_t *s)
{
    int rc;
    edu_set_done(s);
    s->ver = EDU_SET_VERSION;
    s->pad = 0;
    rc = settings_save(s, sizeof *s);
    EDU_LOG("EDU save best %u %u %u %u %u %u %u %u %u %u done %02X %02X oct %d rc %d\n",
            s->best[0], s->best[1], s->best[2], s->best[3], s->best[4],
            s->best[5], s->best[6], s->best[7], s->best[8], s->best[9],
            (uint32_t)s->done[0], (uint32_t)s->done[1], (int32_t)s->oct, rc);
    return rc;
}

static void edu_handle_events(void)
{
    uint32_t e = le_take_events(&eng);
    if (!e) return;
    if (e & LE_EV_QUESTION_STARTED) {
        wrong_shown = 0;
        blip_cancel();
        demo_cancel();
        EDU_LOG("EDU lesson %u q %u started\n", eng.lesson, eng.q);
        if ((e & LE_EV_PLAY_DEMO) && eng.audio && eng.naudio)
            demo_start(eng.audio, eng.naudio, eng.audio_leds);
    } else if (e & LE_EV_PLAY_DEMO) {
        demo_start(eng.audio, eng.naudio, eng.audio_leds);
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
        uint8_t changed = 0;
        uint8_t pass = eng.score >= le_pass_mark(&eng.book->lessons[eng.lesson]) ? 1u : 0u;
        if (eng.score > set.best[eng.lesson]) {
            set.best[eng.lesson] = eng.score;
            changed = 1;
        }
        if (pass && !edu_set_done_bit(&set, eng.lesson)) {
            set.done[eng.lesson >> 3] |= (uint8_t)(1u << (eng.lesson & 7u));
            changed = 1;
        }
        if (changed) save_pending = 1;
        blip_cancel();
        demo_cancel();
        EDU_LOG("EDU lesson %u done score %u pass %u\n", eng.lesson, eng.score, (uint32_t)pass);
    }
}

/* ---- screens (main loop) */
enum { PG_MENU, PG_LESSON, PG_FREE, PG_HELP };

static const char *const HELP_GLOBAL[] = {
    "EDUFM-1  HELP",
    "HOME  MENU",
    "  HOLD: THIS HELP",
    "SEL  SELECT / CONFIRM",
    "KNOB1-4  ANSWER A-D",
    "PLAY  REPLAY SOUND",
    "OCT- OCT+  LEVEL / OCTAVE",
    "  IN MENU: SWITCH LEVEL",
    "KEYS  PLAY / FIND A NOTE",
    "SELECT KNOB  MOVE IN MENU",
    "",
    "ALL SOUND IS ONE VOICE",
    " LEARN BY LISTENING"
};
static const char *const HELP_PAGE[] = {
    "EDUFM-1  LESSON HELP",
    "SEL  NEXT / CONFIRM",
    "CHOICE  KNOB1-4 + SEL",
    "FIND  PRESS THE KEY",
    "BUILD  HOLD THE NOTES",
    "TOGGLE  KEYS + SEL",
    "PLAY  REPLAY SOUND",
    "HOME  MENU",
    "  HOLD HOME: THIS HELP"
};
static const char *const HELP_FREE[] = {
    "EDUFM-1  FREE PLAY",
    "KEYS  PLAY NOTES",
    "CHORD  MAJOR OR MINOR TRIAD",
    "OCT- OCT+  SHIFT OCTAVE",
    "MIDI IN  PLAYS NOTES",
    "HOME  MENU",
    "  HOLD HOME: THIS HELP"
};

static const uint8_t KEY_X[27] = {8,17,22,31,36,45,50,64,73,78,87,92,106,115,120,129,134,143,148,162,171,176,185,190,204,213,218};
static const uint8_t KEY_BLACK[27] = {0,1,0,1,0,1,0,0,1,0,1,0,0,1,0,1,0,1,0,0,1,0,1,0,0,1,0};
static const char *const PC_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static void chord_name(const uint8_t *held, char *out, uint32_t n)
{
    uint16_t mask = 0;
    uint32_t i, r, count = 0;
    for (i = 0; i < 128u; i++)
        if (held[i]) mask |= (uint16_t)(1u << (i % 12u));
    for (i = 0; i < 12u; i++)
        if (mask & (1u << i)) count++;
    if (count == 3u) {
        for (r = 0; r < 12u; r++) {
            uint16_t maj = (uint16_t)((1u << r) | (1u << ((r + 4u) % 12u)) | (1u << ((r + 7u) % 12u)));
            uint16_t min = (uint16_t)((1u << r) | (1u << ((r + 3u) % 12u)) | (1u << ((r + 7u) % 12u)));
            if (mask == maj || mask == min) {
                char *d = out;
                ui_copy(out, PC_NAME[r], n);
                while (*d) d++;
                ui_cat(d, mask == maj ? " MAJOR" : " MINOR");
                return;
            }
        }
    }
    ui_copy(out, "---", n);
}

static void free_notes_text(const uint8_t *held, char *out, uint32_t n)
{
    uint32_t i, used = 0, any = 0;
    for (i = 0; i < 128u; i++) {
        const char *nm;
        uint32_t l = 0;
        if (!held[i]) continue;
        nm = PC_NAME[i % 12u];
        while (nm[l]) l++;
        if (used + (any ? 2u : 0u) + l + 1u > n) break;
        if (any) {
            out[used++] = ' ';
            out[used++] = ' ';
        }
        while (*nm) out[used++] = *nm++;
        any = 1;
    }
    if (!any) ui_copy(out, "---", n);
    else out[used] = 0;
}

static void free_release_all(uint8_t *held_key, uint8_t *ext_held, uint8_t *held_note)
{
    uint32_t i;
    for (i = 0; i < 27u; i++)
        if (held_key[i]) held_note[held_key[i]] = 1;
    for (i = 0; i < 128u; i++)
        if (held_note[i]) note_emit_off(i);
    for (i = 0; i < 27u; i++) held_key[i] = 0;
    for (i = 0; i < 128u; i++) {
        ext_held[i] = 0;
        held_note[i] = 0;
    }
}

static void lesson_release_all(uint8_t *held_key)
{
    uint32_t i;
    uint8_t released = 0;
    for (i = 0; i < 27u; i++) {
        if (!held_key[i]) continue;
        note_emit_off(held_key[i]);
        le_key(&eng, held_key[i], 0);
        held_key[i] = 0;
        released = 1;
    }
    if (released) edu_handle_events();
}

static int ext_held_any(const uint8_t *ext_held)
{
    uint32_t i;
    for (i = 0; i < 128u; i++)
        if (ext_held[i]) return 1;
    return 0;
}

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

static uint32_t lesson_level_pos(uint8_t lesson, uint32_t *pos)
{
    uint32_t lv;
    for (lv = 0; lv < EDU_BOOK.nlevels; lv++) {
        const le_level_t *lev = &EDU_BOOK.levels[lv];
        if (lesson >= lev->first && lesson < (uint32_t)lev->first + lev->count) {
            if (pos) *pos = (uint32_t)lesson - lev->first;
            return lv;
        }
    }
    if (pos) *pos = 0;
    return 0;
}

static void prog_fill_rows(const le_lesson_t *l, char rows[2][4][4])
{
    uint32_t i, g = 0, r, c, j;
    for (r = 0; r < 2; r++)
        for (c = 0; c < 4; c++) {
            rows[r][c][0] = '?';
            rows[r][c][1] = 0;
            rows[r][c][2] = 0;
            rows[r][c][3] = 0;
        }
    if (!l->intro_audio) return;
    i = 0;
    while (i < l->nintro && g < 8u) {
        uint32_t start = l->intro_audio[i].start_ms;
        uint32_t mask = 0;
        const char *lab = "?";
        char *dst = rows[g >> 2][g & 3u];
        while (i < l->nintro && l->intro_audio[i].start_ms == start) {
            mask |= 1u << (l->intro_audio[i].note % 12u);
            i++;
        }
        if (mask == 0x091u) lab = "C";
        else if (mask == 0x221u) lab = "F";
        else if (mask == 0x884u) lab = "G";
        else if (mask == 0x211u) lab = "Am";
        j = 0;
        while (lab[j] && j < 3u) { dst[j] = lab[j]; j++; }
        dst[j] = 0;
        g++;
    }
}

static int32_t prog_active_group(const le_note_t *seq, uint8_t n, uint32_t elapsed_ms)
{
    uint32_t i, g = 0, start = 0, end = 0;
    int have = 0;
    if (!seq || !n) return -1;
    for (i = 0; i < n; i++) {
        if (!have || seq[i].start_ms != start) {
            if (have) {
                if (elapsed_ms >= start && elapsed_ms < end) return (int32_t)g;
                g++;
            }
            start = seq[i].start_ms;
            end = (uint32_t)seq[i].start_ms + seq[i].hold_ms;
            have = 1;
        } else {
            uint32_t e = (uint32_t)seq[i].start_ms + seq[i].hold_ms;
            if (e > end) end = e;
        }
    }
    if (have && elapsed_ms >= start && elapsed_ms < end) return (int32_t)g;
    return -1;
}

static void draw_prog_rows(const char rows[2][4][4], int32_t y0, int32_t hl_row,
                           int32_t active_row, int32_t active_chord)
{
    int32_t r, i;
    for (r = 0; r < 2; r++) {
        int32_t y = y0 + r * 24;
        int hl = r == hl_row;
        const char *lab = r == 0 ? "P1" : "P2";
        if (hl) cv_rect(2, y, 4, 18, UI_ACC);
        cv_text(8, y + 2, &FONT_S, lab, hl ? UI_ACC : UI_TXT);
        for (i = 0; i < 4; i++) {
            int32_t x = 38 + i * 40;
            int act = (r == active_row && i == active_chord);
            const char *s = rows[r][i];
            cv_rect(x, y, 36, 18, act ? UI_ACC : UI_DIM);
            cv_text(x + (36 - text_w(&FONT_S, s)) / 2, y + 2, &FONT_S, s, C_BLACK);
        }
    }
}

static void draw_menu_header(uint32_t level, uint32_t nlevels)
{
    char r[16], *d;
    cv_begin(240, UI_KNOB_H, C_BLACK);
    cv_text(12, 6, &FONT_M, "EDUFM-1", UI_ACC);
    d = ui_cat(r, "LEVEL ");
    d = ui_num(d, (int32_t)(level + 1u));
    *d++ = '/';
    ui_num(d, (int32_t)nlevels);
    cv_text(228 - text_w(&FONT_S, r), 10, &FONT_S, r, UI_GRAY);
    cv_blit(0, 0);
}

static void draw_free_header(const char *chord)
{
    cv_begin(240, UI_KNOB_H, C_BLACK);
    cv_text((240 - text_w(&FONT_L, chord)) / 2, 2, &FONT_L, chord,
            ui_eq(chord, "---") ? UI_DIM : UI_ACC);
    cv_blit(0, 0);
}

typedef struct {
    uint32_t level, sel, first, count;
    const le_lesson_t *lessons;
    const uint8_t *done, *best;
} menu_ctx_t;

static void menu_pic(const void *p)
{
    const menu_ctx_t *c = p;
    uint32_t i, rows = c->count + 1u;
    for (i = 0; i < rows; i++) {
        int32_t y = 2 + (int32_t)i * 18;
        uint16_t fg = i == c->sel ? C_BLACK : UI_TXT;
        char lab[28], *d = lab;
        if (i == c->sel) cv_rect(6, y - 2, 228, 17, UI_ACC);
        d = ui_num(d, (int32_t)(i + 1u));
        *d++ = ' ';
        if (i < c->count) ui_cat(d, c->lessons[c->first + i].title);
        else ui_cat(d, "FREE PLAY");
        cv_text(12, y, &FONT_S, lab, fg);
        if (i < c->count) {
            uint32_t gi = c->first + i;
            char r[8];
            if ((c->done[gi >> 3] >> (gi & 7u)) & 1u) ui_copy(r, "DONE", sizeof r);
            else if (c->best[gi]) {
                char *e = ui_num(r, c->best[gi]);
                *e++ = '/';
                e = ui_num(e, c->lessons[gi].nq);
                *e = 0;
            } else r[0] = 0;
            if (r[0])
                cv_text(228 - text_w(&FONT_S, r), y, &FONT_S, r, i == c->sel ? C_BLACK : UI_GRAY);
        }
    }
    cv_text((240 - text_w(&FONT_S, "OCT- OCT+: LEVEL")) / 2, 116, &FONT_S,
            "OCT- OCT+: LEVEL", UI_GRAY);
}

typedef struct {
    const le_lesson_t *l;
    uint8_t state, card, q, wrong, score, nq, pass_mark;
    uint32_t held_bits;
    char prog_rows[2][4][4];
    int8_t prog_hl, prog_arow, prog_achord;
} lesson_ctx_t;

static void lesson_pic(const void *p)
{
    const lesson_ctx_t *c = p;
    if (c->state == LE_ST_CARD) {
        const le_card_t *cd = &c->l->cards[c->card];
        uint32_t i;
        if (c->l->flags & LE_LF_PROG) {
            for (i = 0; i < cd->n; i++)
                cv_text(12, 2 + (int32_t)i * 15, &FONT_S, cd->lines[i], UI_TXT);
            draw_prog_rows(c->prog_rows, 64, -1, c->prog_arow, c->prog_achord);
        } else {
            for (i = 0; i < cd->n; i++)
                cv_text(12, 8 + (int32_t)i * 20, &FONT_S, cd->lines[i], UI_TXT);
        }
        cv_text((240 - text_w(&FONT_S, "SEL: NEXT   PLAY: HEAR IT")) / 2, 110, &FONT_S,
                "SEL: NEXT   PLAY: HEAR IT", UI_GRAY);
    } else if (c->state == LE_ST_QUESTION || c->state == LE_ST_FEEDBACK) {
        const le_question_t *q = &c->l->qs[c->q];
        if (q->flags & LE_QF_PROG) {
            cv_text((240 - text_w(&FONT_S, q->prompt)) / 2, 4, &FONT_S, q->prompt, UI_TXT);
            draw_prog_rows(c->prog_rows, 24, c->prog_hl, c->prog_arow, c->prog_achord);
            if (c->state == LE_ST_FEEDBACK) {
                cv_text((240 - text_w(&FONT_S, "CORRECT")) / 2, 78, &FONT_S, "CORRECT", UI_ACC);
                cv_text((240 - text_w(&FONT_S, q->explain)) / 2, 96, &FONT_S, q->explain, UI_TXT);
            } else if (c->wrong) {
                cv_text((240 - text_w(&FONT_S, "TRY AGAIN")) / 2, 78, &FONT_S, "TRY AGAIN", UI_WARN);
            }
        } else {
            int32_t prompt_y = q->kind == LE_Q_CHOICE ? 8 : 6;
            cv_text((240 - text_w(&FONT_S, q->prompt)) / 2, prompt_y, &FONT_S, q->prompt, UI_TXT);
            if (q->kind != LE_Q_CHOICE) draw_keyboard(54, c->held_bits);
            if (c->state == LE_ST_FEEDBACK) {
                if (q->kind == LE_Q_CHOICE) {
                    cv_text((240 - text_w(&FONT_M, "CORRECT")) / 2, 44, &FONT_M, "CORRECT", UI_ACC);
                    cv_text((240 - text_w(&FONT_S, q->explain)) / 2, 80, &FONT_S, q->explain, UI_TXT);
                } else {
                    cv_text((240 - text_w(&FONT_S, "CORRECT")) / 2, 22, &FONT_S, "CORRECT", UI_ACC);
                    cv_text((240 - text_w(&FONT_S, q->explain)) / 2, 38, &FONT_S, q->explain, UI_TXT);
                }
            } else if (c->wrong) {
                if (q->kind == LE_Q_CHOICE)
                    cv_text((240 - text_w(&FONT_M, "TRY AGAIN")) / 2, 44, &FONT_M, "TRY AGAIN", UI_WARN);
                else
                    cv_text((240 - text_w(&FONT_S, "TRY AGAIN")) / 2, 22, &FONT_S, "TRY AGAIN", UI_WARN);
            }
        }
    } else if (c->state == LE_ST_RESULT) {
        char sc[8], *d;
        uint8_t pass = c->score >= c->pass_mark;
        const char *verdict = pass ? "PASSED" : "KEEP PRACTISING";
        const char *hint = pass ? "SEL: MENU" : "SEL: RETRY";
        d = ui_num(sc, c->score);
        *d++ = '/';
        d = ui_num(d, c->nq);
        *d = 0;
        cv_text((240 - text_w(&FONT_L, sc)) / 2, 8, &FONT_L, sc, UI_TXT);
        cv_text((240 - text_w(&FONT_M, verdict)) / 2, 56, &FONT_M, verdict, pass ? UI_ACC : UI_WARN);
        cv_text((240 - text_w(&FONT_S, hint)) / 2, 104, &FONT_S, hint, UI_GRAY);
    }
}

typedef struct {
    const uint8_t *held_note;
    const char *notes;
    int8_t oct;
} free_ctx_t;

static void free_pic(const void *p)
{
    const free_ctx_t *c = p;
    const char *line = ui_eq(c->notes, "---") ? "PLAY THE KEYS" : c->notes;
    uint16_t col = ui_eq(c->notes, "---") ? UI_GRAY : UI_TXT;
    uint32_t k, held_bits = 0, base = (uint32_t)(53 + 12 * (int32_t)c->oct);
    cv_text((240 - text_w(&FONT_S, line)) / 2, 4, &FONT_S, line, col);
    for (k = 0; k < 27u; k++)
        if (c->held_note[base + k]) held_bits |= 1u << k;
    draw_keyboard(36, held_bits);
}

static void edu_status(const char *left)
{
    cv_begin(240, 14, C_BLACK);
    cv_text(4, 0, &FONT_S, left, UI_ACC);
    cv_blit(0, UI_Y_LINEA);
}

static void app_main(void)
{
    uint32_t prev_keys = 0, k, page = PG_MENU, last_page = ~0u, level = 0, menu_sel = 0, help_ret = PG_MENU;
    uint32_t drawn_top = ~0u, drawn_pic = ~0u, drawn_held = ~0u, g;
    uint8_t held_key[27], ext_held[128], held_note[128], free_dirty = 1, help_page = 0;
    int8_t oct = 0;
    int32_t e;
    char drawn_title[24] = "", drawn_status[24] = "";
    char drawn_chord[16] = "", last_chord[16] = "", last_notes[29] = "";
    char free_chord[16] = "---", free_notes[29] = "---";
    ui_gesture_t g_home = {0};
    ui_msg_t msg = {{0}, 0};

    for (k = 0; k < 27u; k++) held_key[k] = 0;
    for (k = 0; k < 128u; k++) ext_held[k] = held_note[k] = 0;
    le_init(&eng, &EDU_BOOK);
    edu_set_load(&set);
    oct = set.oct;
#ifdef DINGHY_HOST
    if (getenv("DINGHY_SPLASH"))
#endif
        splash_play("EduFM-1", "learn by listening");
    lcd_fill(0, 0, 240, 240, C_BLACK);

    for (;;) {
        uint32_t keys, down, up, b, rel, base, held_bits = 0;
        uint8_t st, d1, d2;
        int toggle_q = 0;
        ev_flush();
        pending_offs_flush();
        platform_poll();
        keys = fm1_in.notes;
        down = keys & ~prev_keys;
        up = prev_keys & ~keys;
        prev_keys = keys;
        base = (uint32_t)(53 + 12 * (page == PG_FREE ? (int32_t)oct : 0));
        if (page == PG_LESSON && eng.state == LE_ST_QUESTION) {
            const le_lesson_t *tl = &eng.book->lessons[eng.lesson];
            if (eng.q < tl->nq && tl->qs[eng.q].kind == LE_Q_TOGGLE) toggle_q = 1;
        }
        for (k = 0; k < 27u; k++) {
            if ((down >> k) & 1u) {
                uint8_t note = (uint8_t)(base + k);
                if (toggle_q) {
                    uint8_t was = (uint8_t)((eng.key_mask >> (note - 53u)) & 1u);
                    le_key(&eng, note, 1u);
                    edu_handle_events();
                    uint8_t now = (uint8_t)((eng.key_mask >> (note - 53u)) & 1u);
                    if (!was && now) blip_start(note);
                    else if (was && !now) blip_stop(note);
                } else {
                    held_key[k] = 0;
                    if (page == PG_FREE) {
                        held_key[k] = note;
                        if (!held_note[note])
                            note_emit(1u << 16 | (uint32_t)note << 8 | 100u);
                        held_note[note] = 1;
                        free_dirty = 1;
                    } else if (page == PG_LESSON) {
                        held_key[k] = note;
                        note_emit(1u << 16 | (uint32_t)note << 8 | 100u);
                        le_key(&eng, note, 1u);
                        edu_handle_events();
                    }
                }
            }
            if ((up >> k) & 1u) {
                if (held_key[k]) {
                    uint8_t note = held_key[k];
                    held_key[k] = 0;
                    if (page == PG_FREE) {
                        if (!ext_held[note]) {
                            note_emit_off(note);
                            held_note[note] = 0;
                        }
                        free_dirty = 1;
                    } else if (page == PG_LESSON) {
                        note_emit_off(note);
                        le_key(&eng, note, 0);
                        edu_handle_events();
                    } else {
                        note_emit_off(note);
                    }
                } else if (toggle_q) {
                    le_key(&eng, (uint8_t)(base + k), 0u);
                }
            }
            if (held_key[k]) held_bits |= 1u << k;
        }
        while (midi_get(&st, &d1, &d2)) {
            uint8_t kind = st & 0xF0u;
            if (page != PG_FREE) continue;
            if (kind == 0x90u && d2) {
                if (!held_note[d1])
                    note_emit(1u << 16 | (uint32_t)d1 << 8 | d2);
                ext_held[d1] = 1;
                held_note[d1] = 1;
                free_dirty = 1;
            } else if (kind == 0x80u || (kind == 0x90u && d2 == 0u)) {
                if (ext_held[d1]) {
                    uint8_t still = 0;
                    for (k = 0; k < 27u; k++)
                        if (held_key[k] == d1) still = 1;
                    ext_held[d1] = 0;
                    if (!still) {
                        held_note[d1] = 0;
                        note_emit_off(d1);
                    }
                    free_dirty = 1;
                }
            }
        }

        b = fm1_input_edges(&rel);
        g = ui_gesture(&g_home, b, fm1_in.buttons, BTN_HOME, fm1_ms, 700u);
        if (g == UI_G_TAP) {
            if (page == PG_HELP) page = help_ret;
            else {
                if (page == PG_FREE) {
                    free_release_all(held_key, ext_held, held_note);
                    free_dirty = 1;
                    if (oct_dirty) { set.oct = oct; save_pending = 1; }
                } else if (page == PG_LESSON) {
                    lesson_release_all(held_key);
                    blip_cancel();
                }
                if (page == PG_LESSON || page == PG_FREE) demo_cancel();
                page = PG_MENU;
            }
        } else if (g == UI_G_HOLD && page != PG_HELP) {
            help_ret = page;
            if (page == PG_FREE) {
                free_release_all(held_key, ext_held, held_note);
                free_dirty = 1;
                if (oct_dirty) { set.oct = oct; save_pending = 1; }
            } else if (page == PG_LESSON) {
                lesson_release_all(held_key);
                blip_cancel();
            }
            if (page == PG_LESSON || page == PG_FREE) demo_cancel();
            help_page = 0;
            page = PG_HELP;
        }

        if (b & (1u << BTN_SEL)) {
            if (page == PG_MENU) {
                const le_level_t *lv = &EDU_BOOK.levels[level];
                if (menu_sel < lv->count) {
                    page = PG_LESSON;
                    wrong_shown = 0;
                    le_start(&eng, (uint8_t)(lv->first + menu_sel));
                    edu_handle_events();
                } else page = PG_FREE;
            } else if (page == PG_LESSON) {
                uint8_t st_lesson = eng.state;
                if (st_lesson == LE_ST_CARD || st_lesson == LE_ST_QUESTION || st_lesson == LE_ST_FEEDBACK ||
                    st_lesson == LE_ST_RESULT) {
                    le_sel(&eng);
                    edu_handle_events();
                    if (eng.state == LE_ST_IDLE) {
                        lesson_release_all(held_key);
                        demo_cancel();
                        blip_cancel();
                        page = PG_MENU;
                    }
                }
            } else if (page == PG_HELP && help_ret != PG_MENU) help_page ^= 1u;
        }

        if (b & (1u << BTN_PLAY)) {
            if (page == PG_LESSON) {
                le_play(&eng);
                edu_handle_events();
            }
        }

        if ((e = fm1_enc_take(ENC_SELECT)) != 0 && page == PG_MENU) {
            uint32_t items = EDU_BOOK.levels[level].count + 1u;
            int32_t m = (int32_t)menu_sel + e;
            m %= (int32_t)items;
            if (m < 0) m += (int32_t)items;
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

        if (page == PG_MENU) {
            uint8_t changed_level = 0;
            if ((b & (1u << BTN_OCT_DOWN)) && level > 0) {
                level--;
                changed_level = 1;
            }
            if ((b & (1u << BTN_OCT_UP)) && level + 1u < EDU_BOOK.nlevels) {
                level++;
                changed_level = 1;
            }
            if (changed_level) {
                menu_sel = 0;
                drawn_top = ~0u;
                drawn_pic = ~0u;
            }
        }

        if (page == PG_FREE) {
            uint8_t moved = 0;
            if ((b & (1u << BTN_OCT_DOWN)) && oct > EDU_OCT_MIN) {
                oct--;
                moved = 1;
            }
            if ((b & (1u << BTN_OCT_UP)) && oct < EDU_OCT_MAX) {
                oct++;
                moved = 1;
            }
            if (moved) {
                free_release_all(held_key, ext_held, held_note);
                free_dirty = 1;
                set.oct = oct;
                oct_dirty = 1;
            }
        }

        demo_step();
        blip_step();

        if (save_pending && !demo.playing && demo.n_off == 0 && !blip_any() &&
            ev_pending_head == ev_pending_tail &&
            !off_pending_any() && !held_bits && !ext_held_any(ext_held) &&
            fm1_ms - last_note_ms >= SAVE_QUIET_MS &&
            (!save_retry_wait || fm1_ms - last_save_fail_ms >= SAVE_RETRY_MS)) {
            int rc = edu_set_save(&set);
            if (rc) {
                ui_msg(&msg, "SAVE FAILED", fm1_ms, 900);
                last_save_fail_ms = fm1_ms;
                save_retry_wait = 1;
            } else {
                save_pending = 0;
                oct_dirty = 0;
                save_retry_wait = 0;
            }
        }

        {
            uint32_t demo_bits = demo_led_bits();
            uint32_t toggle_bits = 0;
            if (page == PG_LESSON && (eng.state == LE_ST_QUESTION || eng.state == LE_ST_FEEDBACK)) {
                const le_question_t *tq = &eng.book->lessons[eng.lesson].qs[eng.q];
                if (tq->kind == LE_Q_TOGGLE) toggle_bits = eng.key_mask;
            }
            for (k = 0; k < 27u; k++) {
                int on = held_key[k] != 0 || (((demo_bits | toggle_bits) >> k) & 1u) != 0;
                fm1_led_key(KEY_LED(k), on);
            }
        }
        fm1_led_key(BTN_PLAY, demo.playing != 0);
        fm1_led_key(BTN_OCT_DOWN, page == PG_FREE && oct < 0);
        fm1_led_key(BTN_OCT_UP, page == PG_FREE && oct > 0);

        if (page != last_page) {
            blip_cancel();
            lcd_fill(0, 0, 240, 240, C_BLACK);
            last_page = page;
            drawn_top = ~0u;
            drawn_pic = ~0u;
            drawn_held = ~0u;
            drawn_title[0] = 0;
            drawn_status[0] = 0;
            drawn_chord[0] = 0;
            if (page == PG_FREE) free_dirty = 1;
        }

        if (page == PG_HELP) {
            uint32_t hk = 0x200u | ((uint32_t)help_page << 1) | ((uint32_t)help_ret << 2);
            if (drawn_top != hk) {
                const char *const *lines = HELP_GLOBAL;
                uint32_t n = sizeof HELP_GLOBAL / sizeof HELP_GLOBAL[0];
                if (help_page && help_ret == PG_LESSON) {
                    lines = HELP_PAGE;
                    n = sizeof HELP_PAGE / sizeof HELP_PAGE[0];
                } else if (help_page && help_ret == PG_FREE) {
                    lines = HELP_FREE;
                    n = sizeof HELP_FREE / sizeof HELP_FREE[0];
                }
                ui_help(lines, n);
                drawn_top = hk;
            }
            continue;
        }

        if (page == PG_FREE && free_dirty) {
            chord_name(held_note, free_chord, sizeof free_chord);
            free_notes_text(held_note, free_notes, sizeof free_notes);
            if (!ui_eq(free_chord, last_chord)) {
                EDU_LOG("EDU free chord %s\n", free_chord);
                ui_copy(last_chord, free_chord, sizeof last_chord);
            }
            if (!ui_eq(free_notes, last_notes)) {
                EDU_LOG("EDU free notes %s chord %s\n", free_notes, free_chord);
                ui_copy(last_notes, free_notes, sizeof last_notes);
            }
            free_dirty = 0;
            drawn_pic = ~0u;
        }

        if (page == PG_MENU) {
            uint32_t hk = 0x40u | level;
            if (drawn_top != hk) {
                draw_menu_header(level, EDU_BOOK.nlevels);
                drawn_top = hk;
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
        } else if (page == PG_FREE) {
            if (drawn_top != 3u || !ui_eq(free_chord, drawn_chord)) {
                draw_free_header(free_chord);
                drawn_top = 3u;
                ui_copy(drawn_chord, free_chord, sizeof drawn_chord);
            }
        } else if (drawn_top != 2u) {
            lcd_fill(0, 0, 240, UI_KNOB_H, C_BLACK);
            drawn_top = 2u;
        }

        if (page == PG_MENU) {
            const le_level_t *lv = &EDU_BOOK.levels[level];
            uint32_t pk = level ^ (menu_sel << 2) ^ ((uint32_t)set.done[0] << 8) ^
                          ((uint32_t)set.done[1] << 16);
            for (k = 0; k < EDU_N_LESSONS; k++) pk = pk * 33u + (uint32_t)set.best[k] + k;
            if (pk != drawn_pic) {
                menu_ctx_t c;
                c.level = level;
                c.sel = menu_sel;
                c.first = lv->first;
                c.count = lv->count;
                c.lessons = EDU_BOOK.lessons;
                c.done = set.done;
                c.best = set.best;
                ui_pic(UI_Y_BODY, UI_BODY_H, menu_pic, &c);
                drawn_pic = pk;
            }
        } else if (page == PG_LESSON) {
            const le_lesson_t *l = &eng.book->lessons[eng.lesson];
            const le_question_t *q = &l->qs[eng.q];
            uint32_t show_bits = held_bits;
            uint32_t kb = (eng.state == LE_ST_QUESTION || eng.state == LE_ST_FEEDBACK) && q->kind != LE_Q_CHOICE;
            int32_t prog_hl = -1, prog_arow = -1, prog_achord = -1;
            uint8_t prog_needed = 0;
            if (eng.state == LE_ST_CARD && (l->flags & LE_LF_PROG)) {
                int32_t pg = -1;
                prog_needed = 1;
                if (demo.playing && l->intro_audio && l->nintro && demo.seq == l->intro_audio)
                    pg = prog_active_group(l->intro_audio, l->nintro, fm1_ms - demo.t0);
                if (pg >= 0) { prog_arow = pg / 4; prog_achord = pg % 4; }
            } else if ((eng.state == LE_ST_QUESTION || eng.state == LE_ST_FEEDBACK) && (q->flags & LE_QF_PROG)) {
                prog_needed = 1;
                if (eng.state == LE_ST_FEEDBACK) {
                    prog_hl = q->answer;
                    if (demo.playing && q->audio && q->naudio && demo.seq == q->audio) {
                        int32_t pg = prog_active_group(q->audio, q->naudio, fm1_ms - demo.t0);
                        if (pg >= 0) { prog_arow = q->answer; prog_achord = pg; }
                    }
                }
            }
            if (q->kind == LE_Q_TOGGLE && (eng.state == LE_ST_QUESTION || eng.state == LE_ST_FEEDBACK))
                show_bits = eng.key_mask;
            {
                uint32_t pk = (uint32_t)eng.state | ((uint32_t)eng.lesson << 4) | ((uint32_t)eng.card << 8) |
                              ((uint32_t)eng.q << 12) | ((uint32_t)wrong_shown << 16) | ((uint32_t)eng.score << 17) |
                              ((uint32_t)(prog_hl + 1) << 20) | ((uint32_t)(prog_arow + 1) << 22) |
                              ((uint32_t)(prog_achord + 1) << 24);
                if (pk != drawn_pic || (kb && show_bits != drawn_held)) {
                    lesson_ctx_t c = {0};
                    c.l = l;
                    c.state = eng.state;
                    c.card = eng.card;
                    c.q = eng.q;
                    c.wrong = wrong_shown;
                    c.score = eng.score;
                    c.nq = l->nq;
                    c.pass_mark = le_pass_mark(l);
                    c.held_bits = show_bits;
                    c.prog_hl = (int8_t)prog_hl;
                    c.prog_arow = (int8_t)prog_arow;
                    c.prog_achord = (int8_t)prog_achord;
                    if (prog_needed) prog_fill_rows(l, c.prog_rows);
                    ui_pic(UI_Y_BODY, UI_BODY_H, lesson_pic, &c);
                    drawn_pic = pk;
                    if (kb) drawn_held = show_bits;
                }
            }
        } else if (page == PG_FREE) {
            if (drawn_pic != 3u) {
                free_ctx_t c;
                c.held_note = held_note;
                c.notes = free_notes;
                c.oct = oct;
                ui_pic(UI_Y_BODY, UI_BODY_H, free_pic, &c);
                drawn_pic = 3u;
            }
        }

        {
            char left[24] = "", *d = left;
            if (page == PG_MENU) ui_cat(left, "LESSON MENU");
            else if (page == PG_LESSON) {
                uint32_t pos = 0, lv = lesson_level_pos(eng.lesson, &pos);
                const le_lesson_t *l = &eng.book->lessons[eng.lesson];
                uint32_t n = EDU_BOOK.levels[lv].count;
                *d++ = 'L';
                d = ui_num(d, (int32_t)(lv + 1u));
                *d++ = ' ';
                d = ui_num(d, (int32_t)(pos + 1u));
                *d++ = '/';
                d = ui_num(d, (int32_t)n);
                *d++ = ' ';
                if (eng.state == LE_ST_CARD) ui_cat(d, "CARD");
                else if (eng.state == LE_ST_QUESTION || eng.state == LE_ST_FEEDBACK) {
                    *d++ = 'Q';
                    d = ui_num(d, (int32_t)(eng.q + 1u));
                    *d++ = '/';
                    ui_num(d, (int32_t)l->nq);
                } else if (eng.state == LE_ST_RESULT) ui_cat(d, "DONE");
                else ui_cat(d, "IDLE");
            } else if (page == PG_FREE) {
                d = ui_cat(d, "FREE PLAY OCT");
                if (oct >= 0) *d++ = ' ';
                d = ui_num(d, (int32_t)oct);
            }
            if (!ui_eq(left, drawn_status)) {
                edu_status(left);
                ui_copy(drawn_status, left, sizeof drawn_status);
            }
        }

        {
            const char *want = "EDUFM-1";
            const char *fl = ui_msg_on(&msg, fm1_ms);
            char shown[24];
            if (page == PG_LESSON) want = eng.book->lessons[eng.lesson].title;
            else if (page == PG_FREE) want = "FREE PLAY";
            ui_copy(shown, fl ? fl : want, sizeof shown);
            if (!ui_eq(shown, drawn_title)) {
                ui_title(UI_Y_PATCH, want, fl, 0);
                ui_copy(drawn_title, shown, sizeof drawn_title);
            }
        }
    }
}
