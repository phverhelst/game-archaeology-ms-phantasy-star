/* Makes the original code play whole battles, with imposed randomness, as a
   reference for the explorer's simulator. USA/Europe Rev 3 ROM.
   Build: gcc -O2 -I path/to/z80 tests/battle_reference.c path/to/z80/z80.c -o battle_reference
   Usage: battle_reference ROM [number of battles]
   Each line: seed monster crystal | level weapon armour shield (x4, level 0 = absent)
   | count outcome turns draws | attack defence HP (x4) | monster HP (x8) */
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

static uint32_t seed; static unsigned long draws; static int rounds;
static uint8_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; draws++; return seed >> 24; }
static uint16_t word(int a) { return rom[a] | rom[a + 1] << 8; }
static void ret(void) { z.pc = ram[z.sp & 0x1FFF] | ram[(z.sp + 1) & 0x1FFF] << 8; z.sp += 2; }
/* Display, sounds and waits skipped; randomness comes from rnd(); everyone attacks. */
static void hook(void) {
    static const uint16_t ui[] = {0x31CF, 0x3464, 0x30ED, 0x30C3, 0x2ED9, 0x30B7, 0x30E1, 0x3105, 0x2ECD,
                                  0x2EAC, 0x30D5, 0x18A9, 0x18CE, 0x7BAC, 0x60FD, 0x576A, 0x03FA};
    for (int again = 1; again;) {
        again = 0;
        if (z.pc == 0x05B1) { z.a = rnd(); ret(); again = 1; }
        if (z.pc == 0x2F93) { z.ix = 0xC400 + 16 * z.a; ret(); again = 1; }
        if (z.pc == word(0x6AEB)) { ret(); again = 1; }
        for (unsigned i = 0; i < sizeof ui / sizeof *ui; i++) if (z.pc == ui[i]) { ret(); again = 1; }
        if (z.pc == 0x1074) {
            for (int i = 0; i < 4; i++) if (ram[0x400 + 16 * i] & 1) ram[0x2AC + 4 * i] = 1;
            ram[0x267] = 4; rounds++; z.pc = 0x10B7; again = 1;
        }
    }
}
int main(int c, char **v) {
    FILE *f = c > 1 ? fopen(v[1], "rb") : 0;
    if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom || crc(rom, sizeof rom) != 0x00BEF1D7) {
        fprintf(stderr, "usage: %s ROM_USA_Europe_Rev_3.sms [battles]\n", v[0]); return 1;
    }
    int total = c > 2 ? atoi(v[2]) : 20000;
    for (int k = 1; k <= total; k++) {
        memset(ram, 0, sizeof ram); boot(); draws = 0; rounds = 0;
        uint32_t s = seed = k * 2654435761u | 1;
        int monster = 1 + rnd() % 74, crystal = rnd() & 1, n = 1 + rnd() % 4;
        printf("%u %d %d |", s, monster, crystal);
        int top = 1 + rnd() % 30;
        for (int i = 0; i < n; i++) {
            uint8_t *p = ram + 0x400 + 16 * i;
            p[0] = 1; p[5] = 1 + rnd() % top;
            p[10] = rnd() % 16; p[11] = 16 + rnd() % 9; p[12] = 25 + rnd() % 8;
            printf(" %d %d %d %d", p[5], p[10], p[11], p[12]);
        }
        for (int i = n; i < 4; i++) printf(" 0 0 0 0");
        if (crystal) { ram[0x4C0] = 0x3C; ram[0x4E2] = 1; }
        ram[0x4F0] = n - 1; ram[0x2E6] = monster;
        call(word(0x1643), 0);
        for (int i = 0; i < n; i++) ram[0x401 + 16 * i] = ram[0x406 + 16 * i];
        seed = s; draws = 0;                      /* the battle starts again from the seed */
        call(0x5FFE, 0);
        printf(" | %d", ram[0x2C7]);
        z.sp = 0xCAF0; z.pc = 0x100F;
        while (z.pc != 0x1656 && z.pc != 0x1602 && rounds < 300) step();
        printf(" %c %d %lu |", z.pc == 0x1656 ? 'V' : z.pc == 0x1602 ? 'D' : 'T', rounds, draws);
        for (int i = 0; i < 4; i++) { uint8_t *p = ram + 0x400 + 16 * i; printf(" %d %d %d", p[8], p[9], p[1]); }
        printf(" |");
        for (int i = 0; i < 8; i++) printf(" %d", ram[0x441 + 16 * i]);
        printf("\n");
    }
    return 0;
}
