/* Glue between emu2413 and the page: memory, a few libc functions, and three entry points.
   Compiled with emu2413.c by build.sh. */
#include <stddef.h>
#include <stdint.h>
#include "emu2413.h"

#define EXPORT(name) __attribute__((export_name(name)))

static uint8_t heap[1 << 17] __attribute__((aligned(16)));
static size_t used;
void *malloc(size_t n) { void *p = heap + used; used += (n + 15) & ~(size_t)15; return used > sizeof heap ? 0 : p; }
void *calloc(size_t a, size_t b) { return malloc(a * b); } /* fm_reset clears the heap */
void free(void *p) { (void)p; }
void *memset(void *d, int c, size_t n) { uint8_t *p = d; while (n--) *p++ = c; return d; }
void *memcpy(void *d, const void *s, size_t n) { uint8_t *p = d; const uint8_t *q = s; while (n--) *p++ = *q++; return d; }

static OPLL *chip;
static int16_t out[8192];
/* One value per internal period of the chip: clock / 72. */
EXPORT("reset") void fm_reset(uint32_t clock) {
    memset(heap, 0, sizeof heap); used = 0;
    chip = OPLL_new(clock, clock / 72);
    OPLL_reset(chip);
}
EXPORT("write") void fm_write(uint32_t reg, uint32_t value) { OPLL_writeReg(chip, reg, value); }
EXPORT("mute") void fm_mute(uint32_t mask) { OPLL_setMask(chip, mask); }
EXPORT("render") int16_t *fm_render(uint32_t n) { for (uint32_t i = 0; i < n && i < 8192; i++) out[i] = OPLL_calc(chip); return out; }
