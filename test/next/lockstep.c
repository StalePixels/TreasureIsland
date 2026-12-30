/* lockstep TAPE PLAN: src/rules on this computer, with the plan of lockstep.py. It prints
 * the state at the start of each pass. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/rules/rules.h"

game_t g;
uint8_t mem[65536], keys, cells[25][32], block_cells[BLOCKS][16];
uint32_t spent;
static uint8_t want;
uint8_t orig_byte(uint16_t a) { return mem[a]; }
void on_keys(void) { keys = want; }
void on_room(uint8_t w) {}
void on_sound(uint8_t s, uint8_t c) {}
void on_die(thing_t *t) {}
void on_hold(uint8_t c) {}
void on_open(void) {}

int main(int n, char **v)
{
    static uint8_t tape[60000];
    FILE *f = fopen(v[1], "rb");
    char line[200];
    int at, k, i, j, sum, scene = 0, count = 0;
    int room, x, y, extra;

    fread(tape, 1, sizeof tape, f);
    memcpy(mem + 0x7148, tape + 7193, 35250);
    for (i = 0; i < BLOCKS; i++) for (j = 0; j < 16; j++) block_cells[i][j] = mem[FIRST_BLOCKS + 144 * i + 9 * j + 8];
    rules_reset();
    rules_room(ROOM_TITLE);
    rules_dock();
    f = fopen(v[2], "r");
    while (fgets(line, sizeof line, f)) {
        /* passes, keys, then a place: room, x, y, have. -1 leaves it as it is */
        if (sscanf(line, "%d %d %d %d %d %d", &at, &k, &room, &x, &y, &extra) != 6) continue;
        if (room >= 0) g.room = room;
        if (x >= 0) g.jim.x = x;
        if (y >= 0) g.jim.y = y;
        if (extra >= 0) { g.have = g.armed = extra; g.lives = 9; }
        want = k;
        for (; at; at--) {
            for (i = sum = 0; i < 24 * 32; i++) sum += cells[0][i];
            printf("%d: %d %d %d %d%d%d %d,%d,%04x cut %d,%d own %d,%d,%d guard %d,%04x silver %d cells %d\n", ++count, g.room, g.lives, g.score, g.have, g.found, g.armed,
                   g.jim.x, g.jim.y, g.jim.shape, g.cut.on, g.cut.x, g.own.on, g.own.x, g.own.y, g.guard_t, g.guard[0].shape, g.silver_t, sum & 0xFFFF);
            spent = 0;
            if (scene == 0) { if (dock_pass()) { rules_deck(); scene = 1; } }
            else if (scene == 1) { if (deck_pass()) { rules_island(); scene = 2; } }
            else if (island_pass()) return 0;
            if (g.over) return 0;
        }
    }
    return 0;
}
