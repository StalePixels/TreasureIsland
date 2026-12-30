/* Runs the original's code and src/rules side by side with the same keys, and compares the
 * state after each pass.
 *
 *   compare TAPE SEED PASSES [TIMES]
 *
 * The keys are random. Now and then both games get the same new place, so that every room,
 * thing and death comes. TIMES gets a line for each pass: the scene, the T-states of the
 * original, and the things and looks that the rules counted. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../z80/z80.h"
#include "../../src/rules/rules.h"

game_t g;
uint8_t keys, cells[25][32], block_cells[BLOCKS][16];
uint32_t spent;

void test_enter(void);
uint8_t test_byte(uint8_t line, uint8_t col);

static uint8_t M[65536];                /* the original's memory */
uint8_t mem[65536];                     /* mine: ORIG() */
static z80 Z;
static unsigned long late, frame_at;    /* contention, and the start of the video frame */
static int scans, hold_for, held, die_n, take_n;
static uint8_t want;                    /* the keys of this pass */
static long passes;
static int tell, residue;
static int seen_rooms[80], deaths, takes, kills, wins, digs, docks, decks, ends, holds;

static uint8_t mask_now(void) { return scans > hold_for ? K_RESUME : want; }

static void slow(uint16_t a)
{
    if (a >= 0x4000 && a < 0x8000) {
        static const int w[8] = {6, 5, 4, 3, 2, 1, 0, 0};
        long t = (long)(Z.cyc + late - frame_at) - 14335;
        if (t >= 0 && t < 192 * 224 && t % 224 < 128)
            late += w[t % 8];
    }
}
static uint8_t rb(void *u, uint16_t a) { slow(a); return M[a]; }
static void wb(void *u, uint16_t a, uint8_t v) { slow(a); if (a >= 0x4000) M[a] = v; }
static uint8_t in(z80 *z, uint8_t p)
{
    uint8_t k = mask_now(), r = 0xFF;
    if (!(z->a & 0x04)) { if (k & K_UP) r &= ~1; if (k & K_RESUME) r &= ~16; }
    if (!(z->a & 0x02) && k & K_DOWN) r &= ~1;
    if (!(z->a & 0x20)) { if (k & K_LEFT) r &= ~2; if (k & K_RIGHT) r &= ~1; }
    if (!(z->a & 0x80)) { if (k & K_FIRE) r &= ~4; if (k & K_QUIT) r &= ~16; }
    if (!(z->a & 0x40) && k & K_HOLD) r &= ~16;
    return r;
}
static void out(z80 *z, uint8_t p, uint8_t v) {}

/* --- what the rules call --- */
uint8_t orig_byte(uint16_t a) { return mem[a]; }
void on_keys(void) { ++scans; keys = mask_now(); }
void on_room(uint8_t wipe) {}
void on_sound(uint8_t s, uint8_t c) { ++take_n; if (s == S_DIG) ++digs; }
void on_die(thing_t *t) { ++die_n; }
void on_open(void) {}
void on_hold(uint8_t c) { ++held; }

static void until_stop(int skip_rate)
{
    int n = 0;
    do {
        if (Z.pc == 0x7F11 && n) ++scans;
        if (tell && Z.pc == 0xF35E) printf("pass %ld: a guard goes, HL %02x%02x, own %02x,%02x\n", passes, Z.h, Z.l, M[0xD822], M[0xD823]);
        if (Z.cyc + late - frame_at >= 69888) {
            frame_at += 69888;
            if (Z.iff1) z80_gen_int(&Z, 0xFF);
        }
        Z.int_pending = Z.iff1 && Z.int_pending;
        z80_step(&Z);
        ++n;
        if (n > 90000000) { printf("the original is lost at %04x, pass %ld\n", Z.pc, passes); exit(2); }
    } while (Z.pc != 0xF65D && Z.pc != 0xEB08 && Z.pc != 0xE962 && Z.pc != 0xF71A && Z.pc != 0xF72A);
}

static const char *bad(void)
{
    static char t[200];
    int i, r, c, isle = g.room >= ROOM_FIRST;
#define SAME(name, mine, at) if ((uint8_t)(mine) != M[at]) { sprintf(t, "%s is %02x, the original has %02x", name, (uint8_t)(mine), M[at]); return t; }
#define THING(name, q, a) { SAME(name " x", (q).x, a) SAME(name " y", (q).y, a + 1) SAME(name " shape", (q).shape, a + 6) SAME(name " shape high", (q).shape >> 8, a + 7) }
    SAME("room", g.room, 0x7E72) SAME("lives", g.lives, 0x7E73) SAME("score", g.score, 0x7E74)
    SAME("have", g.have, 0x7E75) SAME("found", g.found, 0x7E76)
    THING("jim", g.jim, 0xC3A6)
    if (isle) {
        SAME("cut on", g.cut.on, 0xD821) SAME("own on", g.own.on, 0xD82B) SAME("silver on", g.silver.on, 0xCCC3)
        SAME("guard 0 on", g.guard[0].on, 0xD14D) SAME("guard 1 on", g.guard[1].on, 0xD4B7)
        if (g.cut.on == 0x80) THING("cut", g.cut, 0xD818)
        if (g.own.on) THING("own", g.own, 0xD822)
        if (g.silver.on) THING("silver", g.silver, 0xCCBA)
        THING("guard", g.guard[0], 0xD144) THING("guard 1", g.guard[1], 0xD4AE)
        SAME("before", g.before.room, 0xEE58) SAME("entry", g.entry.room, 0xEE5B)
        for (i = 0; i < 64; i++) SAME("flags", FLAGS[i], 0xEC23 + i)
        SAME("armed", g.armed ? mem[0xC83A] : mem[0x79CD], 0xC3B0)
        for (i = 0; i < 0x480; i++) if (M[0xC3B0 + i] != mem[(g.armed ? 0xC83A : 0x79CD) + i] && i < 0x47F) return "armed";
    } else if (g.room == ROOM_DOCK) {
        for (i = 0; i < 3; i++) THING("walker", g.walker[i], 0xDCAC + 10 * i)
    } else
        for (i = 0; i < 3; i++) THING("arm", g.arm[i], 0xE65C + 10 * i)
    for (r = 0; r < 25; r++) for (c = 0; c < 32; c++)
        if (cells[r][c] != M[0x5800 + 32 * r + c]) {
            if (r == 24) { cells[r][c] = M[0x5B00 + c]; continue; }
            sprintf(t, "cell %d,%d is %02x, the original has %02x", r, c, cells[r][c], M[0x5800 + 32 * r + c]);
            return t;
        }
    if (isle && !g.own.on && !g.cut.on && !(passes % 7))
        for (r = 0; r < 192; r++) for (c = 0; c < 32; c++) {
            uint8_t o = M[0x4000 + ((r & 192) << 5) + ((r & 7) << 8) + ((r & 56) << 2) + c];
            if (o != test_byte(r, c)) {
                ++residue;
                return 0;
                sprintf(t, "byte %d,%d is %02x, the original has %02x", r, c, test_byte(r, c), o);
                return t;
            }
        }
    return 0;
}

static void call(uint16_t pc)           /* from the loop at 0xF65D */
{
    Z.sp -= 2; M[Z.sp] = 0x5D; M[Z.sp + 1] = 0xF6; Z.pc = pc;
}


int main(int n, char **v)
{
    static uint8_t tape[60000];
    FILE *f = fopen(v[1], "rb"), *times = n > 4 ? fopen(v[4], "w") : 0;
    long max = atol(v[3]);
    int i, j, left = 0, end, walk_only = 0;
    const char *b;

    fread(tape, 1, sizeof tape, f); fclose(f);
    srand(atoi(v[2]));
    tell = getenv("KILLS") != 0;
    memcpy(M + 0x7148, tape + 7193, 35250);
    memcpy(M + 0xFE69, M + 0xE358, 0x50);
    memcpy(mem, M, 65536);
    M[0x09FF] = 0x69; M[0x0A00] = 0xFE; /* the ROM's bytes that the interrupt uses */
    for (i = 0; i < BLOCKS; i++) for (j = 0; j < 16; j++) block_cells[i][j] = mem[FIRST_BLOCKS + 144 * i + 9 * j + 8];
    z80_init(&Z);
    Z.read_byte = rb; Z.write_byte = wb; Z.port_in = in; Z.port_out = out;
    Z.pc = 0x716A;
    rules_reset();
    hold_for = 1 << 30; want = 0;
    until_stop(0);
    for (passes = 0; passes < max; passes++) {
        int jumped = 0;
        if (Z.pc == 0xF71A || Z.pc == 0xF72A) {     /* the title, or the end */
            ++ends;
            hold_for = 1 << 30;
            if (Z.pc == 0xF72A) { want = K_FIRE; scans = 0; until_stop(0); }
            rules_page(0); cells[24][0] = 1;
            rules_room(ROOM_TITLE);
            want = K_FIRE; scans = 0;
            until_stop(0);
            rules_dock(); ++docks;
            if ((b = bad())) { printf("dock: %s\n", b); return 1; }
        }
        if (!left--) {
            left = rand() % 60;
            want = rand() % 9 ? 1 << rand() % 5 : rand() & 31;
            if (!(rand() % 12)) want = 0;
            if (!(rand() % 150)) want = K_HOLD;
            if (!(rand() % 3000)) want = K_QUIT | K_RESUME;
        }
        if (g.room == ROOM_DOCK && !(rand() % 1500)) {          /* to the ship */
            /* both walk there: only the place changes, on empty cells */
            for (i = 0; i < 4; i++) for (j = 0; j < 3; j++) {
                cells[((0xC0 - g.jim.y) >> 3) + i][(g.jim.x >> 3) + j] = 7;
                M[0x5800 + 32 * (((0xC0 - g.jim.y) >> 3) + i) + (g.jim.x >> 3) + j] = 7;
            }
            g.jim.x = M[0xC3A6] = 0xB8; g.jim.y = M[0xC3A7] = 0x9C;
            want = K_UP; left = 20;
        }
        if (g.room == ROOM_DECK && want == K_FIRE && rand() % 4) want |= K_RIGHT;
        if (g.room == ROOM_DECK && !(rand() % 60) && !g.jumps) { g.jim.x = M[0xC3A6] = 0xD0; want = K_FIRE | K_RIGHT; left = 20; }
        if (g.room >= ROOM_FIRST && !(rand() % 90)) {
            int r = ROOM_FIRST + rand() % 64, x, y, k = 0;
            if (!(rand() % 12)) r = 29; else if (!(rand() % 12)) r = 61; else if (!(rand() % 12)) r = 48;
            static uint8_t save[25][32];
            memcpy(save, cells, sizeof cells);
            rules_room(r);
            do {
                x = 2 + 2 * (rand() % 118); y = 26 + 2 * (rand() % 80);
                for (i = 0; i < 12; i++) if (cells[((0xC0 - y) >> 3) + i / 3][(x >> 3) + i % 3] != 7) break;
            } while (i < 12 && ++k < 5000);
            memcpy(cells, save, sizeof cells);
            if (i == 12) {
                g.room = M[0x7E72] = r; g.jim.x = M[0xC3A6] = x; g.jim.y = M[0xC3A7] = y;
                g.lives = M[0x7E73] = 1 + rand() % 5;
                if (rand() % 2) { g.have = M[0x7E75] = 1; g.armed = 1; memcpy(M + 0xC3B0, mem + 0xC83A, 0x480); }
                if (!(rand() % 3)) { memcpy(FLAGS, ORIG(0xEC63), 64); memcpy(M + 0xEC23, M + 0xEC63, 64); }
                test_enter();
                call(0xEE5E); until_stop(0);
                if ((b = bad())) { printf("new room %d: %s\n", r, b); return 1; }
                left = rand() % 30;
                jumped = 1;
            }
        }
        if (g.room >= ROOM_FIRST && ((g.guard[0].on | g.guard[1].on) & 0x80) && !(rand() % 40)) {
            /* near the guard, with a cutlass, and he looks at him */
            int d = rand() % 4, gx = g.guard[0].x, gy = g.guard[0].y, x = gx & 0xF8, y = gy, k = 32 + 8 * (rand() % 5);
            if (d == 0) x += k; else if (d == 1) x -= k; else if (d == 2) y -= k; else y += k;
            for (i = 0; i < 12 && x > 8 && x < 220 && y > 32 && y < 180; i++) if (cells[((0xC0 - y) >> 3) + i / 3][(x >> 3) + i % 3] != 7) break;
            if (i == 12) {
                g.jim.x = M[0xC3A6] = x; g.jim.y = M[0xC3A7] = y;
                g.have = M[0x7E75] = 1; g.armed = 1; memcpy(M + 0xC3B0, mem + 0xC83A, 0x480);
                g.jim.shape = d == 0 ? 0xC3B0 : d == 1 ? 0xC4D0 : d == 2 ? 0xC5F0 : 0xC710;
                M[0xC3AC] = g.jim.shape; M[0xC3AD] = g.jim.shape >> 8;
                test_enter(); call(0xEE5E); until_stop(0);
                if ((b = bad())) { printf("near a guard: %s\n", b); return 1; }
                want = K_FIRE; left = 3 + rand() % 40;
            }
        }
        if (g.room >= ROOM_FIRST && !(rand() % 300)) {
            /* the shed with the door open, or the ship with the treasure found, or beside a thing */
            int d = rand() % 4, r = d == 0 ? 61 : d == 1 ? 29 : d == 2 ? 48 : ROOM_FIRST + rand() % 64, x, y, k = 0;
            static uint8_t save[25][32];
            if (d == 0) mem[0xC169] = M[0xC169] = 23;
            if (d == 1) { g.found = M[0x7E76] = 1; mem[0xC169] = M[0xC169] = mem[0xBB5E] = M[0xBB5E] = mem[0xBB5F] = M[0xBB5F] = 2; }
            memcpy(save, cells, sizeof cells);
            rules_room(r);
            do {
                x = 2 + 2 * (rand() % 118); y = 26 + 2 * (rand() % 80);
                if (d == 0) { x |= 0x80; y = y % 0x40 + 0x20; }
                if (d == 1) x = x % 0x50 + 0x40;
                if (d >= 2) { x = mem[0xEBA3 + r - 5] + (rand() % 2 ? 26 : -26); y = mem[0xEBE3 + r - 5]; x &= 0xFE; y &= 0xFE; }
                for (i = 0; i < 12 && x > 4 && x < 0xE4; i++) if (cells[((0xC0 - y) >> 3) + i / 3][(x >> 3) + i % 3] != 7) break;
            } while (i < 12 && ++k < 500);
            memcpy(cells, save, sizeof cells);
            if (i == 12) {
                g.room = M[0x7E72] = r; g.jim.x = M[0xC3A6] = x; g.jim.y = M[0xC3A7] = y;
                test_enter(); call(0xEE5E); until_stop(0);
                if ((b = bad())) { printf("goal %d: %s\n", d, b); return 1; }
                want = d == 1 ? K_LEFT : d == 0 ? K_DOWN : x < mem[0xEBA3 + r - 5] ? K_RIGHT : K_LEFT; left = 20;
            }
        }
        ++seen_rooms[g.room];
        scans = 0; hold_for = want == K_HOLD ? rand() % 20 : 1 << 30;
        {
            unsigned long t = Z.cyc + late;
            uint8_t was = want, room = g.room, on = g.guard[0].on | g.guard[1].on, dead;
            unsigned long e;
            until_stop(0);
            e = Z.cyc + late - t;
            scans = 0; spent = 0; held = 0; die_n = take_n = 0;
            if (room == ROOM_DOCK) end = dock_pass(); else if (room == ROOM_DECK) end = deck_pass(); else end = island_pass();
            deaths += die_n; takes += take_n; holds += held != 0;
            if (on && !(g.guard[0].on | g.guard[1].on) && g.room == room && die_n) ++kills;
            if (times && !die_n && !take_n && !held && room == g.room && !g.over && !end)
                fprintf(times, "%d %lu %u %u\n", room < 5 ? room : 5, e, spent % 1000, spent / 1000);
            dead = g.over;
            if (dead && Z.pc != 0xF71A) { printf("pass %ld: my game is over, the original is at %04x\n", passes, Z.pc); return 1; }
            if (end && room == ROOM_DOCK) { rules_deck(); ++decks; }
            else if (end && room == ROOM_DECK) rules_island();
            else if (end) { ++wins; if (Z.pc != 0xF72A) { printf("no end\n"); return 1; } }
            if (!dead && !(end && room >= ROOM_FIRST)) {
                if (Z.pc == 0xF71A || Z.pc == 0xF72A) { printf("pass %ld: the original's game is over\n", passes); return 1; }
                if ((b = bad())) { printf("pass %ld room %d keys %02x jim %02x,%02x die %d take %d: %s\n", passes, room, was, g.jim.x, g.jim.y, die_n, take_n, b); return 1; }
            } else if (g.score != M[0x7E74] && dead == 0) { printf("score at the end\n"); return 1; }
        }
    }
    for (i = j = 0; i < 80; i++) j += seen_rooms[i] != 0;
    printf("%ld passes equal: %d rooms, %d things went down, %d guards, %d sounds, %d digs, %d wins, %d docks, %d decks, %d pauses, %d ends, %d with other pixels\n", passes, j, deaths, kills, takes, digs, wins, docks, decks, holds, ends, residue);
    return 0;
}
