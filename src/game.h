/* What the program is made of: the memory plan, the clock, the sound and the view.
 * rules/rules.h has the rules. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "spooge.h"
#include "rules/rules.h"

/* --- Memory: 8K pages. SPO/OGE's own are in spooge.h ----------------------
 *
 * 18 to 23    one screen of Layer 2
 * 24 to 28    the levels of the sounds (sound.c). At the start, 28 and 29 are SPO/OGE's
 * 31          the copper's list
 * 32 to 37    the other screen of Layer 2
 * 42, 43      the bank `splash`, until splash_show returns. Then 42 is SPO/OGE's, and 43 has
 *             the colours of both palettes, for the fades
 * 44, 45      the bank `view`
 * 48 to 52    the original, from 0x7148 (gfx/pictures.json)
 * 54 to 68    the blocks and the letters of the last page
 * 70 to 76    the figures
 * 78 to 89    the figures as patterns of sprites, 1K for each
 * 77          the digits of the last page, the end of gfx/own/ground.bin
 * 90 to 95    gfx/own/ground.bin: the ground and its plan
 *
 * After the start, MMU0 and MMU1 hold the original from 0xB148 to 0xF147: ORIG(). MMU2 and
 * MMU3 are the windows SRC and WIN. */
#define BANK_SPLASH   21
#define BANK_VIEW     22
#define PAGE_SCREEN_A SPO_PAGE_L2
#define PAGE_SOUNDS   24
#define PAGE_LIST     31
#define PAGE_SCREEN_B 32
#define PAGE_COLOURS  43
#define PAGE_ORIG     48
#define PAGE_DIGITS   77
#define PAGE_PATTERNS 78
#define PAGE_GROUND   90
#define GROUND_PAGES  6
#define SIZE_OWN      57072UL           /* gfx/own/ground.bin, which the NEX has first */

#define FIRST_ORIG    0x7148u           /* the address of the first byte of PAGE_ORIG */
#define SRC           ((uint8_t *)0x4000)
#define WIN           ((uint8_t *)0x6000)
#define src(page)     ZXN_NEXTREGA(REG_MMU2, (page))
#define win(page)     ZXN_NEXTREGA(REG_MMU3, (page))

/* --- The clock: view/flow.c ----------------------------------------------------
 *
 * The rules count how long the original needs in 1/3500000 of a second, the clock of its
 * Spectrum. A video frame is 1/50 or 1/60 of a second. */
extern uint32_t frame_t;                /* a video frame in that unit */
extern volatile uint8_t frames;         /* the interrupt counts them */
uint8_t frame_next(void);               /* waits, and sends the sprites. Returns the frames since the last call */
void wait_t(uint32_t t);
uint8_t fire_new(void);                 /* 1: fire goes down */

/* --- Sound: sound.c ------------------------------------------------------ */

enum { FX_TAKE, FX_KEY, FX_DIG, FX_DIE, FX_CUTLASS, FX_NONE };
#define T_TAKE 436100UL                 /* how long the original makes them */
#define T_DIE  3058400UL
#define T_DIG  4327700UL
void sound_make(void);                  /* once: frame_t, and the levels from the times of the original's loops */
void sound(uint8_t fx);
void sound_off(void);
void deck_border(uint8_t light);        /* 1 to 8: the picture of the ship goes on in the border */
void sound_frame(void);                 /* in the interrupt */

/* --- Bank view: the picture, the scenes and the rules ----------------------------------------------------------- */

extern uint8_t screen_shows;            /* the first page of the screen that shows */
extern uint8_t border;
extern thing_t *sinks;                  /* this thing goes down into the ground */
extern uint8_t sinks_by;                /* lines */
extern uint8_t map_new;                 /* the map has changed: draw the room again */
extern uint8_t scroll;                  /* the clouds */

/* The list of sprites is in main memory, with the rest of the state. */
#define SLOTS 6                         /* things in one picture. Each has 4 sprites and 4 patterns */
extern uint8_t attributes[SLOTS * 4 * 5];
extern uint8_t wants[SLOTS], rows[SLOTS];       /* the figure of each slot, and how many of its rows show */
extern uint8_t has[SLOTS], has_rows[SLOTS];     /* what is in the pattern RAM */
extern uint16_t pass_count;             /* for the tests */

void view_start(void);                 /* once, after the load */
void view_room(void);                  /* g.room on the other screen, then shows it */
void view_wipe(void);
void view_sprites(void);               /* the things of g to the list of sprites */
void view_send(void);                  /* after the frame interrupt: patterns and attributes */
void view_page(void);                  /* the last page, with the score */
void view_fade(uint8_t in);             /* 1: the picture comes from black. 0: it goes to black */
void view_flash(void);

void *game_run(void);                   /* the whole game. It does not return */

#endif
