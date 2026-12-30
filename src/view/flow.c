/* The clock, the order of the scenes, and what the rules call. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "game.h"

#define T_ROOM 440000UL                 /* the original draws a room */
#define T_PAGE 29600000UL               /* the last page stays, as in the original */

static uint8_t frames_seen;
static int32_t owed;                    /* the time that the rules have not used yet */

uint8_t frame_next(void)
{
    uint8_t n;

    view_sprites();
    while (frames == frames_seen)
        intrinsic_halt();
    view_send();
    n = frames - frames_seen;
    frames_seen += n;
    return n;
}

void wait_t(uint32_t t)
{
    uint32_t done;

    for (;;) {
        done = frame_next() * frame_t;
        if (done >= t)
            return;
        t -= done;
    }
}

/* --- what the rules call ----------------------------------------------------------------- */

static uint8_t row(uint8_t high)
{
    return ~z80_inp((uint16_t)high << 8 | 0xFE);
}

void on_keys(void)
{
    uint8_t a = row(0xFB), b = row(0xEF), c = row(0xDF), d = row(0x7F), k = 0;

    if (a & 1 || b & 2)                 /* Q, 9 */
        k |= K_UP;
    if (row(0xFD) & 1 || b & 4)         /* A, 8 */
        k |= K_DOWN;
    if (c & 2 || b & 16)                /* O, 6 */
        k |= K_LEFT;
    if (c & 1 || b & 8)                 /* P, 7 */
        k |= K_RIGHT;
    if (d & 4 || b & 1)                 /* M, 0 */
        k |= K_FIRE;
    if (row(0xBF) & 16)                 /* H */
        k |= K_HOLD;
    if (a & 16)                         /* T */
        k |= K_RESUME;
    if (d & 16)                         /* B, together with T */
        k |= K_QUIT;
    keys = k;
}

uint8_t fire_new(void)
{
    static uint8_t was = 1;
    uint8_t now;

    on_keys();
    now = keys & K_FIRE;
    if (now && !was) {
        was = 1;
        return 1;
    }
    was = now;
    return 0;
}

void on_room(uint8_t wipe)
{
    static uint8_t room;

    if (wipe)
        view_wipe();
    if (wipe || map_new || g.room != room) {
        room = g.room;
        map_new = 0;
        view_room();
        owed += frame_next() * frame_t;
    }
    owed -= T_ROOM;                     /* the original is as slow */
}

void on_open(void)
{
    map_new = 1;
}

void on_sound(uint8_t what, uint8_t colour)
{
    static const uint8_t border_of[8] = { 0, 0, 0xA0, 0, 0, 0, 0xF8, 0xFF };

    border = border_of[colour];
    if (what == S_DIG) {
        sound(FX_DIG);
        wait_t(T_DIG);
    } else {
        sound(what == S_KEY ? FX_KEY : what == S_CUTLASS ? FX_CUTLASS : FX_TAKE);
        wait_t(T_TAKE);
    }
    border = 0;
}

void on_die(thing_t *t)
{
    uint32_t next = 0, now = 0;
    uint8_t n;

    sinks = t;
    sound(FX_DIE);
    for (n = 24; n; --n) {
        sinks_by = 25 - n;
        next += (26 + 256u * n) * 37UL + 1820 + 500 * n;
        while (now < next)
            now += frame_next() * frame_t;
    }
    sinks = 0;
}

void on_hold(uint8_t colour)
{
    static const uint8_t colours[8] = { 0, 0x02, 0xA0, 0xA2, 0x14, 0x16, 0xB4, 0xB6 };

    border = colours[colour];
    sound_off();
    frame_next();
    border = 0;
}

/* --- the scenes -------------------------------------------------------------------------- */

/* Runs passes of a scene until one says that it is complete, or the game is over. */
static void play(uint8_t (*pass)(void))
{
    uint8_t n;

    owed = 0;
    for (;;) {
        n = frame_next();
        if (n > 5)
            n = 5;
        owed += n * frame_t;
        while (owed > 0) {
            spent = 0;
            ++pass_count;
            if (pass() || g.over)
                return;
            owed -= spent;
            if (g.room == ROOM_DECK)
                scroll++;
        }
    }
}

static void fire_wait(void)
{
    while (!fire_new())
        frame_next();
}

static void game(void)
{
    g.room = ROOM_TITLE;
    g.over = 0;
    map_new = 1;
    on_room(0);
    view_fade(1);
    fire_wait();
    rules_dock();
    play(dock_pass);
    if (g.over)
        return;
    rules_deck();
    play(deck_pass);
    if (g.over)
        return;
    rules_island();
    play(island_pass);
    if (g.over)
        return;
    view_flash();
    fire_wait();
}

/* The score, before the title comes again. */
static void page(void)
{
    sound_off();
    if (!g.lives)
        g.jim.on = 0;                   /* he is in the ground */
    view_fade(0);
    g.room = 0;
    view_page();
    view_fade(1);
    wait_t(T_PAGE);
    view_fade(0);
    rules_page(1);
}

void *game_run(void)
{
    rules_reset();
    view_start();
    for (;;) {
        game();
        page();
    }
}
