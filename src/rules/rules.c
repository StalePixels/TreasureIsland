/* The rules of the game. docs/map.md describes them. A comment that starts with "Fault"
 * marks a mistake of the original that is here on purpose. */
#include <stdint.h>
#include <string.h>

#include "rules/rules.h"

/* The time of the original, in T-states. */
#ifndef T_THING
#define T_ISLAND 22960u                 /* a pass on the island in which nothing moves */
#define T_DOCK 1000u
#define T_DECK 42200u
#define T_THING 7900u                   /* to draw or to remove a thing */
#define T_LOOK 1800u                    /* to look at the cells below a thing */
#endif

#define EMPTY 0x07
#define OWN 0x05                        /* the cutlass that Jim throws */
#define BRIGHT 0x40                     /* the cells of all other things */

#define JIM_LEFT 0xC3B0u
#define JIM_RIGHT 0xC4D0u
#define JIM_UP 0xC5F0u
#define JIM_DOWN 0xC710u
#define SHAPE 72                        /* bytes of a picture */

#define KEY_ROOM 48
#define SHED_ROOM 61
#define SHIP_ROOM 29
#define SHED ORIG(0xC169)               /* the block with the door */
#define SHED_SHUT 22
#define SHED_OPEN 23
#define SHIP ORIG(0xBB5E)               /* two blocks between the island and the ship */

/* --- things and cells -------------------------------------------------------------------- */

static uint8_t *cells_at(uint8_t x, uint8_t y)
{
    return cells[(uint8_t)(0xC0 - y) >> 3] + (x >> 3);
}

static void paint(thing_t *t, uint8_t attr)
{
    uint8_t *p, n;

    if (!(t->on & 0x80))
        return;
    spent += T_THING;
    p = cells_at(t->x, t->y);
    for (n = 4; n; --n) {
        p[0] = attr;
        p[1] = attr;
        p[2] = attr;
        p += 32;
    }
}

#define show(t) paint(t, (t)->attr)
#define hide(t) paint(t, EMPTY)

static uint8_t blocked, look_row;       /* look_row: 4 for the first row of cells, 1 for the last */

#define GUARD(a) ((a) == 0x43 || (a) == 0x44)

/* The first bright cell of the 3 x 4 at a place, or 0. blocked: another cell is not empty.
 * past: the cells of a guard do not count. */
static uint8_t look(uint8_t x, uint8_t y, uint8_t past)
{
    uint8_t *p = cells_at(x, y), r, c, a;

    spent += T_LOOK;
    blocked = 0;
    for (r = 4; r; --r) {
        for (c = 3; c; --c) {
            a = *p++;
            if (a & BRIGHT) {
                if (past && GUARD(a))
                    continue;
                look_row = r;
                return a;
            }
            if (a != EMPTY)
                blocked = 1;
        }
        p += 29;
    }
    return 0;
}

static void get_thing(thing_t *t, uint16_t from)
{
    uint8_t *p = ORIG(from);

    t->x = p[0];
    t->y = p[1];
    t->shape = p[6] | (uint16_t)p[7] << 8;
    t->attr = p[8];
    t->on = p[9];
}

/* A thing goes down into the ground. */
static void die(thing_t *t)
{
    uint8_t *p, n, line;

    if (t->on & 0x80) {
        line = 0xC0 - t->y;
        p = cells_at(t->x, t->y);
        for (n = ((uint8_t)(line + 25) >> 3) - (line >> 3) + 1; n; --n, p += 32)
            p[0] = p[1] = p[2] = EMPTY;
    }
    on_die(t);
}

/* One life less. 1: it was the last. */
static uint8_t life_gone(void)
{
    if (--g.lives)
        return 0;
    g.over = 1;
    return 1;
}

/* --- rooms ------------------------------------------------------------------------------- */

void rules_room(uint8_t room)
{
    uint8_t *map = MAP(room), *from, *to = cells[0], r, c, i;

    for (r = 6; r; --r) {
        for (c = 8; c; --c, to += 4) {
            from = block_cells[*map++];
            for (i = 4; i; --i) {
                to[0] = from[0];
                to[32] = from[1];
                to[64] = from[2];
                to[96] = from[3];
                from += 4;
                ++to;
            }
            to -= 4;
        }
        to += 96;
    }
}

void rules_page(uint8_t attr)
{
    memset(cells, attr, 24 * 32 + 1);
}

static void room_things(void)
{
    uint8_t n = g.room - ROOM_FIRST, f, kind;

    g.guard[0].on = g.guard[1].on = 0;
    rules_room(g.room);
    if (g.room < ROOM_FIRST)
        return;
    f = FLAGS[n];
    g.guard[f & 0x40 ? 0 : 1].on = f & 0x80;
    g.guard[0].x = g.guard[1].x = *ORIG(0xEB23 + n);
    g.guard[0].y = g.guard[1].y = *ORIG(0xEB63 + n);
    show(&g.guard[0]);
    show(&g.guard[1]);
    kind = f & 7;
    g.item.on = 0;
    if (!kind)
        return;
    g.item.shape = kind == 6 ? 0xE4BE : 0xDFEC + SHAPE * kind;
    g.item.x = *ORIG(0xEBA3 + n);
    g.item.y = *ORIG(0xEBE3 + n);
    g.item.attr = *ORIG(0xED4E + kind);
    g.item.on = 0x80;
    show(&g.item);
}

static void show_room(uint8_t wipe)
{
    room_things();
    show(&g.jim);
    on_room(wipe);
}

/* The room again, after a change in it. */
static void room_again(void)
{
    room_things();
    show(&g.jim);
    show(&g.silver);
    if (g.cut.on & 0x80) {              /* a cutlass in the air falls */
        show(&g.cut);
        g.cut.on = 1;
    }
    on_room(0);
}

static void room_start(void)
{
    g.cut.on = g.own.on = g.silver.on = 0;
    g.silver_t = g.cut_t = 0;
    show_room(0);
}

static void enter(void)
{
    g.before = g.entry;
    g.entry.room = g.room;
    g.entry.x = g.jim.x;
    g.entry.y = g.jim.y;
    room_start();
}

/* Jim dies on the island. He starts again where he came into the room before. */
static void jim_dies(void)
{
    die(&g.jim);
    if (life_gone())
        return;
    g.have = 0;
    g.entry = g.before;
    g.room = g.entry.room;
    g.jim.x = g.entry.x;
    g.jim.y = g.entry.y;
    room_start();
}

/* --- Jim --------------------------------------------------------------------------------- */

/* The next of the four pictures from `first`. The first when the last was another. */
static uint16_t step_on(uint16_t was, uint16_t first)
{
    if (was == first || was == first + SHAPE || was == first + 2 * SHAPE)
        return was + SHAPE;
    return first;
}

/* 1: the pause is over, and the colour of the border was the last of the row. */
static uint8_t hold(void)
{
    uint8_t colour = 1;

    do {
        on_hold(colour);
        colour = (colour + 1) & 7;
        on_keys();
    } while (!(keys & K_RESUME));
    return !colour;
}

static void take(uint8_t points, uint8_t colour)
{
    g.score += points;
    FLAGS[g.room - ROOM_FIRST] &= 0xE0;
    on_sound(S_TAKE, colour);
    room_again();
}

static void take_cutlass(void)
{
    g.have = 1;
    g.armed = 1;
}

/* Jim touches a thing. 0: nothing happens and he can go on. */
static uint8_t touch(uint8_t a)
{
    switch (a) {
    case 0x43: case 0x44: case 0x41:
        break;
    case 0x68:
        take_cutlass();
        take(0, 0);
        return 1;
    case 0x42:
        take(1, 2);
        return 1;
    case 0x47:
        take(2, 7);
        return 1;
    case 0x46:
        if (g.room == KEY_ROOM) {
            on_sound(S_KEY, 6);
            *SHED = SHED_OPEN;
            on_open();
        }
        take(2, 6);
        return 1;
    case 0x45:
        if (g.cut.on == 0x80)
            break;
        FLAGS[g.room - ROOM_FIRST] &= ~0x20;
        take_cutlass();
        g.cut.on = 0;
        room_again();
        on_sound(S_CUTLASS, 0);
        return 1;
    default:
        return 0;
    }
    hide(&g.jim);
    g.armed = 0;
    jim_dies();
    return 1;
}

static void throw_own(void)
{
    uint16_t shape = 0xD82C;

    if (!g.have || g.own.on)
        return;
    g.have = 0;
    g.own_dx = -2;
    g.own_dy = 0;
    if (g.jim.shape >= JIM_UP) {
        g.own_dx = 0;
        g.own_dy = 2;
        shape = 0xDA6C;
        if (g.jim.shape >= 0xC700) {
            g.own_dy = -2;
            shape = 0xDB8C;
        }
    } else if (g.jim.shape >= 0xC400) {
        g.own_dx = 2;
        shape = 0xD94C;
    }
    g.own.shape = shape;
    g.own.x = g.jim.x + g.own_dx;
    g.own.y = g.jim.y + g.own_dy;
    g.own.attr = OWN;
    g.own.on = 0x80;
    show(&g.own);
    show(&g.jim);
    g.armed = 0;
}

static void walk(void)
{
    uint8_t x, y, a;

    on_keys();
    if (keys & K_FIRE && !(keys & (K_UP | K_DOWN | K_LEFT | K_RIGHT))) {
        throw_own();
        return;
    }
    x = g.jim.x;
    y = g.jim.y;
    if (keys & (K_UP | K_DOWN)) {
        g.next = step_on(g.next, keys & K_UP ? JIM_UP : JIM_DOWN);
        hide(&g.jim);
        x &= 0xF8;
        g.jim.x = x;
        y += keys & K_UP ? 2 : -2;
    } else if (keys & K_LEFT) {
        g.next = JIM_LEFT;
        hide(&g.jim);
        x -= 2;
    } else if (keys & K_RIGHT) {
        g.next = JIM_RIGHT;
        hide(&g.jim);
        x += 2;
    } else {
        if (keys & K_HOLD)
            hold();
        else if ((keys & (K_QUIT | K_RESUME)) == (K_QUIT | K_RESUME))
            g.over = 1;
        return;
    }
    if (!x) {
        g.jim.x = 0xEE;
        --g.room;
        enter();
        return;
    }
    if (x >= 0xEF) {
        g.jim.x = 2;
        ++g.room;
        enter();
        return;
    }
    /* Fault: at the edge where Jim came in from above or below, a step to the side takes
     * him back to the other room. */
    if (y >= 0xC0) {
        g.jim.y = 0x18;
        g.room += 8;
        enter();
        return;
    }
    if (y < 0x19) {
        g.jim.y = 0xC0;
        g.room -= 8;
        enter();
        return;
    }
    a = look(x, y, 0);
    if (a && touch(a))
        return;
    if (!blocked) {
        g.jim.x = x;
        g.jim.y = y;
        g.jim.shape = g.next;
    }
    show(&g.jim);
}

/* --- the others on the island ------------------------------------------------------------ */

static void guards_move(void)
{
    if (++g.guard_t != 25)
        return;
    g.guard_t = 0;
    hide(&g.guard[0]);
    hide(&g.guard[1]);
    g.guard[0].shape = step_on(g.guard[0].shape, 0xD14E);
    g.guard[1].shape = step_on(g.guard[1].shape, 0xD4B8);
    show(&g.guard[0]);
    show(&g.guard[1]);
}

/* A guard throws when Jim is near his line. He has one cutlass for each visit. */
static void guard_throws(void)
{
    uint8_t x, y, left, right, jim;

    if (g.cut.on || (FLAGS[g.room - ROOM_FIRST] & 0xA0) != 0xA0)
        return;
    y = g.guard[0].y - 8;
    if (y >= g.jim.y || (uint8_t)(y + 16) < g.jim.y)
        return;
    x = g.guard[0].x;
    left = x < 0x40 ? 2 : x - 0x40;
    right = x > 0xB7 ? 0xE8 : x + 0x48;
    jim = g.jim.x;
    if (jim < x && jim >= left) {
        g.cut_dx = -2;
        g.cut.shape = 0xD82C;
    } else if (jim >= x && jim < right) {
        g.cut_dx = 2;
        g.cut.shape = 0xD94C;
    } else
        return;
    g.cut.x = x;
    g.cut.y = g.guard[0].y;
    g.cut.on = 0x80;
    show(&g.cut);
}

static void cut_moves(void)
{
    uint8_t x;

    if (!(g.cut.on & 0x80))
        return;
    x = g.cut.x + g.cut_dx;
    if (x < 0xE6 && x >= 4 && ++g.cut_t != 40) {
        hide(&g.cut);
        if (!look(x, g.cut.y, 1) && !blocked) {
            g.cut.x = x;
            show(&g.cut);
            return;
        }
        show(&g.cut);
    }
    g.cut_t = 1;
    g.cut.on = 1;
}

/* Fault: the original draws another thing here, most often Jim, in place of Silver. So Silver
 * is at the place where Jim came in, but nobody sees or feels him until the room is drawn
 * again, when Jim takes something. */
static void silver_comes(void)
{
    if (!g.found || g.silver.on || ++g.silver_t != 50)
        return;
    g.silver_t = 0;
    g.silver.x = g.entry.x;
    g.silver.y = g.entry.y;
    g.silver.on = 0x80;
    spent += T_THING;
}

static void guard_dies(void)
{
    die(&g.guard[g.guard[0].on & 0x80 ? 0 : 1]);
    g.guard[0].on = g.guard[1].on = 0;
    FLAGS[g.room - ROOM_FIRST] &= 0x5F;
    ++g.score;
}

/* The byte of the original's screen at a line and a column: the room, and what is in it. */
static uint8_t byte_at(uint8_t line, uint8_t col)
{
    thing_t *t;
    uint8_t b = orig_byte(FIRST_BLOCKS + 144u * MAP(g.room)[(line >> 5 << 3) + (col >> 2)] + 36u * (col & 3) + 9u * (line >> 3 & 3) + (line & 7));
    uint8_t up, c;
    uint16_t a;

    for (t = &g.jim; t != &g.own; ++t) {
        up = line - (uint8_t)(0xC0 - t->y);
        c = col - (t->x >> 3);
        if (!t->on || c >= 3 || up >= (t->shape == 0xE4BE ? 20 : 24))
            continue;
        a = t->shape + SHAPE * (uint8_t)(((t->x & 7) + 1) >> 1) + 3 * up + c;
        if (t == &g.jim && a < JIM_LEFT + 16 * SHAPE)
            a += g.armed ? 0xC83Au - JIM_LEFT : 0x79CDu - JIM_LEFT;
        b ^= orig_byte(a);
    }
    return b;
}

/* Fault: when a cutlass of Jim hits something bright, the original goes on with its look, but
 * now in the pixels below the cutlass. It takes a byte with the value of a guard's colour for
 * a guard. So one hit can count twice, and a hit on a thing can kill the guard of the room. */
static void look_below(void)
{
    uint16_t at, i;
    uint8_t line, col, more = 0;

    line = 0xC0 - g.own.y + 24;
    at = (uint16_t)(line >> 6) << 11 | (uint16_t)(line & 7) << 8 | (line << 2 & 0xE0) | g.own.x >> 3;
    for (i = 255 + 3 * (look_row - 1); i; --i) {
        ++at;
        if (i <= 3 * (look_row - 1) && !more--) {   /* the rest of the 3 x 4 */
            at += 29;
            more = 2;
        }
        if (at >= 0x1800)
            return;
        line = (at >> 11) << 6 | (at >> 2 & 0x38) | (at >> 8 & 7);
        col = at & 31;
        if (GUARD(byte_at(line, col))) {
            guard_dies();
            return;
        }
    }
}

static void own_moves(void)
{
    uint8_t x, y, a;

    if (!(g.own.on & 0x80))
        return;
    x = g.own.x + g.own_dx;
    y = g.own.y + g.own_dy;
    if (x < 0xE6 && x >= 4 && y < 0xBE && y >= 0x1A && ++g.own_t != 40) {
        hide(&g.own);
        a = look(x, y, 0);
        if (!a && !blocked) {
            g.own.x = x;
            g.own.y = y;
            show(&g.own);
            return;
        }
        if (GUARD(a))
            guard_dies();
        show(&g.own);
        hide(&g.own);
        if (a)
            look_below();
        g.own.on = 0;
    }
    hide(&g.own);
    g.own_t = 0;
    g.own.on = 0;
    g.have = 0;
}

/* Something is on Jim. */
static uint8_t jim_hit(void)
{
    uint8_t *p = cells_at(g.jim.x, g.jim.y), r, c;

    for (r = 4; r; --r, p += 29)
        for (c = 3; c; --c, ++p)
            if (*p != EMPTY && *p != OWN)
                return 1;
    return 0;
}

static uint8_t goals(void)
{
    if (g.room == SHIP_ROOM) {
        if (g.found != 1 || g.jim.x >= 0x86)
            return 0;
        g.score += 5;
        return 1;
    }
    if (g.room != SHED_ROOM || *SHED != SHED_OPEN || g.jim.x < 0x78 || g.jim.y >= 0x60)
        return 0;
    *SHED = SHIP[0] = SHIP[1] = 2;
    on_open();
    g.have = 0;
    g.armed = 0;
    on_sound(S_DIG, 0);
    room_again();
    g.found = 1;
    g.score += 5;
    return 0;
}

void rules_island(void)
{
    memcpy(FLAGS, ORIG(0xEC63), 64);
    g.lives = 3;
    get_thing(&g.jim, 0xEEC9);
    g.jim.attr = EMPTY;
    g.jim.on = 0x80;
    g.room = g.entry.room = *ORIG(0xEEC6);
    g.entry.x = *ORIG(0xEEC7);
    g.entry.y = *ORIG(0xEEC8);
    SHIP[0] = 1;
    SHIP[1] = 40;
    *SHED = SHED_SHUT;
    g.found = 0;
    enter();
}

uint8_t island_pass(void)
{
    spent += T_ISLAND;
    guards_move();
    walk();
    if (g.over)
        return 0;
    guard_throws();
    cut_moves();
    silver_comes();
    own_moves();
    if (jim_hit()) {
        jim_dies();
        if (g.over)
            return 0;
    }
    return goals();
}

/* --- the dock ---------------------------------------------------------------------------- */

void rules_dock(void)
{
    uint8_t i;

    g.room = ROOM_DOCK;
    g.lives = 3;
    g.score = g.have = g.found = g.armed = g.over = 0;
    get_thing(&g.jim, 0xE75E);
    for (i = 0; i != 3; ++i) {
        get_thing(&g.walker[i], 0xE768 + 10 * i);
        memcpy(&g.walk[i], ORIG(0xE786 + 3 * i), 3);
    }
    room_things();
    show(&g.jim);
    for (i = 0; i != 3; ++i)
        show(&g.walker[i]);
    on_room(1);
}

static void walkers_move(void)
{
    thing_t *t = g.walker;
    walk_t *w = g.walk;
    uint8_t n;

    for (n = 3; n; --n, ++t, ++w) {
        hide(t);
        t->x += w->dx;
        if (t->x < 3 || t->x >= 0xE6) {
            w->dx = -w->dx;
            w->dy = -w->dy;
            w->t = 0;
            t->shape = t->shape == 0xDCCA ? 0xDDEA : 0xDCCA;
        }
        if (++w->t == 3) {
            w->t = 0;
            t->y += w->dy;
        }
        show(t);
    }
}

static uint8_t dock_walk(void)
{
    uint8_t x = g.jim.x, y = g.jim.y;

    on_keys();
    if (keys & (K_UP | K_DOWN)) {
        g.dock_next = step_on(g.dock_next, keys & K_UP ? JIM_UP : JIM_DOWN);
        hide(&g.jim);
        x &= 0xF8;
        g.jim.x = x;
        y += keys & K_UP ? 1 : -1;
    } else if (keys & K_LEFT) {
        g.dock_next = JIM_LEFT;
        hide(&g.jim);
        x -= 2;
    } else if (keys & K_RIGHT) {
        g.dock_next = JIM_RIGHT;
        hide(&g.jim);
        x += 2;
    } else {
        if (keys & K_HOLD)
            hold();
        else if ((keys & (K_QUIT | K_RESUME)) == (K_QUIT | K_RESUME))
            g.over = 1;
        return 0;
    }
    if (x < 4)
        x = 4;
    if (x >= 0xE6)
        x = 0xE6;
    if (y < 0x20)
        y = 0x20;
    if (look(x, y, 0)) {
        show(&g.jim);
        return 1;
    }
    if (!blocked) {
        g.jim.x = x;
        g.jim.y = y;
        g.jim.shape = g.dock_next;
    }
    show(&g.jim);
    return 0;
}

uint8_t dock_pass(void)
{
    spent += T_DOCK;
    if (dock_walk()) {
        die(&g.jim);
        if (life_gone())
            return 0;
        g.jim.x = *ORIG(0xE75E);
        g.jim.y = *ORIG(0xE75F);
        show(&g.jim);
    }
    if (g.over)
        return 0;
    walkers_move();
    if (look(g.jim.x, g.jim.y, 0)) {
        die(&g.jim);
        get_thing(&g.jim, 0xE75E);
        show(&g.jim);
        if (life_gone())
            return 0;
    }
    return g.jim.y >= 0x9E && g.jim.x >= 0xB7 && g.jim.x < 0xC3;
}

/* --- the ship ---------------------------------------------------------------------------- */

void rules_deck(void)
{
    uint8_t i;

    g.room = ROOM_DECK;
    get_thing(&g.jim, 0xE6AF);
    room_things();
    show(&g.jim);
    for (i = 0; i != 3; ++i)
        show(&g.arm[i]);
    on_room(1);
}

static void arms_move(void)
{
    thing_t *t = g.arm;
    uint8_t n;

    for (n = 3; n; --n, ++t) {
        hide(t);
        t->shape += SHAPE;
        if (t->shape == 0xE034)
            t->shape = 0xDF14;
        show(t);
    }
}

/* 1: Jim jumps off the ship. */
static uint8_t deck_jim(void)
{
    uint8_t x;

    if (!g.jumps) {
        on_keys();
        if (!(keys & K_FIRE)) {
            if (keys & K_LEFT) {
                hide(&g.jim);
                x = g.jim.x - 2;
                g.jim.x = x < 2 ? 2 : x;
                g.jim.shape = JIM_LEFT;
                show(&g.jim);
            } else if (keys & K_RIGHT) {
                hide(&g.jim);
                g.jim.x += 2;
                g.jim.shape = JIM_RIGHT;
                show(&g.jim);
            } else if (keys & K_HOLD)
                return hold();          /* Fault: one pause in eight ends the scene */
            else if ((keys & (K_QUIT | K_RESUME)) == (K_QUIT | K_RESUME))
                g.over = 1;
            return 0;
        }
        g.jumps = 1;
        g.jump_at = 0;
        g.jump_dx = keys & K_LEFT ? -2 : keys & K_RIGHT ? 2 : 0;
    }
    hide(&g.jim);
    g.jim.y += *ORIG(0xE8CB + g.jump_at);
    x = g.jim.x + g.jump_dx;
    if (x < 2)
        x = 2;
    if (x >= 0xEC) {
        g.jumps = 0;
        return 1;
    }
    g.jim.x = x;
    show(&g.jim);
    if (++g.jump_at == 23)
        g.jumps = 0;
    return 0;
}

/* The rats on the deck, and the arms above them. An arm hits unless it is up. */
static uint8_t deck_hit(void)
{
    uint8_t x = g.jim.x, n;

    if (!g.jumps)
        return (x >= 0x1C && x < 0x3C) || (x >= 0x5C && x < 0x7C) || (x >= 0x9A && x < 0xBC) || x >= 0xD8;
    if (x >= 0x20 && x < 0x34)
        n = 0;
    else if (x >= 0x60 && x < 0x74)
        n = 1;
    else if (x >= 0xA0 && x < 0xB4)
        n = 2;
    else
        return 0;
    return g.arm[n].shape != 0xDF14;
}

static uint8_t deck_step(void)
{
    spent = T_DECK;
    if (++g.arm_t == 18) {
        arms_move();
        g.arm_t = 0;
    }
    if (deck_jim()) {
        g.score += g.lives;
        return 1;
    }
    if (g.over || !deck_hit())
        return 0;
    g.jumps = 0;
    die(&g.jim);
    if (!life_gone()) {
        rules_page(0);
        rules_deck();
    }
    return 0;
}

/* On the ship the original colours the border in its interrupt, and that takes half of the time. */
uint8_t deck_pass(void)
{
    uint32_t before = spent;
    uint8_t r = deck_step();

    spent = before + 2 * spent;
    return r;
}

/* --- the start --------------------------------------------------------------------------- */

void rules_reset(void)
{
    uint8_t i;

    memset(&g, 0, sizeof g);
    memset(cells, 0, sizeof cells);
    get_thing(&g.guard[0], 0xD144);
    get_thing(&g.guard[1], 0xD4AE);
    get_thing(&g.silver, 0xCCBA);
    get_thing(&g.cut, 0xD818);
    for (i = 0; i != 3; ++i)
        get_thing(&g.arm[i], 0xE65C + 10 * i);
    g.dock_next = JIM_LEFT;
    g.next = JIM_RIGHT;
    g.guard_t = *ORIG(0xEDB0);
    g.cut_t = *ORIG(0xEE57);
}

#ifdef HOST
void test_enter(void) { enter(); }
uint8_t test_byte(uint8_t line, uint8_t col) { return byte_at(line, col); }
#endif
