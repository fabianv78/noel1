/* SPDX-License-Identifier: MPL-2.0 */
/* NOEL-1's sound engine (noel_dsp.h). Compiled apart at -O2 (fm1.toml o2). */
#include "noel_dsp.h"
#include "fastmath.h"
#include "../songs.h"

#ifdef PLAT_HOST
#define NOEL_POOL
#else
#define NOEL_POOL __attribute__((section(".pool")))   /* big zeroed buffers: fm1-base's POOL region */
#endif

#define FS NOEL_FS
#define INV_FS (1.0f / NOEL_FS)
#define NV 12                     /* voices */

noel_t noel;
const char *const NOEL_SOUND_NAME[NSOUNDS] = {"MUSIC BOX", "E-PIANO", "BELLS", "ORGAN", "CHIPTUNE"};

/* a sound: the modulator's ratio and index (radians, from idx0 to idx1 over idx_s), the envelope, the octave */
typedef struct {
    float ratio, idx0, idx1, idx_s;
    float att_s, dec_s, sus, rel_s;
    float lvl;
    int8_t oct;                   /* the melody's octave shift */
    uint8_t square;
} sound_t;
static const sound_t SOUND[NSOUNDS] = {
    /* ratio idx0  idx1  idx_s  att     dec   sus   rel   lvl   oct sq */
    {3.5f,  1.3f, 0.05f, 0.12f, 0.002f, 0.9f, 0.0f, 0.35f, 0.9f, 12, 0},   /* MUSIC BOX: a bright tine, an octave up */
    {1.0f,  1.9f, 0.35f, 0.45f, 0.003f, 2.4f, 0.0f, 0.25f, 0.8f, 0, 0},    /* E-PIANO: the classic FM piano */
    {1.41f, 2.4f, 0.5f,  1.4f,  0.002f, 3.2f, 0.0f, 0.9f,  0.7f, 0, 0},    /* BELLS: inharmonic, long */
    {2.0f,  0.75f, 0.75f, 1.0f, 0.012f, 9.0f, 1.0f, 0.07f, 0.55f, 0, 0},   /* ORGAN: steady, held */
    {1.0f,  0.0f, 0.0f,  1.0f,  0.002f, 0.7f, 0.55f, 0.05f, 0.7f, 0, 1},   /* CHIPTUNE: a square */
};

enum { ST_OFF, ST_ATT, ST_DEC, ST_REL };
typedef struct {
    float ph_c, ph_m, inc, amp, att_k, dec_k, sus, rel_k, idx, idx_end, idx_k, lvl, pan_l, pan_r;
    int32_t gate;                 /* ticks left before the release (-1: held until noel_key releases it) */
    uint32_t age;
    int16_t note;
    uint8_t st, role, square;
} voice_t;
enum { R_MEL, R_ACC, R_KEY };
static voice_t vc[NV];
static uint32_t age_now;

/* the echo: int16 at 1/8192, 0.37 s a side */
#define DLY_N 16384u
static int16_t dly_l[DLY_N] NOEL_POOL, dly_r[DLY_N] NOEL_POOL;
static struct { uint32_t w; float lp_l, lp_r; } dl;

/* the player */
static struct {
    const song_t *s;
    uint32_t tick, mi, ci, mel_next, chd_next, end;
    float tick_pos;
    uint8_t chord;                /* kind << 4 | root, the chord now */
    volatile uint8_t start_req, stop_req;   /* start_req: 1 at once, 2 after the count-in */
    uint8_t running;
    uint32_t count;               /* samples left of the count-in */
    int32_t mel_voice;
} pl;

/* the keys' notes: a small queue from the UI to the render */
#define KQ 16u
static volatile uint32_t kq_w, kq_r;
static volatile int16_t kq[KQ];   /* note, + 256 when on */

static inline float decay_k(float seconds) { return fm_expf(-INV_FS / fm_maxf(seconds, 1e-4f)); }
static inline float hz_note(float n) { return 440.0f * fm_exp2f((n - 69.0f) * (1.0f / 12.0f)); }

void noel_init(void)
{
    uint32_t i;
    for (i = 0; i < NV; i++)
        vc[i].st = ST_OFF;
    noel.song = 0;
    noel.sound = SND_BOX;
    noel.tempo = 1.0f;
    noel.backing = 0.7f;
    noel.echo = 0.35f;
    noel.key = 0;
    noel.playing = 0;
    noel.mel_note = -1;
    pl.mel_voice = -1;
}

void noel_start(void) { pl.start_req = 1; }
void noel_start_count(void) { pl.start_req = 2; }
void noel_stop(void) { pl.stop_req = 1; }

void noel_key(int32_t note, int on)
{
    uint32_t w = kq_w;
    if (w - kq_r >= KQ)
        return;
    kq[w % KQ] = (int16_t)(note + (on ? 256 : 0));
    kq_w = w + 1u;
}

/* a free voice, or the oldest one releasing, or the oldest of all */
static int32_t voice_get(void)
{
    int32_t i, best = -1;
    uint32_t oldest = 0;
    for (i = 0; i < NV; i++)
        if (vc[i].st == ST_OFF)
            return i;
    for (i = 0; i < NV; i++)
        if (vc[i].st == ST_REL && age_now - vc[i].age >= oldest) {
            oldest = age_now - vc[i].age;
            best = i;
        }
    if (best >= 0)
        return best;
    for (i = 0; i < NV; i++)
        if (vc[i].role != R_MEL && age_now - vc[i].age >= oldest) {
            oldest = age_now - vc[i].age;
            best = i;
        }
    return best >= 0 ? best : 0;
}

static int32_t note_on(int32_t note, float lvl, int32_t gate, uint8_t role, float pan)
{
    const sound_t *s = &SOUND[noel.sound % NSOUNDS];
    int32_t i = voice_get();
    voice_t *v = &vc[i];
    float f = hz_note((float)note);
    v->ph_c = v->ph_m = 0.0f;
    v->inc = f * INV_FS;
    v->amp = 0.0f;
    v->att_k = INV_FS / fm_maxf(s->att_s, 1e-4f);
    v->dec_k = decay_k(s->dec_s);
    v->sus = s->sus;
    v->rel_k = decay_k(s->rel_s);
    v->idx = s->idx0 * (1.0f / FM_TWO_PI);
    v->idx_end = s->idx1 * (1.0f / FM_TWO_PI);
    v->idx_k = decay_k(s->idx_s);
    v->lvl = lvl * s->lvl * (1.0f - 0.25f * fm_clampf((float)(note - 72) * (1.0f / 24.0f), 0.0f, 1.0f));
    v->pan_l = 0.5f - 0.35f * pan;
    v->pan_r = 0.5f + 0.35f * pan;
    v->gate = gate;
    v->age = age_now++;
    v->note = (int16_t)note;
    v->role = role;
    v->square = s->square;
    v->st = ST_ATT;
    return i;
}

static void release(int32_t i)
{
    if (i >= 0 && vc[i].st != ST_OFF)
        vc[i].st = ST_REL;
}

static void all_release(void)
{
    uint32_t i;
    for (i = 0; i < NV; i++)
        release((int32_t)i);
    pl.mel_voice = -1;
    noel.mel_note = -1;
}

/* the chord's notes: kind << 4 | root; the third, fifth (or the seventh) around G3 .. F#4 */
static void chord_notes(uint8_t c, int32_t *out)
{
    static const int8_t IV[3][3] = {{0, 4, 7}, {0, 3, 7}, {4, 7, 10}};
    int32_t k = (c >> 4) % 3, r = (c & 15) + noel.key, j;
    for (j = 0; j < 3; j++) {
        int32_t n = r + IV[k][j];
        while (n < 55)
            n += 12;
        while (n >= 67)
            n -= 12;
        out[j] = n;
    }
}

static int32_t bass_note(uint8_t c, int32_t fifth)
{
    int32_t n = (c & 15) + noel.key + (fifth ? 7 : 0);
    while (n < 43)
        n += 12;
    while (n >= 55)
        n -= 12;
    return n;
}

/* one tick of the song */
static void song_tick(void)
{
    const song_t *s = pl.s;
    uint32_t t = pl.tick, tpb = SONG_TPB;
    uint32_t i;
    const sound_t *snd = &SOUND[noel.sound % NSOUNDS];
    float back = fm_clampf(noel.backing, 0.0f, 1.0f);

    for (i = 0; i < NV; i++)                       /* the gates */
        if (vc[i].st != ST_OFF && vc[i].st != ST_REL && vc[i].gate > 0 && --vc[i].gate == 0) {
            vc[i].st = ST_REL;
            if ((int32_t)i == pl.mel_voice)
                noel.mel_note = -1;
        }
    if (t < pl.end) {
        while (pl.ci < s->nchd && t >= pl.chd_next) {   /* the chord */
            pl.chord = s->chd[pl.ci].note;
            pl.chd_next += s->chd[pl.ci].dur;
            pl.ci++;
        }
        if (pl.mi < s->nmel && t >= pl.mel_next) {      /* the melody */
            const song_ev_t *e = &s->mel[pl.mi];
            if (e->note) {
                int32_t n = (int32_t)e->note + noel.key, g = (int32_t)e->dur;
                g = snd->sus > 0.0f ? (g * 7 + 3) / 8 : g + (int32_t)tpb;   /* held sounds: a breath between */
                if (g < 1)
                    g = 1;
                pl.mel_voice = note_on(n + snd->oct, 1.0f, g, R_MEL, 0.0f);
                noel.mel_note = (int16_t)n;
            } else {
                release(pl.mel_voice);
                pl.mel_voice = -1;
                noel.mel_note = -1;
            }
            pl.mel_next += e->dur;
            pl.mi++;
        }
        if (t >= s->pickup && (t - s->pickup) % tpb == 0u) {   /* the beat: the accompaniment */
            uint32_t b = ((t - s->pickup) / tpb) % s->meter;
            int32_t cn[3], j;
            noel.beat++;
            if (back > 0.001f) {
                if (b == 0u || (s->meter == 4u && b == 2u)) {
                    int32_t g = s->meter == 3u ? (int32_t)tpb : (int32_t)(tpb * 7u / 4u);
                    note_on(bass_note(pl.chord, b == 2u), 0.55f * back, g, R_ACC, -0.2f);
                } else {
                    chord_notes(pl.chord, cn);
                    for (j = 0; j < 3; j++)
                        note_on(cn[j], 0.2f * back, (int32_t)(tpb * 3u / 4u), R_ACC, 0.15f * (float)(j - 1));
                }
            }
        }
    } else if (t == pl.end) {
        release(pl.mel_voice);
        pl.mel_voice = -1;
        noel.mel_note = -1;
        if (back > 0.001f)                         /* the last chord, rung out */
            note_on(bass_note(pl.chord, 0), 0.5f * back, (int32_t)(tpb * 2u), R_ACC, -0.2f);
    } else if (t >= pl.end + tpb * 3u) {
        pl.running = 0;
        noel.playing = 0;
        noel.ended = 1;
        all_release();
        return;
    }
    pl.tick++;
    noel.tick = pl.tick;
}

/* one sample of the count-in: on each second the melody's first note, short, to find the pitch by. Its key stays lit */
#define COUNT_S 3u
#define COUNT_FS 44118u           /* a second, samples */
static void count_tick(void)
{
    uint32_t in = pl.count % COUNT_FS, i = 0;
    if (in == 0u) {
        while (i + 1u < pl.s->nmel && !pl.s->mel[i].note)
            i++;
        noel.count = (uint8_t)(pl.count / COUNT_FS);
        noel.mel_note = (int16_t)((int32_t)pl.s->mel[i].note + noel.key);
        pl.mel_voice = note_on(noel.mel_note + SOUND[noel.sound % NSOUNDS].oct, 0.6f, -1, R_MEL, 0.0f);
    } else if (in == COUNT_FS * 3u / 4u) {
        release(pl.mel_voice);
        pl.mel_voice = -1;
    }
    if (--pl.count == 0u) {
        noel.count = 0;
        noel.mel_note = -1;
    }
}

static inline float square(float ph, float dt)   /* polyBLEP */
{
    float t = ph - fm_floorf(ph), y = t < 0.5f ? 1.0f : -1.0f, u;
    if (t < dt) {
        u = t / dt;
        y += u + u - u * u - 1.0f;
    } else if (t > 1.0f - dt) {
        u = (t - 1.0f) / dt;
        y -= u * u + u + u + 1.0f;
    }
    if (t >= 0.5f && t < 0.5f + dt) {
        u = (t - 0.5f) / dt;
        y -= u + u - u * u - 1.0f;
    } else if (t < 0.5f && t > 0.5f - dt) {
        u = (t - 0.5f) / dt;
        y += u * u + u + u + 1.0f;
    }
    return y;
}

void noel_render(int32_t *lr, uint32_t n, float gain)
{
    uint32_t i, k;
    float tick_len, peak = 0.0f, mix = fm_clampf(noel.echo, 0.0f, 1.0f), fb = 0.25f + 0.35f * mix;
    const sound_t *snd = &SOUND[noel.sound % NSOUNDS];

    /* the requests */
    if (pl.stop_req) {
        pl.stop_req = 0;
        pl.running = 0;
        pl.count = 0;
        noel.count = 0;
        noel.playing = 0;
        all_release();
    }
    if (pl.start_req) {
        pl.count = pl.start_req == 2u ? COUNT_S * COUNT_FS : 0u;
        noel.count = pl.count ? COUNT_S : 0u;
        pl.start_req = 0;
        all_release();
        pl.s = &SONGS[noel.song % NSONGS];
        pl.tick = pl.mi = pl.ci = 0;
        pl.mel_next = pl.chd_next = 0;
        pl.end = pl.s->ticks;
        pl.chord = pl.s->chd[0].note;
        pl.tick_pos = 0.0f;
        pl.running = 1;
        noel.tick = 0;
        noel.beat = 0;
        noel.ended = 0;
        noel.playing = 1;
    }
    while (kq_r != kq_w) {                         /* the keys */
        int32_t q = kq[kq_r % KQ], note = q & 255;
        kq_r = kq_r + 1u;
        if (q & 256)
            note_on(note + snd->oct, 0.9f, -1, R_KEY, 0.1f);
        else
            for (k = 0; k < NV; k++)
                if (vc[k].role == R_KEY && vc[k].note == note + snd->oct && vc[k].st != ST_REL && vc[k].st != ST_OFF)
                    vc[k].st = ST_REL;
    }
    tick_len = pl.s ? FS * 60.0f / ((float)pl.s->bpm * fm_clampf(noel.tempo, 0.5f, 1.5f) * (float)SONG_TPB) : 1e9f;

    for (i = 0; i < n; i++) {
        float L = 0.0f, R = 0.0f, wl, wr;
        uint32_t rd;
        if (pl.count) {
            count_tick();
        } else if (pl.running) {
            pl.tick_pos -= 1.0f;
            if (pl.tick_pos <= 0.0f) {
                pl.tick_pos += tick_len;
                song_tick();
            }
        }
        for (k = 0; k < NV; k++) {
            voice_t *v = &vc[k];
            float o;
            if (v->st == ST_OFF)
                continue;
            switch (v->st) {
            case ST_ATT:
                v->amp += v->att_k;
                if (v->amp >= 1.0f) {
                    v->amp = 1.0f;
                    v->st = ST_DEC;
                }
                break;
            case ST_DEC:
                v->amp = v->sus + (v->amp - v->sus) * v->dec_k;
                if (v->sus <= 0.0f && v->amp < 0.0005f)
                    v->st = ST_OFF;
                break;
            default:
                v->amp *= v->rel_k;
                if (v->amp < 0.0005f)
                    v->st = ST_OFF;
                break;
            }
            if (v->square) {
                o = 0.5f * square(v->ph_c, v->inc);
            } else {
                o = fm_sin_turns(v->ph_c + v->idx * fm_sin_turns(v->ph_m));
                v->idx = v->idx_end + (v->idx - v->idx_end) * v->idx_k;
                v->ph_m += v->inc * SOUND[noel.sound % NSOUNDS].ratio;
                if (v->ph_m >= 1.0f)
                    v->ph_m -= fm_floorf(v->ph_m);
            }
            v->ph_c += v->inc;
            if (v->ph_c >= 1.0f)
                v->ph_c -= 1.0f;
            o *= v->amp * v->lvl;
            L += o * v->pan_l;
            R += o * v->pan_r;
        }
        /* the echo: left 0.33 s, right 0.25 s, darkened, crossed a little */
        rd = (dl.w - 14560u) & (DLY_N - 1u);
        wl = (float)dly_l[rd] * (1.0f / 8192.0f);
        rd = (dl.w - 11030u) & (DLY_N - 1u);
        wr = (float)dly_r[rd] * (1.0f / 8192.0f);
        dl.lp_l += 0.35f * (wl - dl.lp_l);
        dl.lp_r += 0.35f * (wr - dl.lp_r);
        {
            float in_l = L + fb * (0.75f * dl.lp_l + 0.25f * dl.lp_r), in_r = R + fb * (0.75f * dl.lp_r + 0.25f * dl.lp_l);
            dly_l[dl.w & (DLY_N - 1u)] = (int16_t)(fm_clampf(in_l, -3.9f, 3.9f) * 8192.0f);
            dly_r[dl.w & (DLY_N - 1u)] = (int16_t)(fm_clampf(in_r, -3.9f, 3.9f) * 8192.0f);
        }
        dl.w++;
        L += mix * 0.6f * dl.lp_l;
        R += mix * 0.6f * dl.lp_r;
        L = fm_tanhf(L * 1.35f);
        R = fm_tanhf(R * 1.35f);
        peak = fm_maxf(peak, fm_maxf(fm_fabsf(L), fm_fabsf(R)));
        lr[2u * i] = (int32_t)(L * gain);
        lr[2u * i + 1u] = (int32_t)(R * gain);
    }
    dl.lp_l = fm_flush(dl.lp_l);
    dl.lp_r = fm_flush(dl.lp_r);
    noel.level = fm_maxf(peak, noel.level * 0.85f);
}
