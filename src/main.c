/* The start, the frame interrupt, and the state that has to be in main memory. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "file/file.h"
#include "splash/splash.h"
#include "game.h"

uint32_t frame_t;

game_t g;
uint8_t keys;
uint8_t cells[25][32];
uint8_t block_cells[BLOCKS][16];
uint32_t spent;
uint16_t pass_count;
uint8_t attributes[SLOTS * 4 * 5], wants[SLOTS], rows[SLOTS], has[SLOTS], has_rows[SLOTS];

uint8_t screen_shows = PAGE_SCREEN_A, border, sinks_by, map_new, scroll;
thing_t *sinks;

volatile uint8_t frames;
static uint8_t vectors[32 + 31];

static void frame_interrupt(void)
{
    ++frames;
    sound_frame();
}

uint8_t orig_byte(uint16_t address)
{
    return sp_peek(address - FIRST_ORIG, PAGE_ORIG);
}

static void load(void)
{
    uint8_t i, b, *p;

    load_group(GROUP_LAND);
    load_group(GROUP_CAST);
    load_palette(SET_CAST, RPC_SELECT_SPRITES_PALETTE_0);
    load_palette(SET_LAND, RPC_SELECT_LAYER_2_PALETTE_1);
    sp_nex_data_seek(0UL - SIZE_OWN);
    b = sp_mmu_slot_get(3);
    for (i = 0; i <= GROUND_PAGES; ++i) {
        sp_mmu_slot_map(3, i == GROUND_PAGES ? PAGE_DIGITS : PAGE_GROUND + i);
        sp_nex_data_read((void *)0x6000, 8192);
    }
    sp_mmu_slot_map(3, b);
    p = block_cells[0];
    for (b = 0; b != BLOCKS; ++b)
        for (i = 0; i != 16; ++i)
            *p++ = orig_byte(FIRST_BLOCKS + 144u * b + 9 * i + 8);
}

int main(void)
{
    intrinsic_di();
    sp_far16(splash_show, SP_BANK16(BANK_SPLASH));      /* first: the start-up takes its bank */
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);  /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load();

    /* From here on the original is in MMU0 and MMU1, and no file is read. */
    ZXN_NEXTREGA(REG_MMU0, PAGE_ORIG + 2);
    ZXN_NEXTREGA(REG_MMU1, PAGE_ORIG + 3);
    sound_make();
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & ~31), frame_interrupt);
    sp_far16(game_run, SP_BANK16(BANK_VIEW));
    for (;;)
        ;
}
