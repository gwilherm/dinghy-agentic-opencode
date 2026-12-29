/* SPDX-License-Identifier: GPL-3.0-only */
/* EduFM-1: music theory and ear training on the FM-1. Fixed voice, demo scheduler and keyboard (plan step 4). */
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

static void app_main(void)
{
    uint32_t prev_keys = 0, k;
    uint8_t held_key[27];
    for (k = 0; k < 27u; k++) held_key[k] = 0;
#ifdef DINGHY_HOST
    if (getenv("DINGHY_SPLASH"))
#endif
        splash_play("EduFM-1", "learn by listening");
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(0, 100, 240, &FONT_L, "EDUFM-1", C_WHITE, 1);
    draw_text_box(0, 136, 240, &FONT_S, "LEARN BY LISTENING", UI_GRAY, 1);
    for (;;) {
        uint32_t keys, down, up, base = 53u;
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
            }
            if (((up >> k) & 1u) && held_key[k]) {
                dsp_ring_put(&ev, (uint32_t)held_key[k] << 8);
                held_key[k] = 0;
            }
        }
        demo_step();
    }
}
