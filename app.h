/* SPDX-License-Identifier: MPL-2.0 */
/* NOEL-1: a Christmas song player for the M-VAVE FM-1, on fm1-base (on felucca-bsp).
 * This header is the app's half of the contract with the platform (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "NOEL-1"
#define APP_TAGLINE "THIRTY-THREE CHRISTMAS CAROLS"
#define APP_SPLASH_RGB RGB(230, 60, 60)
#define APP_PALETTE 3u                   /* gfx.c PALETTES: 3 red */
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */

/* the store: the settings and the panel calibration (the platform's). The settings are at 0xDA000, not the usual
 * 0xFC000: GOA-1 keeps its grooves there, and a SAVE here would overwrite them */
enum { OBJ_SET, OBJ_PANEL, OBJ_BLE, OBJ_NOBJ };   /* OBJ_BLE: Bluetooth's address and the speakers it knows */
#define APP_STORE_MAP {0xDA000u, 0xDC000u, 0xDE000u}

#define APP_BLE_AT_BOOT (app_bt_on())    /* Bluetooth at power-on: as the settings were saved (off by default) */
int app_bt_on(void);

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the engine, then the saved settings (or the defaults) */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ui_init(void);                  /* the first screen, after the splash */
void app_frame(void);                    /* the UI: input and a redraw, about 60 times a second */
void app_input_only(void);               /* between frames: input only */
void app_say(const char *a, const char *b);   /* a short message on the screen and to a screen reader */

/* the host simulator's checks (host/plat_host.c "expect") */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
