/* Runs the ROM's original code as a reference for ps1dungeon.py.
   Build: gcc -O2 -I path/to/z80 tests/dungeon_reference.c path/to/z80/z80.c -o dungeon_reference
   z80: https://github.com/superzazu/z80 (MIT)
   Usage: dungeon_reference ROM views   one line per view, one per palette (Rev 3)
          dungeon_reference ROM moves   images requested for each move
          dungeon_reference ROM timing  real duration of the moves */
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

static void step(void) {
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
static uint8_t cell(int d, int p, int b) {
    return ram[0xB00 + ((p + rom[0x6C06 + d * 16 + b]) & 255)];
}
static void views(void) {
    static uint8_t seen[4 << 20];
    boot();
    for (int n = 0; n < 61; n++) {
        ram[0x30D] = n; ram[0x315] = 1;
        call(0x6D56, 0);
        printf("P %d ", n);
        for (int i = 0; i < 16; i++) printf("%02x", ram[0x240 + i]);
        printf("\n");
        for (int p = 0; p < 256; p++) for (int d = 0; d < 4; d++) {
            if (cell(d, p, 0) & 7) continue;
            /* a view only depends on the ten cells ahead of the player */
            unsigned h = 2166136261u;
            for (int b = 1; b <= 10; b++) h = (h ^ (cell(d, p, b) & 7)) * 16777619u;
            h = (h ^ h >> 15) & ((4 << 20) - 1);
            if (seen[h]) continue;
            seen[h] = 1;
            ram[0x30A] = d; ram[0x30C] = p;
            for (int f = 0; f < 6; f++) {
                if (n == 59 && (cell(d, p, 1) & 7) == 7) continue; /* credits */
                memset(vram, 0, sizeof vram);
                unsigned long t = call(0x6AED, f);
                printf("%d %d %d %d %08x %08x %lu\n", n, p, d, f, crc(vram, 0x4000), crc(ram + 0x1000, 0x600), t);
            }
        }
    }
    for (int f = 6; f < 38; f++) {
        memset(vram, 0, sizeof vram);
        ram[0x30D] = 0; ram[0x30A] = 0; ram[0x30C] = 0xE1; memset(ram + 0xB00, 1, 256);
        unsigned long t = call(0x6AED, f);
        printf("-1 0 0 %d %08x %08x %lu\n", f, crc(vram, 0x4000), crc(ram + 0x1000, 0x600), t);
    }
}
static void timing(void) {
    for (int pal = 0; pal < 2; pal++) {
        lines = pal ? 313 : 262;
        memset(ram, 0, sizeof ram); boot(); irq = 1; frames = 0; status = 0; next_v = line_cycles * lines;
        while (frames < 200) step();                     /* normal start of the game */
        z.iff1 = z.iff2 = 1;
        ram[0x30D] = 0; ram[0x315] = 1; call(0x6D56, 0);
        for (int s = 0; s < 10; s++) {
            ram[0x30A] = 0; ram[0x30C] = 0x31;           /* corridor in Medusa's cave */
            z.iff1 = z.iff2 = 1; call(0x6AE5, 0); z.iff1 = z.iff2 = 1;
            unsigned long f0 = frames, w = vwrites, t = call(0x6A58, s);
            printf("%s sequence %d: %lu frames, %lu cycles, %.3f s, %lu video bytes\n",
                   pal ? "PAL " : "NTSC", s, frames - f0, t, t / (line_cycles * lines * (pal ? 49.70 : 59.92)), vwrites - w);
        }
    }
}
static uint16_t word(int a) { return rom[a] | rom[a + 1] << 8; }
/* Plays one key in every free cell and records the images the game asks for.
   Decoding, waits and fades are skipped: only the logic matters. */
static void moves(void) {
    const uint16_t skip[] = {0x6AED, 0x6963, word(0x6AEB), word(0x6732), word(0x674E)};
    boot();
    for (int n = 0; n < 59; n++) for (int p = 0; p < 256; p++) for (int d = 0; d < 4; d++) for (int key = 0; key < 4; key++) {
        ram[0x30D] = n; ram[0x315] = 1; call(0x6D56, 0);
        if (ram[0xB00 + p]) continue;
        int front = cell(d, p, 1);
        if (!key && front > 3 && front != 7 && front != 8) continue;  /* doors and exits */
        ram[0x30A] = d; ram[0x30C] = p; ram[0x204] = 1 << key;        /* up, down, left, right */
        z.sp = 0xCAF0; ram[0xAF0] = 0xF0; ram[0xAF1] = 0xDF; z.pc = 0x66E1;
        printf("%d %d %d %d :", n, p, d, key);
        while (z.pc != 0xDFF0) {
            int skipped = 0;
            if (z.pc == 0x6AED) printf(" %d", z.a);
            for (int i = 0; i < 5; i++) skipped |= z.pc == skip[i];
            if (skipped) { z.pc = ram[z.sp & 0x1FFF] | ram[(z.sp + 1) & 0x1FFF] << 8; z.sp += 2; }
            else z80_step(&z);
        }
        printf(" : %d %d %d\n", ram[0x30D], ram[0x30C], ram[0x30A] & 3);
    }
}
int main(int c, char **v) {
    FILE *f = c == 3 ? fopen(v[1], "rb") : 0;
    if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom || crc(rom, sizeof rom) != 0x00BEF1D7) {
        fprintf(stderr, "usage: %s ROM_USA_Europe_Rev_3.sms views|moves|timing\n", v[0]); return 1;
    }
    if (!strcmp(v[2], "timing")) timing(); else if (!strcmp(v[2], "moves")) moves(); else views();
    return 0;
}
