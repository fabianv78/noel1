/* SPDX-License-Identifier: MPL-2.0 */
/* NOEL-1: the app. The panel, the screen, the settings; the sound is dsp/noel_dsp.c, the songs songs.h.
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope.
 *
 *   PLAY            play / stop the song              MASTER     volume
 *   PRESET          the song, 1 .. 33                  ALGO       tempo, 50 .. 150 %
 *   OCT- / OCT+     the song before / after            K1         SOUND: music box, e-piano, bells, organ, chiptune
 *   SEQ             ONE song, ALL songs, or LOOP one   K2         BACKING: the accompaniment's level
 *   keys            play along (the melody's note      K3         KEY: -6 .. +6 semitones
 *                   lights up on the keys)             K4         ECHO
 *   REC             the song from the beginning        ARP        the same after a count-in: 3, 2, 1
 *   SAVE            keep the settings                  HOME       stop
 */
#include "fastmath.h"
#include "dsp/noel_dsp.h"
#include "songs.h"
#include "title_font.h"                  /* made by tools/make_title_font.py */

/* --------------------------------------------------------------- settings --- */
enum { M_ONE, M_ALL, M_LOOP, NMODES };
static const char *const MODE_NAME[NMODES] = {"ONE SONG", "ALL SONGS", "LOOP"};
#define SET_MAGIC 0x4E4F454Cu            /* "NOEL" */
typedef struct {
    uint32_t magic;
    uint8_t song, sound, backing, echo;  /* backing, echo: 0 .. 20 */
    int8_t key;                          /* -6 .. +6 */
    uint8_t tempo;                       /* 10 .. 30: x 5 % */
    uint8_t mode, rsv;
} set_t;
static set_t set, saved;
static volatile uint8_t panic;

static void apply(void)
{
    noel.sound = set.sound;
    noel.backing = (float)set.backing * (1.0f / 20.0f);
    noel.echo = (float)set.echo * (1.0f / 20.0f);
    noel.key = set.key;
    noel.tempo = (float)set.tempo * 0.05f;
}

static void set_defaults(void)
{
    set.magic = SET_MAGIC;
    set.song = 0;
    set.sound = SND_BOX;
    set.backing = 14;
    set.echo = 7;
    set.key = 0;
    set.tempo = 20;
    set.mode = M_ALL;
}

static void set_check(void)
{
    set.song %= NSONGS;
    set.sound %= NSOUNDS;
    set.backing = (uint8_t)clamp(set.backing, 0, 20);
    set.echo = (uint8_t)clamp(set.echo, 0, 20);
    set.key = (int8_t)clamp(set.key, -6, 6);
    set.tempo = (uint8_t)clamp(set.tempo, 10, 30);
    set.mode %= NMODES;
}

static int dirty(void)
{
    const uint8_t *a = (const uint8_t *)&set, *b = (const uint8_t *)&saved;
    uint32_t i;
    for (i = 0; i < sizeof set; i++)
        if (a[i] != b[i])
            return 1;
    return 0;
}

void app_init(void)
{
    noel_init();
    if (plat_store_load(OBJ_SET, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC)
        set_defaults();
    set_check();
    saved = set;
    apply();
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    if (panic) {
        uint32_t i;
        for (i = 0; i < 2u * n; i++)
            lr[i] = 0;
        return;
    }
    noel_render(lr, n, (float)master_q12 * (8300000.0f / 4096.0f));
}

void app_panic(void)
{
    panic = 1;
    noel_stop();
}

/* --------------------------------------------------------------------- UI --- */
#define NFLAKES 64
static struct {
    char msg[2][24];
    uint32_t msg_until;
    uint32_t btn, keys;
    uint8_t r_head, r_scene, r_ctl;
    uint32_t turned_at[4];
    uint32_t scene_at, last_ms;
    int32_t shown_sec;
    uint8_t shown_play, shown_dirty;
    struct { int16_t x, y; uint8_t sp, sz; int8_t dr; } fl[NFLAKES];
    uint32_t seed;
} ui;

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}
static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}
static void time_text(uint32_t s, char *b)   /* m:ss */
{
    int_text((int32_t)(s / 60u), b);
    while (*b)
        b++;
    *b++ = ':';
    *b++ = (char)('0' + (s % 60u) / 10u);
    *b++ = (char)('0' + s % 10u);
    *b = 0;
}
static uint32_t rnd(void)
{
    ui.seed = ui.seed * 1664525u + 1013904223u;
    return ui.seed >> 8;
}

/* add a title to a text for the screen reader, which takes plain ASCII: the umlauts as two letters */
static void say_cat(char *t, const char *s, uint32_t cap)
{
    uint32_t n = 0;
    while (t[n])
        n++;
    for (; *s && n + 3u < cap; s++) {
        uint8_t c = (uint8_t)*s;
        if (c < 127u) {
            t[n++] = (char)c;
            continue;
        }
        t[n++] = c == 0xE4u ? 'a' : c == 0xF6u ? 'o' : c == 0xFCu ? 'u' : 's';    /* ae, oe, ue, ss */
        t[n++] = c == 0xDFu ? 's' : 'e';
    }
    t[n] = 0;
}

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1100u;
    ui.r_head = 1;
    if (ann_on()) {
        t[0] = 0;
        say_cat(t, ui.msg[0], sizeof t);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            say_cat(t, ui.msg[1], sizeof t);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

static const song_t *cur_song(void) { return &SONGS[set.song % NSONGS]; }

static uint32_t song_secs(uint32_t ticks)
{
    float bpm = (float)cur_song()->bpm * (float)set.tempo * 0.05f;
    return (uint32_t)((float)ticks * 60.0f / (bpm * (float)SONG_TPB));
}

enum { P_STOP, P_NOW, P_COUNT };         /* P_COUNT: after the count-in */
static void play(int how)
{
    if (how != P_STOP) {
        noel.song = set.song;
        if (how == P_COUNT)
            noel_start_count();
        else
            noel_start();
    } else {
        noel_stop();
    }
    ui.r_head = ui.r_scene = 1;
}

static void song_to(int32_t s, int keep_playing)
{
    char t[8];
    s %= (int32_t)NSONGS;
    if (s < 0)
        s += NSONGS;
    set.song = (uint8_t)s;
    int_text(s + 1, t);
    if (keep_playing)                    /* (in the count-in: the new song gets its own) */
        play(noel.count ? P_COUNT : P_NOW);
    ui.r_head = ui.r_scene = 1;
    if (ann_on())
        app_say("SONG", SONGS[s].title);
}

/* the four controls */
enum { K_SOUND, K_BACK, K_KEY, K_ECHO };
static const char *const CTL_NAME[4] = {"SOUND", "BACKING", "KEY", "ECHO"};

static void ctl_text(uint32_t k, char *t)
{
    t[0] = 0;
    if (k == K_SOUND)
        text_cat(t, NOEL_SOUND_NAME[set.sound]);
    else if (k == K_BACK)
        int_text(set.backing * 5, t);
    else if (k == K_KEY) {
        if (set.key > 0)
            t[0] = '+', t[1] = 0;
        int_text(set.key, t + (set.key > 0));
    } else
        int_text(set.echo * 5, t);
}

static void ctl_turn(uint32_t k, int32_t e)
{
    char t[16];
    if (k == K_SOUND)
        set.sound = (uint8_t)((set.sound + (uint32_t)(e > 0 ? 1 : NSOUNDS - 1)) % NSOUNDS);
    else if (k == K_BACK)
        set.backing = (uint8_t)clamp(set.backing + e, 0, 20);
    else if (k == K_KEY)
        set.key = (int8_t)clamp(set.key + e, -6, 6);
    else
        set.echo = (uint8_t)clamp(set.echo + e, 0, 20);
    apply();
    ui.r_ctl = ui.r_head = 1;
    ctl_text(k, t);
    if (ann_on())
        app_say(CTL_NAME[k], t);
}

static void input(void)
{
    uint32_t btn = plat_buttons(), keys = plat_keys(), pressed = btn & ~ui.btn, k;
    int32_t e;

    if (pressed >> B_PLAY & 1u) {
        play(!noel.playing);
        app_say(noel.playing ? "STOP" : "PLAY", noel.playing ? "" : cur_song()->title);
    }
    if (pressed >> B_REC & 1u) {
        play(P_NOW);
        app_say("RESTART", cur_song()->title);
    }
    if (pressed >> B_ARP & 1u) {
        play(P_COUNT);
        app_say("COUNT-IN", cur_song()->title);
    }
    if (pressed >> B_HOME & 1u && noel.playing) {
        play(0);
        app_say("STOP", "");
    }
    if (pressed >> B_SEQ & 1u) {
        set.mode = (uint8_t)((set.mode + 1u) % NMODES);
        ui.r_head = ui.r_ctl = 1;
        app_say("PLAY", MODE_NAME[set.mode]);
    }
    if (pressed >> B_OCTDN & 1u)
        song_to((int32_t)set.song - 1, noel.playing);
    if (pressed >> B_OCTUP & 1u)
        song_to((int32_t)set.song + 1, noel.playing);
    if (pressed >> B_SAVE & 1u) {
        if (plat_store_save(OBJ_SET, &set, sizeof set) == 0) {
            saved = set;
            app_say("SAVED", "");
        } else {
            app_say("SAVE", "FAILED");
        }
        ui.r_head = 1;
    }

    /* the keys: play along, in the song's sound */
    for (k = 0; k < NKEYS; k++) {
        uint32_t now = keys >> k & 1u, was = ui.keys >> k & 1u;
        if (now != was)
            noel_key(53 + (int32_t)k, (int)now);
    }

    /* the encoders */
    if ((e = plat_enc(EN_PRESET)) != 0)
        song_to((int32_t)set.song + e, noel.playing);
    if ((e = plat_enc(EN_ALGO)) != 0) {
        char t[8];
        set.tempo = (uint8_t)clamp(set.tempo + e, 10, 30);
        apply();
        ui.r_head = ui.r_scene = 1;
        int_text(set.tempo * 5, t);
        text_cat(t, "%");
        app_say("TEMPO", t);
    }
    for (k = 0; k < 4u; k++) {
        if ((e = plat_enc(EN_K1 + (int)k)) == 0)
            continue;
        ui.turned_at[k] = plat_ms();
        ctl_turn(k, e);
    }
    ui.btn = btn;
    ui.keys = keys;
}

static void lights(void)
{
    uint32_t lit = 0, dimb, lk = 0;
    int32_t n = noel.mel_note;
    if (set.mode != M_ONE)
        lit |= 1u << B_SEQ;
    if (noel.count)
        lit |= 1u << B_ARP;
    if (dirty())
        lit |= 1u << B_SAVE;
    if (noel.playing && (noel.beat & 1u))
        lit |= LED_PLAY_GREEN;
    dimb = ((1u << NB) - 1u) | (noel.playing ? LED_PLAY_GREEN : 0u);
    if (n >= 53 && n < 53 + NKEYS)       /* the melody's note on the keys: play along */
        lk |= 1u << (n - 53);
    plat_lights(lit, lk, dimb, 0, 1);
}

/* ------------------------------------------------------------------ screen --- */
#define SKY RGB(10, 16, 44)
#define SNOW RGB(235, 242, 255)
#define GROUND RGB(205, 218, 240)
#define TREE RGB(30, 130, 70)
#define TREE_D RGB(20, 95, 52)
#define TRUNK RGB(110, 70, 40)
#define GOLD RGB(255, 205, 70)

static void draw_head(void)
{
    char t[24];
    int32_t x;
    cv_begin(240, 30, C_BLACK);
    if (plat_ms() < ui.msg_until) {
        x = cv_text(8, 6, &FONT_B, ui.msg[0], C_WHITE);
        cv_text(x + 8, 6, &FONT_TITLE, ui.msg[1], C_HI);
    } else {
        char nn[8];
        t[0] = 0;
        int_text(set.song + 1, nn);
        text_cat(t, nn);
        text_cat(t, "/");
        int_text(NSONGS, nn);
        text_cat(t, nn);
        x = cv_text(8, 6, &FONT_B, t, dirty() ? C_AMB : C_HI);
        cv_text(x + 10, 10, &FONT_XS, MODE_NAME[set.mode], C_GRAY);
        int_text(set.tempo * 5, t);
        text_cat(t, "%");
        x = 232 - text_w(&FONT_XS, t);
        cv_text(x, 10, &FONT_XS, t, C_WHITE);
        cv_text(x - 4 - text_w(&FONT_XS, "TEMPO"), 10, &FONT_XS, "TEMPO", C_GRAY);
    }
    if (noel.playing) {                  /* a small triangle at the left edge while it plays */
        int32_t r;
        for (r = 0; r < 9; r++)
            cv_rect(0, 10 + r, r < 5 ? r + 1 : 9 - r, 1, C_HI);
    }
    cv_rect(0, 29, 240, 1, C_LINE);
    cv_blit(0, 0);
}

/* the night: snow falling, a tree with its lights on the beat, the song's title, how far it has played */
#define SH 120
static void snow_step(uint32_t dt)
{
    uint32_t i;
    for (i = 0; i < NFLAKES; i++) {
        int32_t y = ui.fl[i].y + (int32_t)(ui.fl[i].sp * dt);   /* y in 1/16 px */
        int32_t x = ui.fl[i].x + ui.fl[i].dr * (int32_t)dt / 8;
        if (y >= (SH - 12) * 16 || ui.fl[i].sp == 0) {
            y = -(int32_t)(rnd() % 400u);
            x = (int32_t)(rnd() % (240u * 16u));
            ui.fl[i].sp = (uint8_t)(1u + rnd() % 3u);
            ui.fl[i].sz = (uint8_t)(rnd() % 3u == 0u ? 2u : 1u);
            ui.fl[i].dr = (int8_t)((int32_t)(rnd() % 5u) - 2);
        }
        if (x < 0)
            x += 240 * 16;
        if (x >= 240 * 16)
            x -= 240 * 16;
        ui.fl[i].x = (int16_t)x;
        ui.fl[i].y = (int16_t)y;
    }
}

static void draw_tree(int32_t cx, int32_t top)
{
    static const int8_t LX[11] = {-6, 7, -12, 4, 14, -17, -4, 10, -22, 2, 21};
    static const int8_t LY[11] = {14, 20, 30, 34, 40, 50, 55, 60, 70, 74, 76};
    static const uint16_t LC[4] = {RGB(255, 70, 60), GOLD, RGB(90, 160, 255), RGB(255, 255, 255)};
    int32_t r, i;
    for (r = 0; r < 80; r++) {           /* three tiers */
        int32_t tier = r < 28 ? r : r < 54 ? r - 16 : r - 30, w = 4 + tier * 3 / 4 * 2;
        int32_t edge = r == 27 || r == 53 || r == 79;   /* each tier's hem a shade darker */
        cv_rect(cx - w / 2, top + 6 + r, w, 1, edge ? TREE_D : TREE);
        cv_rect(cx - w / 2, top + 6 + r, w / 4, 1, TREE_D);
    }
    cv_rect(cx - 5, top + 86, 10, 10, TRUNK);
    cv_rect(cx - 1, top - 1, 3, 11, GOLD);   /* the star */
    cv_rect(cx - 5, top + 3, 11, 3, GOLD);
    cv_rect(cx - 3, top + 1, 7, 7, GOLD);
    for (i = 0; i < 11; i++) {
        uint16_t c = LC[(uint32_t)(i + (int32_t)noel.beat) % 4u];
        if (!noel.playing)
            c = LC[(uint32_t)i % 4u];
        cv_rect(cx + LX[i] - 2, top + 6 + LY[i] - 2, 4, 4, c);
    }
}

static void draw_scene(void)
{
    const song_t *s = cur_song();
    char t[24];
    uint32_t i, el, tot;
    int32_t x, w;
    cv_begin(240, SH, SKY);
    for (i = 0; i < NFLAKES; i++) {      /* the snow behind */
        if (ui.fl[i].sz == 1u && ui.fl[i].y >= 0)
            cv_rect(ui.fl[i].x / 16, ui.fl[i].y / 16, 1, 1, RGB(185, 198, 230));
    }
    draw_tree(200, 8);
    cv_rect(0, SH - 12, 240, 12, GROUND);   /* the ground, a little uneven */
    for (x = 0; x < 240; x += 6)
        cv_rect(x, SH - 13 - (int32_t)((x * 7 / 6) % 3), 6, 2, GROUND);
    cv_text(10, 6, &FONT_TITLE, s->title, C_WHITE);
    if (s->title2[0])
        cv_text(10, 26, &FONT_TITLE, s->title2, C_WHITE);
    cv_text(10, s->title2[0] ? 48 : 28, &FONT_XS, s->credit, RGB(150, 165, 200));
    /* how far: a bar and the time */
    tot = song_secs(s->ticks);
    el = noel.playing && noel.song == set.song ? song_secs(noel.tick) : 0u;
    if (el > tot)
        el = tot;
    {
        char a[12], b[12];
        time_text(el, a);
        time_text(tot, b);
        t[0] = 0;
        text_cat(t, a);
        text_cat(t, " / ");
        text_cat(t, b);
    }
    if (noel.count) {                    /* the count-in, big, in their place */
        int_text(noel.count, t);
        x = cv_text(10, 66, &FONT_L, t, GOLD);
        cv_text(x + 10, 76, &FONT_B, "GET READY", C_WHITE);
    } else {
        cv_text(10, 72, &FONT_XS, t, noel.playing ? C_WHITE : RGB(150, 165, 200));
        w = 150;
        cv_rect(10, 92, w, 3, RGB(40, 52, 90));
        cv_rect(10, 92, tot ? (int32_t)(el * (uint32_t)w / tot) : 0, 3, C_HI);
    }
    for (i = 0; i < NFLAKES; i++) {      /* the snow in front */
        if (ui.fl[i].sz == 2u && ui.fl[i].y >= 0)
            cv_rect(ui.fl[i].x / 16, ui.fl[i].y / 16, 2, 2, SNOW);
    }
    cv_blit(0, 30);
}

static void draw_ctl(void)
{
    char t[16];
    uint32_t i, now = plat_ms();
    cv_begin(240, 90, C_BLACK);
    cv_rect(0, 0, 240, 1, C_LINE);
    for (i = 0; i < 4u; i++) {
        int32_t x = 4 + (int32_t)i * 59, lit = ui.turned_at[i] && now - ui.turned_at[i] < 500u, wv, w = 52;
        cv_text(x + 2, 10, &FONT_XS, CTL_NAME[i], lit ? C_WHITE : C_GRAY);
        ctl_text(i, t);
        if (i == K_SOUND) {              /* the sound's name, on two lines if it needs them */
            const char *n = NOEL_SOUND_NAME[set.sound];
            const char *sp = n;
            while (*sp && *sp != ' ' && *sp != '-')
                sp++;
            if (text_w(&FONT_B, n) > 56 && *sp) {
                char a[12];
                uint32_t j;
                for (j = 0; n + j < sp && j < 11u; j++)
                    a[j] = n[j];
                a[j] = 0;
                cv_text(x + 2, 30, &FONT_B, a, C_HI);
                cv_text(x + 2, 48, &FONT_B, *sp == ' ' ? sp + 1 : sp, C_HI);
                continue;
            }
            cv_text(x + 2, 30, &FONT_B, n, C_HI);
            continue;
        }
        cv_text(x + 2, 30, &FONT_B, t, C_HI);
        wv = i == K_KEY ? (set.key + 6) * w / 12 : (i == K_BACK ? set.backing : set.echo) * w / 20;
        cv_rect(x + 2, 56, w, 4, C_LINE);
        if (i == K_KEY) {
            cv_rect(x + 2 + w / 2, 54, 1, 8, C_GRAY);
            cv_rect(x + 2 + wv - 1, 54, 3, 8, lit ? C_WHITE : C_HI);
        } else {
            cv_rect(x + 2, 56, wv, 4, lit ? C_WHITE : C_HI);
        }
    }
    cv_text(8, 70, &FONT_XS, "REC: RESTART   ARP: COUNT-IN   SEQ: MODE", C_DIM);
    cv_blit(0, 150);
}

static void speak(void)
{
    char t[64];
    if (ann_on() && ann_where()) {
        t[0] = 0;
        text_cat(t, APP_NAME ". ");
        say_cat(t, cur_song()->title, sizeof t);
        text_cat(t, noel.playing ? ". PLAYING" : ". STOPPED");
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

void app_input_only(void) { input(); }

void app_ui_init(void)
{
    uint32_t i;
    palette_set(APP_PALETTE);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.seed = 0x2512u;
    for (i = 0; i < NFLAKES; i++) {      /* the snow, already falling */
        ui.fl[i].sp = 0;
        snow_step(0);
    }
    for (i = 0; i < NFLAKES; i++)
        ui.fl[i].y = (int16_t)(rnd() % ((SH - 14) * 16u));
    ui.shown_sec = -1;
    ui.last_ms = plat_ms();
    ui.r_head = ui.r_scene = ui.r_ctl = 1;
}

void app_frame(void)
{
    static uint32_t lit_until, msg_on;
    uint32_t now = plat_ms(), k;
    input();
    speak();
    lights();
    if (noel.ended) {                    /* a song played to its end: the next, again, or stop */
        noel.ended = 0;
        if (set.mode == M_ALL) {
            song_to((int32_t)set.song + 1, 1);
            app_say("NEXT", cur_song()->title);
        } else if (set.mode == M_LOOP) {
            play(1);
        } else {
            app_say("THE END", "MERRY CHRISTMAS");
        }
        ui.r_head = ui.r_scene = 1;
    }
    if (noel.playing != ui.shown_play) {
        ui.shown_play = noel.playing;
        ui.r_head = ui.r_scene = 1;
    }
    if ((uint8_t)dirty() != ui.shown_dirty) {
        ui.shown_dirty = (uint8_t)dirty();
        ui.r_head = 1;
    }
    for (k = 0; k < 4u; k++)             /* a knob's light goes out */
        if (ui.turned_at[k] && now - ui.turned_at[k] < 600u && now > lit_until)
            lit_until = ui.turned_at[k] + 500u;
    if (lit_until && now >= lit_until) {
        lit_until = 0;
        ui.r_ctl = 1;
    }
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui.r_head = 1;
    }
    if (ui.msg_until != msg_on) {
        msg_on = ui.msg_until;
        ui.r_head = 1;
    }
    if (now - ui.scene_at >= 50u) {      /* the snow: 20 frames a second */
        snow_step(now - ui.last_ms > 200u ? 50u : now - ui.last_ms);
        ui.last_ms = now;
        ui.scene_at = now;
        ui.r_scene = 1;
    }
    if (ui.r_head) {
        ui.r_head = 0;
        draw_head();
    }
    if (ui.r_scene) {
        ui.r_scene = 0;
        draw_scene();
    }
    if (ui.r_ctl) {
        ui.r_ctl = 0;
        draw_ctl();
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "playing"))
        *got = noel.playing;
    else if (!strcmp(what, "count"))
        *got = noel.count;
    else if (!strcmp(what, "song"))
        *got = set.song;
    else if (!strcmp(what, "sound"))
        *got = set.sound;
    else if (!strcmp(what, "mode"))
        *got = set.mode;
    else if (!strcmp(what, "tempo"))
        *got = set.tempo * 5;
    else if (!strcmp(what, "key"))
        *got = set.key;
    else if (!strcmp(what, "dirty"))
        *got = dirty();
    else if (!strcmp(what, "note"))
        *got = noel.mel_note;
    else if (!strcmp(what, "tick"))
        *got = (int)noel.tick;
    else
        return 0;
    return 1;
}
#endif
