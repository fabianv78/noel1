/* SPDX-License-Identifier: MPL-2.0 */
/* NOEL-1's sound engine: a Christmas song player for the M-VAVE FM-1.
 *
 *   PLAYER  steps through a song's melody and chords (songs.h) at its tempo; the melody on one voice, the
 *           accompaniment from the chords (bass on the one, the chord after it: a waltz in 3/4, a stride in 4/4)
 *   VOICES  twelve two-operator FM voices (or a square for CHIPTUNE): MUSIC BOX, E-PIANO, BELLS, ORGAN, CHIPTUNE
 *   ECHO    a stereo echo on everything, a little apart left and right
 *
 * The UI (app.c) writes the parameters at any time (single 32-bit or 8-bit stores); the render reads them once a
 * block. Notes from the keys go through a small queue (noel_key). Everything is float, as in GOA-1. */
#pragma once
#include <stdint.h>

#define NOEL_FS 44117.647f        /* the FM-1's physical rate (felucca-bsp docs/BOARD_IO.md) */

enum { SND_BOX, SND_EPIANO, SND_BELLS, SND_ORGAN, SND_CHIP, NSOUNDS };
extern const char *const NOEL_SOUND_NAME[NSOUNDS];

typedef struct {
    /* the UI writes these */
    volatile uint8_t song;        /* 0 .. NSONGS-1: read at noel_start */
    volatile uint8_t sound;       /* SND_* */
    volatile float tempo;         /* 0.5 .. 1.5: times the song's own tempo */
    volatile float backing;       /* 0 .. 1: the accompaniment's level */
    volatile float echo;          /* 0 .. 1 */
    volatile int8_t key;          /* -6 .. +6 semitones */
    /* the render writes these, the UI reads them */
    volatile uint8_t playing;
    volatile uint8_t count;       /* the count-in: 3, 2, 1, then 0 while the song itself plays */
    volatile uint8_t ended;       /* set when a song plays to its end (the UI clears it) */
    volatile int16_t mel_note;    /* the melody's sounding note (transposed), -1 none */
    volatile uint32_t tick;       /* the song's position, ticks */
    volatile uint32_t beat;       /* beats since the start (lights blink on it) */
    volatile float level;         /* the output's peak, decaying (the screen's lights) */
} noel_t;
extern noel_t noel;

void noel_init(void);
void noel_start(void);            /* from the top of noel.song */
void noel_start_count(void);      /* the same after a count-in of three seconds */
void noel_stop(void);
void noel_key(int32_t note, int on);   /* a key played live, in the melody's sound */
void noel_render(int32_t *lr, uint32_t n, float gain);
