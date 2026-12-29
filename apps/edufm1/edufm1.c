/* SPDX-License-Identifier: GPL-3.0-only */
/* EduFM-1: music theory and ear training on the FM-1. Minimal boot skeleton (plan step 1). */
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

/* the audio ISR: silence for now (the fixed voice arrives in plan step 4) */
static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < 2u * n; i++) out[i] = 0;
}

static void app_main(void)
{
#ifdef DINGHY_HOST
    if (getenv("DINGHY_SPLASH"))
#endif
        splash_play("EduFM-1", "learn by listening");
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(0, 100, 240, &FONT_L, "EDUFM-1", C_WHITE, 1);
    draw_text_box(0, 136, 240, &FONT_S, "LEARN BY LISTENING", UI_GRAY, 1);
    for (;;) platform_poll();
}
