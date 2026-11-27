/*
 * hw_rom_probe.c -- what the ROM's hardware-facing boot / libultra routines do, run in the MIPS interpreter (game/runtime/test/mipsi.c) on a
 * real RDRAM image: the return value, every RDRAM byte they change and every register (KSEG1 MMIO) store they make. These routines have no
 * reference port (the boot segment: native/nat_hw.c, boot/boot_sched.c), so this is the record of their observable effects that the native
 * platform layer is checked against (the report of coverage lane 2b compares it with the native code, function by function).
 *
 *   hw_rom_probe IMAGE.gz [FUNCTION[:a0,a1,..]] ...    FUNCTION is a ROM address in hex; a0.. its integer arguments (hex)
 *   build: cc -O2 -std=gnu11 -w -I game -I game/runtime -I game/core tools/native/hw_rom_probe.c game/runtime/test/mipsi.c -lz
 */
#include "runtime/test/mipsi.h"
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

typedef uint32_t u32;
jmp_buf *pp_fault_jmp;
char pp_fault_msg[200];
void pp_fault(const char *what, u32 addr) { fprintf(stderr, "fault: %s (0x%08X)\n", what, addr); exit(3); }

static void on_mmio(uint32_t vaddr, int sz, uint32_t v) { printf("    MMIO store %08X (%d bytes) = %08X\n", vaddr, sz, v); }

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: hw_rom_probe IMAGE.gz ADDR[:a0,a1,..] ...\n"); return 2; }
    mipsi_mem = calloc(1, MIPSI_MEM_SIZE);
    uint8_t *base = malloc(MIPSI_MEM_SIZE);
    gzFile z = gzopen(argv[1], "rb");
    if (!z || gzread(z, mipsi_mem, MIPSI_RAM_SIZE) != (int)MIPSI_RAM_SIZE) { fprintf(stderr, "image %s\n", argv[1]); return 2; }
    gzclose(z);
    memcpy(base, mipsi_mem, MIPSI_MEM_SIZE);
    mipsi_mmio_wr_hook = on_mmio;
    for (int i = 2; i < argc; i++) {
        u32 fn = (u32)strtoul(argv[i], NULL, 16), a[4] = { 0, 0, 0, 0 };
        char *c = strchr(argv[i], ':');
        for (int k = 0; c && k < 4; k++) { a[k] = (u32)strtoul(c + 1, &c, 16); if (*c != ',') break; }
        memcpy(mipsi_mem, base, MIPSI_MEM_SIZE);
        printf("%s\n", argv[i]);
        MipsCpu cpu; mipsi_init(&cpu);
        cpu.r[29] = (uint64_t)(int64_t)(int32_t)(MIPSI_STACK_TOP - 0x800);
        for (int k = 0; k < 4; k++) cpu.r[4 + k] = (uint64_t)(int64_t)(int32_t)a[k];
        int f = mipsi_call(&cpu, fn, 50000000ull);
        printf("    %s v0=%08X, %llu instructions\n", f ? cpu.fault_msg : "returned", (u32)cpu.r[2], (unsigned long long)cpu.icount);
        long n = 0;
        for (u32 p = 0; p < MIPSI_RAM_SIZE; p += 4)
            if (memcmp(mipsi_mem + p, base + p, 4)) {
                if (n < 64) printf("    RDRAM %08X: %02X%02X%02X%02X -> %02X%02X%02X%02X\n", 0x80000000u | p, base[p], base[p + 1], base[p + 2], base[p + 3],
                                   mipsi_mem[p], mipsi_mem[p + 1], mipsi_mem[p + 2], mipsi_mem[p + 3]);
                n++;
            }
        printf("    %ld RDRAM words changed (stack below 0x80800000 excluded: the interpreter's stack is in its scratch)\n", n);
    }
    return 0;
}
