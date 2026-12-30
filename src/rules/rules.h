/* The rules of the game. They change the state and never draw: they tell the program
 * what happened with the on_ functions. They compile for a computer too, for the tests.
 *
 * An address in a comment is that of the same thing in the original (docs/map.md). */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* The original from 0xB148 to 0xF147 is at address 0 of the Next. */
#ifdef HOST
extern uint8_t mem[65536];
#define ORIG(a) (mem + (a))
#else
#define ORIG(a) ((uint8_t *)((a) - 0xB148u))
#endif

#define FIRST_BLOCKS 0x7F70u            /* block n has 144 bytes from here + 144n */
#define BLOCKS 96
#define MAP(room) ORIG(0xB5D3u + 48u * (room))
#define FLAGS ORIG(0xEC23)              /* one byte for each room, from room 5 */

#define ROOM_TITLE 1
#define ROOM_DOCK 3
#define ROOM_DECK 4
#define ROOM_FIRST 5

/* Keys. The original looks at them in this order. */
#define K_UP 1
#define K_DOWN 2
#define K_LEFT 4
#define K_RIGHT 8
#define K_FIRE 16
#define K_HOLD 32
#define K_RESUME 64
#define K_QUIT 128                      /* quits together with K_RESUME */

typedef struct {
    uint8_t x, y;                       /* y counts up. The top of a thing is at line 0xC0 - y */
    uint8_t attr;                       /* the colour of its cells, which says what it is */
    uint8_t on;                         /* 0x80: it is there. 1: a cutlass on the ground */
    uint16_t shape;                     /* the address of its picture at x & 7 = 0 */
} thing_t;

typedef struct {
    uint8_t t;
    int8_t dx, dy;
} walk_t;

typedef struct {
    uint8_t room, x, y;
} place_t;

typedef struct {
    uint8_t room, lives, score, have, found;
    uint8_t armed;                      /* the picture of Jim has a cutlass */
    uint8_t over;                       /* the game is over */
    thing_t jim, silver, guard[2], item, cut, own;      /* byte_at() needs this order */
    int8_t cut_dx, own_dx, own_dy;
    uint8_t cut_t, own_t, silver_t, guard_t;
    place_t entry, before;              /* where Jim came into this room, and into the one before */
    uint16_t next, dock_next;           /* the picture of the next step */
    thing_t walker[3], arm[3];
    walk_t walk[3];
    uint8_t arm_t, jumps, jump_at;
    int8_t jump_dx;
} game_t;

extern game_t g;
extern uint8_t keys;                    /* on_keys() sets it */
extern uint8_t cells[25][32];           /* the attributes of the original's screen, and a row below it */
extern uint8_t block_cells[BLOCKS][16]; /* the attributes of each block, column by column */
extern uint32_t spent;                  /* the time that the original needs, in T-states */

void rules_reset(void);                 /* once, after the load */
void rules_dock(void);                  /* the first screen starts */
uint8_t dock_pass(void);                /* 1: Jim is on the ship */
void rules_deck(void);
uint8_t deck_pass(void);                /* 1: Jim is on the island */
void rules_island(void);
uint8_t island_pass(void);              /* 1: the treasure is on the ship */
void rules_page(uint8_t attr);          /* the whole screen has one colour */
void rules_room(uint8_t room);          /* the cells of a room, without anything in it */

enum { S_TAKE, S_KEY, S_DIG, S_CUTLASS };

uint8_t orig_byte(uint16_t address);     /* any byte of the original from 0x7148 on */
void on_keys(void);
void on_room(uint8_t wipe);             /* another picture for g.room */
void on_sound(uint8_t sound, uint8_t colour);
void on_die(thing_t *t);                /* t goes down into the ground */
void on_hold(uint8_t colour);           /* one turn of a pause */
void on_open(void);                     /* the shed or the ship is open now */

#endif
