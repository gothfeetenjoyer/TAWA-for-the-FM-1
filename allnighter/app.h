/* SPDX-License-Identifier: MPL-2.0 */
/* ALL NIGHTER: the app's half of the contract with fm1-base (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "ALL NIGHTER"
#define APP_SPLASH_RGB RGB(0, 0, 0)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 240u)      /* the whole screen drawn at once: the photo under everything (pool) */

/* the store. Never TAWA's offsets (0xB6000..0xDFFFF but the panel's, 0xFC000): a switch between the two firmwares
 * keeps both one's saves. OBJ_PANEL is the unit's calibration, the platform's: the same place as TAWA's. The voices
 * (to come) take 0x93000..0xB3FFF and XDATA1 */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xB4000u, 0xDC000u}

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the engine, then the saved settings (or defaults) */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ui_init(void);                  /* the first screen, after the splash */
void app_frame(void);                    /* the UI: input and a redraw, about 60 times a second */
void app_input_only(void);               /* between frames: input only */
void app_say(const char *a, const char *b);   /* a short message on the screen and to a screen reader */

/* the voices' SysEx (ui/vox.c): a frame from USB the platform does not take; 1 = the app's */
#define APP_SYSEX
int app_sysex(const uint8_t *p, uint32_t n);

/* the host simulator's checks (ui/screen.c app_expect): page, solo, strudel, mutes, kill, bpm, kick, scene, section,
 * vox, vox_free, hitsN, tpTK, gN */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
