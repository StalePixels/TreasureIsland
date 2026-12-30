/* The picture: rooms on two screens of Layer 2, and everything that moves as sprites. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "sprite/sprite.h"
#include "game.h"

#define PLAN 0                          /* in the last page of the ground: 49 rows of 65 corners */
#define GROUND_PATH 15
#define GROUND_STONES 32
#define GROUND_PLANKS 34
#define GROUND_BLACK 36

#define FIGURE 24                       /* pixels on a side */

/* The numbers of the figures, in the order of tools/tables.py. */
#define F_JIM     0
#define F_ARMED   16
#define F_GUARD   32
#define F_GUARD_B 36
#define F_CUTLASS 40
#define F_WALKER  56
#define F_ARM     64
#define F_THING   68
#define F_SWORD   73
#define F_SILVER  74
#define FIGURES   90

static uint8_t hidden;                  /* no sprites */
static uint8_t copper;                  /* 1: the copper has the border */

/* --- rooms -------------------------------------------------------------------------------- */

/* 32 x 32 pixels, 32 bytes to a row, to a screen with 256 bytes to a row. */
static void ground_put(const uint8_t *from, uint8_t *to) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)from; (void)to;
__asm
    pop af
    pop hl
    pop de
    push af
    ld a,32
ground_row:
    REPT 32
    ldi
    ENDR
    add de,256-32
    dec a
    jr nz,ground_row
    ret
__endasm;
}
/* The same in C:
static void ground_put(const uint8_t *from, uint8_t *to)
{
    uint8_t y;

    for (y = 32; y; --y, from += 32, to += 256)
        memcpy(to, from, 32);
}
 */

/* A block over the ground. It has four columns, 8 pixels wide. A column has four cells, each
 * with 8 rows and one more that is not part of the picture. */
static void block_put(const uint8_t *from, uint8_t *to) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)from; (void)to;
__asm
    pop af
    pop hl
    pop de
    push af
    push ix
    ld ixh,4                  ; columns
block_column:
    push de
    ld ixl,4                  ; cells
block_cell:
    ld bc,64                  ; the pixels of a cell: each ldix takes one off
    ld a,0xE3
block_row:
    REPT 8
    ldix
    ENDR
    add de,256-8
    inc c
    dec c
    jr nz,block_row
    add hl,8
    dec ixl
    jr nz,block_cell
    pop de
    add de,8
    dec ixh
    jr nz,block_column
    pop ix
    ret
__endasm;
}
/* The same in C:
static void block_put(const uint8_t *from, uint8_t *to)
{
    uint8_t c, r, y, x;

    for (c = 4; c; --c, to += 8 - 32 * 256)
        for (r = 4; r; --r, from += 8)
            for (y = 8; y; --y, to += 248)
                for (x = 8; x; --x, ++from, ++to)
                    if (*from != PIC_TRANSPARENT)
                        *to = *from;
}
 */

/* The tile of the ground under a block. On the island, the corners say it. */
static uint8_t ground_at(uint8_t r, uint8_t c)
{
    uint8_t n = g.room - ROOM_FIRST, x, y;
    const uint8_t *p;

    if (g.room == ROOM_DOCK)
        return GROUND_STONES + (r + c & 1);
    if (g.room == ROOM_DECK)
        return GROUND_PLANKS + (c & 1);
    if (g.room < ROOM_FIRST)
        return g.room || r != 5 ? GROUND_BLACK : GROUND_PATH;   /* 0: the beach of the last page */
    x = ((n & 7) << 3) + c;
    y = (uint8_t)(7 - (n >> 3)) * 6 + r;
    src(PAGE_GROUND + GROUND_PAGES - 1);
    p = SRC + PLAN + 65 * y + x;
    return p[0] | p[1] << 1 | p[65] << 2 | p[66] << 3 | (x * 5 + y * 3 & 1) << 4;
}

static uint8_t other_screen(void)
{
    return PAGE_SCREEN_A + PAGE_SCREEN_B - screen_shows;
}

/* Six rows of eight blocks, to a screen. */
static void blocks_put(const uint8_t *map, uint8_t to)
{
    uint8_t r, c, n, *p;
    pic_t pic;

    for (r = 0; r != 6; ++r) {
        win(to + r);
        p = WIN;
        for (c = 0; c != 8; ++c, p += 32) {
            n = ground_at(r, c);
            src(PAGE_GROUND + (n >> 3));
            ground_put(SRC + ((uint16_t)(n & 7) << 10), p);
            n = *map++;
            if (n && n != 2) {
                pic_get(PIC_BLOCK_01 + n - 1, &pic);
                src(pic.page);
                block_put(SRC + pic.off, p);
            }
        }
    }
}

void view_room(void)
{
    uint8_t to = other_screen();

    blocks_put(MAP(g.room), to);
    screen_shows = to;
    hidden = g.room < ROOM_DOCK;
    if (copper != (g.room == ROOM_DECK)) {
        copper = !copper;
        deck_border(copper ? 8 : 0);
    }
}

/* The cells empty from the left, column by column. */
void view_wipe(void)
{
    uint8_t k, page, *p;

    hidden = 1;
    for (k = 0; k != 8; ++k) {
        for (page = 0; page != 6; ++page) {
            win(screen_shows + page);
            for (p = WIN + k; p < WIN + 0x2000; p += 8)
                *p = 0;
        }
        wait_t(290000UL);
    }
}

/* --- sprites ------------------------------------------------------------------------------ */


static void slot(uint8_t n, thing_t *t, uint8_t first, uint16_t base, uint8_t last, uint8_t step, uint8_t colour)
{
    uint8_t *s = attributes + n * 20, x, y, f, i, down = 0;

    if (!t->on) {
        for (i = 4; i; --i, s += 5)
            s[3] = 0x40;
        return;
    }
    f = (uint8_t)((t->shape - base) / 72);
    if (step)
        f += (uint8_t)((t->x & 7) + 1) >> 1;
    if (f > last)
        f = last;
    wants[n] = first + f;
    if (t == sinks)
        down = sinks_by;
    rows[n] = FIGURE - down;
    x = (t->x & 0xF8) + 32;
    y = 0xC0 - t->y + 32 + down;
    for (i = 0; i != 4; ++i, s += 5) {
        s[0] = x + (i & 1 ? 16 : 0);
        s[1] = y + (i & 2 ? 16 : 0);
        s[2] = colour << 4 | (s[0] < 32 || (t->x & 0xF8) >= (i & 1 ? 208 : 224));
        s[3] = 0xC0 | (n << 2) + i;
        s[4] = 0;
    }
}

void view_sprites(void)
{
    uint8_t i;

    for (i = 0; i != SLOTS; ++i)
        attributes[20 * i + 3] = attributes[20 * i + 8] = attributes[20 * i + 13] = attributes[20 * i + 18] = 0x40;
    if (hidden)
        return;
    slot(0, &g.jim, g.armed ? F_ARMED : F_JIM, 0xC3B0, 15, 1, 0);
    if (g.room == ROOM_DOCK) {
        for (i = 0; i != 3; ++i)
            slot(i + 1, &g.walker[i], F_WALKER, 0xDCCA, 7, 1, i);
    } else if (g.room == ROOM_DECK) {
        for (i = 0; i != 3; ++i)
            slot(i + 1, &g.arm[i], F_ARM, 0xDF14, 3, 1, 0);
    } else {
        slot(1, &g.own, F_CUTLASS, 0xD82C, 15, 0, 0);
        slot(2, &g.cut, F_CUTLASS, 0xD82C, 15, 1, 0);
        if (g.guard[0].on)
            slot(3, &g.guard[0], F_GUARD, 0xD14E, 3, 1, 0);
        else
            slot(3, &g.guard[1], F_GUARD_B, 0xD4B8, 3, 1, 0);
        if (g.item.shape == 0xE4BE)
            slot(4, &g.item, F_SWORD, 0xE4BE, 0, 0, 0);
        else
            slot(4, &g.item, F_THING, 0xE034, 4, 1, 0);
        slot(5, &g.silver, F_SILVER, 0xCCC4, 15, 1, 0);
    }
}

/* n rows of 16 bytes to the pattern RAM. */
static void rows_out(const uint8_t *from, uint8_t n) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)from; (void)n;
__asm
    pop af
    pop hl
    dec sp
    pop de                    ; d: the rows
    push af
    ld c,0x5B
rows_row:
    REPT 16
    outinb
    ENDR
    dec d
    jr nz,rows_row
    ret
__endasm;
}
/* The same in C:
static void rows_out(const uint8_t *from, uint8_t n)
{
    uint16_t i;

    for (i = (uint16_t)n << 4; i; --i)
        IO_SPRITE_PATTERN = *from++;
}
 */

static void pattern_out(uint8_t n)
{
    const uint8_t *p = SRC + ((uint16_t)(wants[n] & 7) << 10);
    uint8_t i, show, left;

    src(PAGE_PATTERNS + (wants[n] >> 3));
    IO_SPRITE_SLOT = n << 2;
    for (i = 0; i != 4; ++i, p += 256) {
        show = rows[n];
        if (i & 2)
            show = show > 16 ? show - 16 : 0;
        if (show > 16 || rows[n] == FIGURE)
            show = 16;
        if (show)
            rows_out(p, show);
        for (left = (uint8_t)(16 - show) << 4; left; --left)
            IO_SPRITE_PATTERN = PIC_TRANSPARENT;
        if (!show)                      /* 256 is 0 in one byte */
            do
                IO_SPRITE_PATTERN = PIC_TRANSPARENT;
            while (--left);
    }
    has[n] = wants[n];
    has_rows[n] = rows[n];
}

void view_send(void)
{
    uint8_t n;

    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, screen_shows >> 1);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x54);     /* the second palette of Layer 2 shows, and writes go to it */
    if (!copper)
        ZXN_NEXTREGA(REG_FALLBACK_COLOR, border);
    for (n = 0; n != SLOTS; ++n)
        if (attributes[20 * n + 3] & 0x80 && (has[n] != wants[n] || has_rows[n] != rows[n]))
            pattern_out(n);
    IO_SPRITE_SLOT = 0;
    z80_otir(attributes, 0x57, sizeof attributes);
}

/* --- the last page ------------------------------------------------------------------------ */

/* n pixels of a row. Those of index 227 stay as they are. */
static void row_put(const uint8_t *from, uint8_t *to, uint16_t n) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)from; (void)to; (void)n;
__asm
    pop af
    pop hl
    pop de
    pop bc
    push af
    ld a,0xE3
    ldirx
    ret
__endasm;
}
/* The same in C:
static void row_put(const uint8_t *from, uint8_t *to, uint16_t n)
{
    for (; n; --n, ++from, ++to)
        if (*from != PIC_TRANSPARENT)
            *to = *from;
}
 */

/* A picture in SRC, w pixels wide, at x and y of a screen. */
static void picture_put(const uint8_t *from, uint16_t w, uint8_t h, uint8_t to, uint8_t x, uint8_t y)
{
    for (; h; --h, ++y, from += w) {
        win(to + (y >> 5));
        row_put(from, WIN + ((uint16_t)(y & 31) << 8) + x, w);
    }
}

#define LETTERS_Y 14
#define DIGITS_Y 90
#define DIGIT_W 24
#define DIGIT_H 30

/* The sea and a beach, made of the blocks of the island. */
static const uint8_t page_map[48] = {
    1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1,
    1, 5, 1, 1, 1, 1, 6, 1,
    36, 37, 38, 36, 37, 39, 36, 37,
    2, 11, 26, 2, 2, 26, 11, 2
};

void view_page(void)
{
    uint8_t to = other_screen(), i, n = g.score > 99 ? 99 : g.score, x, text[3], *p = text;
    pic_t pic;

    blocks_put(page_map, to);
    pic_get(PIC_OVER_LETTERS, &pic);
    for (i = 0; i != 2; ++i) {
        src(pic.page + i);
        picture_put(SRC, 256, 32, to, 0, LETTERS_Y + (i << 5));
    }
    if (n > 9)
        *p++ = n / 10;
    *p++ = n % 10;
    *p++ = 10;                          /* per cent */
    n = p - text;
    src(PAGE_DIGITS);
    x = 128 - 4 - n * (DIGIT_W / 2);
    for (i = 0; i != n; ++i, x += DIGIT_W) {
        if (text[i] == 10)
            x += 8;
        picture_put(SRC + (uint16_t)text[i] * (DIGIT_W * DIGIT_H), DIGIT_W, DIGIT_H, to, x, DIGITS_Y);
    }
    screen_shows = to;
    hidden = 1;
}

/* --- fades --------------------------------------------------------------------------------- */

#define TO_LAYER2 0x54                  /* writes go to its second palette, and it shows */
#define TO_SPRITES 0x24                 /* writes go to the first palette of the sprites */

/* The colours of both palettes, two bytes each, to PAGE_COLOURS. */
static void colours_keep(void)
{
    uint8_t half, i, *p = WIN;

    win(PAGE_COLOURS);
    for (half = 0; half != 2; ++half) {
        ZXN_NEXTREGA(REG_PALETTE_CONTROL, half ? TO_SPRITES : TO_LAYER2);
        i = 0;
        do {
            ZXN_NEXTREGA(REG_PALETTE_INDEX, i);
            *p++ = ZXN_READ_REG(REG_PALETTE_VALUE_8);
            *p++ = ZXN_READ_REG(REG_PALETTE_VALUE_16);
        } while (++i);
    }
}

/* All colours at `level` eighths of their light. */
static void colours_set(uint8_t level)
{
    uint8_t half, i, a, b, r, g_, *p = WIN;

    win(PAGE_COLOURS);
    for (half = 0; half != 2; ++half) {
        ZXN_NEXTREGA(REG_PALETTE_CONTROL, half ? TO_SPRITES : TO_LAYER2);
        ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
        i = 0;
        do {
            a = *p++;
            b = (a & 3) << 1 | *p++ & 1;
            r = (a >> 5) * level >> 3;
            g_ = (a >> 2 & 7) * level >> 3;
            b = b * level >> 3;
            ZXN_NEXTREGA(REG_PALETTE_VALUE_16, r << 5 | g_ << 2 | b >> 1);
            ZXN_NEXTREGA(REG_PALETTE_VALUE_16, b & 1);
        } while (++i);
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, TO_LAYER2);
}

void view_fade(uint8_t in)
{
    static uint8_t dark;
    uint8_t n;

    if (dark != in)                     /* it is like that already */
        return;
    dark = !in;
    for (n = 1; n != 9; ++n) {
        wait_t(130000UL);
        colours_set(in ? n : 8 - n);
        if (copper)
            deck_border(8 - n);
    }
    copper = 0;
}

static const uint16_t gold[7] = { 0x210, 0x320, 0x430, 0x540, 0x650, 0x762, 0x774 };

/* The treasure is on the ship. */
void view_flash(void)
{
    uint8_t i, n;
    uint16_t c;

    for (i = 0; i != 18; ++i) {
        n = i % 12;
        c = gold[n > 6 ? 12 - n : n];
        border = (uint8_t)(c >> 3 & 0xE0) | (uint8_t)(c >> 2 & 0x1C) | (uint8_t)(c >> 1 & 3);
        wait_t(68000UL);
    }
    border = 0;
}

/* --- the start ---------------------------------------------------------------------------- */

/* A figure as four patterns, 1K for each. */
static void patterns_make(void)
{
    uint8_t n, i, y, *to;
    const uint8_t *from;
    pic_t pic;

    for (n = 0; n != FIGURES; ++n) {
        pic_get(PIC_JIM_00 + n, &pic);
        src(pic.page);
        win(PAGE_PATTERNS + (n >> 3));
        to = WIN + ((uint16_t)(n & 7) << 10);
        memset(to, PIC_TRANSPARENT, 1024);
        from = SRC + pic.off;
        for (y = 0; y != (uint8_t)pic.h; ++y, from += FIGURE) {
            i = y;
            if (y > 15)
                i += 16;
            memcpy(to + ((uint16_t)i << 4), from, 16);
            memcpy(to + ((uint16_t)i << 4) + 256, from + 16, 8);
        }
    }
}

void view_start(void)
{
    patterns_make();
    colours_keep();
    memset(has, 0xFF, sizeof has);
    sp_spr_transparency_set(PIC_TRANSPARENT);
    sp_spr_clip_set(0, 255, 0, 191);
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU | 0x40);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
}
