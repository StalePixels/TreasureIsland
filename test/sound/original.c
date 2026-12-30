/* original TAPE NAME: runs one sound of the original's code and prints each change of the
 * speaker: the time in T-states, and the level. The last line has the length.
 * NAME is take, die or dig. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../z80/z80.h"

static uint8_t M[65536];
static int level;
static uint8_t rb(void *u, uint16_t a) { return M[a]; }
static void wb(void *u, uint16_t a, uint8_t v) { M[a] = v; }
static uint8_t in(z80 *z, uint8_t p) { return 255; }
static void out(z80 *z, uint8_t p, uint8_t v)
{
    if ((v >> 4 & 1) != level) printf("%lu %d\n", z->cyc, level = v >> 4 & 1);
}

int main(int n, char **v)
{
    static uint8_t tape[60000];
    FILE *f = fopen(v[1], "rb");
    z80 Z;
    struct { const char *name; uint16_t from, to; } s[] = { {"take", 0xEF83, 0xEF8D}, {"die", 0xE628, 0xE65B}, {"dig", 0xF46C, 0xF480} };
    int i = !strcmp(v[2], "die") ? 1 : !strcmp(v[2], "dig") ? 2 : 0;

    fread(tape, 1, sizeof tape, f);
    memcpy(M + 0x7148, tape + 7193, 35250);
    z80_init(&Z);
    Z.read_byte = rb; Z.write_byte = wb; Z.port_in = in; Z.port_out = out;
    Z.pc = s[i].from; Z.sp = 0x7000; Z.ix = 0xC3A6;
    while (Z.pc != s[i].to) z80_step(&Z);
    printf("%lu end\n", Z.cyc);
    return 0;
}
