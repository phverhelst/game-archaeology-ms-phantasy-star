/* Asks the original code about every block of the three planets: block read, terrain
   and eight possible monsters. Also checks the drawing of the 11 map sheets.
   Build: gcc -O2 -I path/to/z80 tests/map_reference.c path/to/z80/z80.c -o map_reference
   Usage: map_reference ROM_USA_Europe_Rev_3.sms
   Lines "R planet x y block terrain m0..m7" (0: none) and "S sheet column row crc" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"

static uint8_t rom[0x80000], ram[0x2000], vram[0x4000], page[3], addr_lo, status;
static int first = 1, code;
static uint16_t vaddr;
static unsigned long vwrites;

static uint8_t rd(void *u, uint16_t a) {
    (void)u;
    if (a < 0x400) return rom[a];
    if (a < 0xC000) return rom[(page[a >> 14] & 31) * 0x4000 + (a & 0x3FFF)];
    return ram[a & 0x1FFF];
}
static void wr(void *u, uint16_t a, uint8_t v) {
    (void)u;
    if (a >= 0xC000) ram[a & 0x1FFF] = v;
    if (a >= 0xFFFD) page[a - 0xFFFD] = v;
}
static uint8_t in(z80 *z, uint8_t p) {
    (void)z;
    if (p >= 0xC0) return 0xFF;
    if (p >= 0x80) { uint8_t s = status; first = 1; if (p & 1) { status = 0; return s; } return 0; }
    return p & 1 ? 0 : 0;
}
static void out(z80 *z, uint8_t p, uint8_t v) {
    (void)z;
    if (p < 0x80 || p >= 0xC0) return;
    if (!(p & 1)) { first = 1; if (code != 3) { vram[vaddr] = v; vwrites++; } vaddr = (vaddr + 1) & 0x3FFF; return; }
    if (first) addr_lo = v; else { vaddr = (v & 63) << 8 | addr_lo; code = v >> 6; }
    first = !first;
}
static z80 z;
static unsigned long line_cycles = 228, lines = 262, next_v, frames;
static int irq;
static void hook(void);

static void step(void) {
    hook();
    if (z.pc == 0xDFF0 || z.pc == 0x1656 || z.pc == 0x1602) return;
    z80_step(&z);
    if (irq && z.cyc >= next_v) {
        next_v += line_cycles * lines; frames++; status |= 0x80;
        z80_gen_int(&z, 0xFF);
    }
}
static unsigned long call(uint16_t pc, uint8_t a) {
    unsigned long t = z.cyc;
    z.sp = 0xCAF0; ram[0xAF0] = 0xF0; ram[0xAF1] = 0xDF; /* return to $DFF0 */
    z.pc = pc; z.a = a;
    while (z.pc != 0xDFF0) step();
    return z.cyc - t;
}
static unsigned crc(const uint8_t *p, int n) {
    unsigned c = ~0u;
    while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0); }
    return ~c;
}
static void boot(void) {
    memset(&z, 0, sizeof z); z80_init(&z);
    z.read_byte = rd; z.write_byte = wr; z.port_in = in; z.port_out = out;
    page[0] = 0; page[1] = 1; page[2] = 2; z.interrupt_mode = 1;
}


static int dice[4], nth;
static uint16_t word(int a) { return rom[a] | rom[a + 1] << 8; }
static void ret(void) { z.pc = ram[z.sp & 0x1FFF] | ram[(z.sp + 1) & 0x1FFF] << 8; z.sp += 2; }
static void hook(void) {
    if (z.pc == 0x05B1) { z.a = dice[nth++ & 3]; ret(); }
    if (z.pc == word(0x6AEB)) ret();
}
static void sheet(int m) {
    const uint8_t *r = rom + 0xDF1 + 14 * m;
    ram[0x308] = m; ram[0x260] = r[0]; ram[0x261] = r[1]; ram[0x262] = r[2]; ram[0x263] = r[9];
}
int main(int c, char **v) {
    FILE *f = c == 2 ? fopen(v[1], "rb") : 0;
    if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom || crc(rom, sizeof rom) != 0x00BEF1D7) {
        fprintf(stderr, "usage: %s ROM_USA_Europe_Rev_3.sms\n", v[0]); return 1;
    }
    boot();
    for (int m = 0; m < 3; m++) for (int y = 0; y < 96; y++) for (int x = 0; x < 128; x++) {
        /* the game's teleport routine places the player on the block */
        ram[0x1F00] = m; ram[0x1F01] = (y / 12) << 4 | y % 12; ram[0x1F02] = x;
        z.h = 0xDF; z.l = 0; z.sp = 0xCAF0; z.pc = 0x787B;
        while (z.pc != 0x7908) step();
        sheet(m);
        call(0x723D, 0);
        call(0x7764, 0x14);
        int attr = z.a;
        printf("R %d %d %d %d %d", m, x, y, ram[0x2E5], attr);
        for (int k = 0; k < 8; k++) {
            dice[0] = 0; dice[1] = k; nth = 0; ram[0x2E6] = 0;
            call(0x5F63, 0);
            printf(" %d", ram[0x2E6]);
        }
        printf("\n");
    }
    for (int m = 0; m < 11; m++) for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
        ram[0x301] = 0; ram[0x302] = x; ram[0x304] = 0; ram[0x305] = 0; ram[0x306] = y; sheet(m); ram[0x30E] = 0;
        call(0x723D, 0);
        call(0x744B, 0);
        printf("S %d %d %d %08x\n", m, x, y, crc(ram + 0x1000, 0x600));
    }
    return 0;
}
