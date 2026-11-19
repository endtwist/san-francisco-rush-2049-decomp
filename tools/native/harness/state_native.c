/*
 * state_native.c -- the native state module of the differential harness (dc_iface.h) on the generated serializer.
 *
 * Link it with game/native/native_layout.c and game/native/native_ser.c:
 *
 *   diffcheck --state game/native/native_layout.c --state game/native/native_ser.c \
 *             --state tools/native/harness/state_native.c --tree TREE FUNCTION
 *
 * Import builds the native state (the global blocks of native/types.h) from the image of the case; export writes every mapped
 * byte back and leaves the others as they are, as the contract says. The words of the emulated stack are no state: a thunk that
 * gets a pointer into a caller's frame asks nat_ptr for a cell, and the cells go back into the scratch image on export.
 * dc_native_patch (the effect of a callee that the harness did not run) updates the native members directly.
 */
#include "dc_iface.h"
#include "native/nat.h"

const int dc_native_identity = 0;

void dc_native_import(const u8 *rdram, const u8 *scratch)
{
    nat_import(rdram);
    nat_scratch_import(scratch);
}

void dc_native_export(u8 *rdram, u8 *scratch)
{
    nat_export(rdram);
    nat_scratch_export(scratch);
}

void dc_native_patch(const u32 *phys, const u32 *val, int n) { nat_patch_words(phys, val, n); }
void dc_native_poke_local(u32 n64, u32 val) { u32 *p = (u32 *)nat_foreign_host(n64); if (p) *p = val; }
