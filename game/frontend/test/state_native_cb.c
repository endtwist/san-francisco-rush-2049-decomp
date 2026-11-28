/*
 * state_native_cb.c -- the native state module of tools/native/harness/state_native.c, plus one thing: the words a callee changed
 * stay in the harness image.
 *
 * tools/native/harness/state_native.c applies a replayed callee's changes to the native members only (n64_patch_words). A word no
 * member maps (a byte of a loaded resource, an untyped heap word, a word of the emulated stack that a callee left behind) is then
 * lost: the next callee that is recorded as reading it sees the entry value, and the final comparison finds the word at its entry
 * value instead of the callee's. Those are the callee's effects, not the converted function's. This module writes each patched
 * word into the harness image as well; dc_native_export writes only the mapped bytes over it, so a mapped byte keeps the native
 * value (the function may have changed it after the callee did) and an unmapped one keeps the callee's.
 *
 * Use (instead of tools/native/harness/state_native.c):
 *   diffcheck F --state game/native/native_layout.c --state game/native/n64_ser.c --state game/frontend/test/state_native_cb.c
 */
#include "dc_iface.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

const int dc_native_identity = 0;

void dc_native_import(const u8 *rdram, const u8 *scratch)
{
    n64_import(rdram);
    n64_scratch_import(scratch);
}

void dc_native_export(u8 *rdram, u8 *scratch)
{
    n64_export(rdram);
    n64_scratch_export(scratch);
}

static void poke(u32 phys, u32 v)
{
    u8 *b;
    if (phys < GC_RDRAM_SIZE) b = gc_rdram + phys;
    else if (phys - GC_RDRAM_SIZE + 4 <= PP_SCRATCH_SIZE) b = pp_scratch + (phys - GC_RDRAM_SIZE);
    else return;
    b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v;
}

void dc_native_patch(const u32 *phys, const u32 *val, int n)
{
    n64_patch_words(phys, val, n);
    for (int i = 0; i < n; i++) poke(phys[i], val[i]);
}
