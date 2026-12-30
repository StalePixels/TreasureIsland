/* The sounds, and the copper's list.
 *
 * The original holds its speaker with counted loops, and nothing else moves meanwhile.
 * sound_make() works out the same times once and makes a level of them for each video line.
 * The frame interrupt puts a frame of levels in the copper's list, and the copper writes one
 * to the DAC on each line. The first AY chip plays a few notes of our own with it.
 *
 * The list has a third instruction for each line. On the ship it takes the sky, the sea and
 * the deck into the border, and scrolls the clouds. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "copper/copper.h"
#include "irq/irq.h"
#include "game.h"

#define SPECTRUM 3500000UL
#define DAC_REG 0x2D                    /* DACs A and D */
#define LINES_MAX 320
#define AHEAD 8                         /* lines from the beam to the first new level */
#define SILENT 128

static uint32_t starts[4], lengths[4];
static uint16_t lines;                  /* in a video frame */

/* --- the samples ------------------------------------------------------------------------- */

static uint32_t at;
static uint8_t line_t, left, high;      /* T-states of the Spectrum in a line, and what is left of it */

static void sample(uint8_t v)
{
    uint16_t n = (uint16_t)at & 0x1FFF;

    if (!n)
        win(PAGE_SOUNDS + (uint8_t)(at >> 13));
    WIN[n] = v;
    ++at;
}

/* The speaker has this level for t T-states. */
static void hold(uint8_t level, uint16_t t)
{
    while (t >= left) {
        if (level)
            high += left;
        t -= left;
        sample(SILENT - 60 + (high >> 1));
        left = line_t;
        high = 0;
    }
    left -= (uint8_t)t;
    if (level)
        high += (uint8_t)t;
}

static void begin(uint8_t n)
{
    starts[n] = at;
    left = line_t;
    high = 0;
}

static void end(uint8_t n)
{
    uint16_t i;

    lengths[n] = at - starts[n];
    for (i = LINES_MAX; i; --i)         /* the last frame can go on after the end */
        sample(SILENT);
}

/* A tone with a half wave of 38 + 13e. */
static void turn(uint16_t e)
{
    hold((uint8_t)e & 1, 38 + 13 * e);
}

static void samples_make(void)
{
    uint16_t e, h, k;
    uint8_t n;

    begin(FX_TAKE);
    for (e = 256; e; --e)
        turn(e);
    end(FX_TAKE);

    begin(FX_DIG);
    for (n = 10; n; --n)
        for (e = 1; e != 257; ++e)
            turn(e);
    end(FX_DIG);

    begin(FX_DIE);
    for (n = 24; n; --n) {
        hold(0, 1820 + 500 * n);          /* it draws and removes the thing */
        for (h = 25 + 256u * n; h; h -= k) {
            k = (h & 15) + 1;
            if (k > h)
                k = h;
            hold(((uint8_t)h | (uint8_t)(h >> 8)) & 16, 37 * k);
        }
    }
    end(FX_DIE);
    starts[FX_KEY] = starts[FX_TAKE];
    lengths[FX_KEY] = lengths[FX_TAKE];
}

/* --- the notes ---------------------------------------------------------------------------- */

typedef struct {
    uint16_t period;                    /* 0: noise */
    uint8_t frames, volume;
    int8_t slide;                       /* for each frame */
} note_t;

static const note_t notes[][5] = {
    { { 84, 3, 12, 0 }, { 56, 12, 13, 0 }, { 0, 0, 0, 0 } },                                    /* take */
    { { 106, 4, 12, 0 }, { 84, 4, 12, 0 }, { 71, 4, 12, 0 }, { 53, 14, 13, 0 }, { 0, 0, 0, 0 } }, /* key */
    { { 0, 6, 14, 0 }, { 0, 6, 14, 0 }, { 0, 0, 0, 0 } },                                       /* dig */
    { { 200, 40, 13, 16 }, { 0, 0, 0, 0 } },                                                    /* die */
    { { 40, 2, 13, 0 }, { 33, 16, 12, 0 }, { 0, 0, 0, 0 } },                                    /* cutlass */
};

static const note_t *note;
static uint8_t gone, again;

static void ay(uint8_t reg, uint8_t value)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, value);
}

static void notes_frame(void)
{
    const note_t *q = note;
    uint16_t p;
    uint8_t v;

    if (!q)
        return;
    if (gone == q->frames) {
        gone = 0;
        note = ++q;
        if (!q->frames) {
            if (again) {
                --again;
                note = q = notes[FX_DIG];
            } else {
                note = 0;
                ay(8, 0);
                ay(9, 0);
                return;
            }
        }
    }
    p = q->period + (int16_t)gone * q->slide;
    v = q->volume - (uint8_t)((uint16_t)gone * q->volume / q->frames);
    if (q->period) {
        ay(0, (uint8_t)p);
        ay(1, p >> 8);
        ay(2, (uint8_t)(p + 1));
        ay(3, p >> 8);
        ay(7, 0x3C);
        ay(9, v >> 1);
    } else {
        ay(6, 12 + gone);
        ay(7, 0x37);
        ay(9, 0);
    }
    ay(8, v);
    ++gone;
}

/* --- the copper's list --------------------------------------------------------------------- */

#define SKY 241                         /* the line where the border has the sky again */

static uint8_t deck, deck_now;          /* the light of the ship's colours, to 8. 0: none */
static uint32_t from;                   /* what the interrupt plays next */
static volatile uint32_t rest;
static uint8_t quiet = 2;               /* frames of silence in the list. 2 are enough */

static uint16_t line_now(void)
{
    uint8_t h, l;

    do {                                /* the two bytes can change between two reads */
        h = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H);
        l = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L);
    } while (h != ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H));
    return (uint16_t)(h & 1) << 8 | l;
}

static uint8_t *send_to;
static uint16_t send_count;

/* Puts send_count levels in the list at send_to, and sends these lines to the copper, from
 * the place that is set. */
static void levels_send(const uint8_t *levels) __naked __z88dk_fastcall __preserves_regs(iyl,iyh)
{
    (void)levels;
__asm
    ld bc,0x243B
    ld a,0x60                 ; the copper data, with a step after each byte
    out (c),a
    inc b
    ld de,(_send_count)
    push de
    ld de,(_send_to)
    ex (sp),hl                ; hl: the count, the levels on the stack
    ex de,hl                  ; de: the count, hl: the list
levels_out:
    ex (sp),hl
    ld a,(hl)
    inc hl
    ex (sp),hl
    outinb
    outinb
    outinb
    ld (hl),a
    outinb
    outinb
    outinb
    dec de
    ld a,d
    or e
    jr nz,levels_out
    pop hl
    ret
__endasm;
}
/* The same in C:
static void levels_send(const uint8_t *levels)
{
    uint16_t n;
    uint8_t i;

    for (n = send_count; n; --n) {
        send_to[3] = *levels++;
        for (i = 6; i; --i)
            ZXN_NEXTREGA(REG_COPPER_DATA, *send_to++);
    }
}
 */

static void list_at(uint16_t line)
{
    uint16_t a = line * 6;

    ZXN_NEXTREGA(REG_COPPER_CONTROL_H, 0xC0 | (uint8_t)(a >> 8));
    ZXN_NEXTREGA(REG_COPPER_CONTROL_L, (uint8_t)a);
    send_to = WIN + a;
}

/* The levels of n lines from `line` on. They can go on in the next page. */
static void levels_put(uint16_t line, uint16_t n)
{
    uint16_t o, k;

    list_at(line);
    while (n) {
        o = (uint16_t)from & 0x1FFF;
        k = 0x2000 - o;
        if (k > n)
            k = n;
        src(PAGE_SOUNDS + (uint8_t)(from >> 13));
        send_count = k;
        levels_send(SRC + o);
        send_to += k * 6;
        from += k;
        n -= k;
    }
}

static void extra(uint16_t line, uint16_t move)
{
    *(uint16_t *)(WIN + line * 6 + 4) = deck ? move : SP_COPPER_NOOP;
    sp_copper_load(line * 3 + 2, (uint16_t *)(WIN + line * 6 + 4), 1);
}

/* A colour for the border, from a line on. */
static void band(uint16_t line, uint8_t r, uint8_t g_, uint8_t b)
{
    r = r * deck >> 3;
    g_ = g_ * deck >> 3;
    b = b * deck >> 3;
    extra(line, SP_COPPER_MOVE(0x4A, r << 5 | g_ << 2 | b >> 1));
}

/* A change in a line shows from the next line on. */
static void deck_change(void)
{
    band(7, 2, 4, 7);
    band(15, 2, 5, 7);
    band(23, 3, 6, 7);
    extra(31, SP_COPPER_MOVE(0x16, 0));
    band(32, 0, 1, 3);
    band(63, 3, 1, 0);
    band(95, 2, 1, 0);
    band(SKY, 1, 4, 7);
    extra(lines - 2, SP_COPPER_MOVE(0x16, scroll));
    deck_now = deck;
    if (!deck)
        ZXN_NEXTREG(REG_LAYER_2_OFFSET_X, 0);
}

void sound_frame(void)
{
    uint16_t line;
    uint8_t slot2 = ZXN_READ_REG(REG_MMU2), slot3 = ZXN_READ_REG(REG_MMU3);

    win(PAGE_LIST);
    if (deck != deck_now)
        deck_change();
    if (deck)
        extra(lines - 2, SP_COPPER_MOVE(0x16, scroll));
    if (rest || quiet != 2) {
        if (rest) {
            quiet = 0;
            rest = rest > lines ? rest - lines : 0;
        } else {
            ++quiet;
            from = starts[FX_TAKE] + lengths[FX_TAKE];      /* the silence after it */
        }
        line = line_now() + AHEAD;
        if (line >= lines)
            line = 0;
        levels_put(line, lines - line);
        if (line)
            levels_put(0, line);
    }
    ZXN_NEXTREGA(REG_MMU2, slot2);
    ZXN_NEXTREGA(REG_MMU3, slot3);
    notes_frame();
}

void deck_border(uint8_t light)
{
    deck = light;
}

static void lines_count(void)
{
    uint16_t n, last = 0;

    sp_scanline_wait(1);
    while ((n = line_now()) >= last)
        last = n;
    lines = last + 1;
    if (lines > LINES_MAX)
        lines = LINES_MAX;
    frame_t = lines < 290 ? SPECTRUM / 60 : SPECTRUM / 50;
    line_t = (uint8_t)(frame_t / lines);
}

void sound_make(void)
{
    uint16_t *p = (uint16_t *)WIN, n;

    lines_count();
    samples_make();
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);     /* the DACs */
    sp_copper_mode(SP_COPPER_STOP);
    win(PAGE_LIST);
    for (n = 0; n != lines; ++n) {
        *p++ = SP_COPPER_WAIT(n, 38);
        *p++ = SP_COPPER_MOVE(DAC_REG, SILENT);
        *p++ = SP_COPPER_NOOP;
    }
    *p = SP_COPPER_HALT;
    sp_copper_load(0, (uint16_t *)WIN, lines * 3 + 1);
    sp_copper_mode(SP_COPPER_FRAME);
}

/* --- what the game asks for ---------------------------------------------------------------- */

void sound_off(void)
{
    __asm
    di
    __endasm;
    rest = 0;
    note = 0;
    ay(8, 0);
    ay(9, 0);
    ay(10, 0);
    __asm
    ei
    __endasm;
}

void sound(uint8_t fx)
{
    uint8_t n = fx == FX_CUTLASS ? FX_TAKE : fx;

    sound_off();
    again = fx == FX_DIG ? 4 : 0;
    gone = 0;
    __asm
    di
    __endasm;
    from = starts[n];
    rest = lengths[n];
    note = notes[fx];
    __asm
    ei
    __endasm;
}
