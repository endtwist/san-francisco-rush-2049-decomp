/*
 * state_identity.c -- the native state module where the native state is the emulated image itself.
 *
 * The default of tools/native/diffcheck. It makes the harness run the existing ports (which read and write gc_rdram
 * and pp_scratch) with the recorded entry state and compare them with the recording, so a PASS here proves the
 * recorder, the replay and the comparison, and is the baseline a converted function is measured against.
 */
#include "dc_iface.h"

const int dc_native_identity = 1;
void *dc_native_result_ptr(u32 n64) { return (void *)(uintptr_t)n64; }
void dc_native_import(const u8 *rdram, const u8 *scratch) { (void)rdram; (void)scratch; }
void dc_native_export(u8 *rdram, u8 *scratch) { (void)rdram; (void)scratch; }
