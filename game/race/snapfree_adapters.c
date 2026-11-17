/*
 * snapfree_adapters — registers the race-load ports.
 *
 * PPArg adapters for race_load_slots_reset, race_load_venue, race_load_ghosts,
 * race_load_slot_release, race_load_cmp_name and race_load_cmp_name4 (race_load.c).
 * Registered by the auto-discovery of game/runtime/Makefile through
 * hand_snapfree_register().
 *
 * ROM: 0x800A5BB8 (372 bytes)  race_load_slots_reset
 * ROM: 0x800BB9B0 (2104 bytes)  race_load_venue
 * ROM: 0x800F6AB8 (2180 bytes)  race_load_ghosts
 * ROM: 0x80096130 (264 bytes)  race_load_slot_release
 * ROM: 0x8009508C (32 bytes)  race_load_cmp_name
 * ROM: 0x8008AD48 (36 bytes)  race_load_cmp_name4
 */
#include "pp_rt.h"
#include <string.h>

void race_load_slots_reset(void);
s32 race_load_venue(s32 idx, s32 async, s32 quiet);
void race_load_ghosts(void);
s32 race_load_cmp_name(u32 a, u32 b);
void race_load_slot_release(s32 i);
s32 race_load_cmp_name4(u32 a, u32 b);

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet hs_slots_reset(const PPArg *a) { RET0; (void)a; race_load_slots_reset(); return r; }
static PPRet hs_venue(const PPArg *a) { RET0; r.i = (u32)race_load_venue((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i); return r; }
static PPRet hs_ghosts(const PPArg *a) { RET0; (void)a; race_load_ghosts(); return r; }
static PPRet hs_release(const PPArg *a) { RET0; race_load_slot_release((s32)a[0].v.i); return r; }
static PPRet hs_cmp(const PPArg *a) { RET0; r.i = (u32)race_load_cmp_name(a[0].v.i, a[1].v.i); return r; }
static PPRet hs_cmp4(const PPArg *a) { RET0; r.i = (u32)race_load_cmp_name4(a[0].v.i, a[1].v.i); return r; }

static const PPPortInfo hsi_A5BB8 = { "race_load_slots_reset", 0x800A5BB8u, "", 'v', 32, hs_slots_reset, 'h' };

static const PPPortInfo hsi_BB9B0 = { "race_load_venue", 0x800BB9B0u, "iii", 'i', 32, hs_venue, 'h' };
static const PPPortInfo hsi_F6AB8 = { "race_load_ghosts", 0x800F6AB8u, "", 'v', 32, hs_ghosts, 'h' };

/* These two comparators return the strcmp v0 that the indirect call of bsearch
 * 0x80092C58 reads (race_load.c). The registry types them 'i', so the ports do too. */
static const PPPortInfo hsi_9508C = { "race_load_cmp_name", 0x8009508Cu, "ii", 'i', 32, hs_cmp, 'h' };
static const PPPortInfo hsi_8AD48 = { "race_load_cmp_name4", 0x8008AD48u, "ii", 'i', 32, hs_cmp4, 'h' };

static const PPPortInfo hsi_96130 = { "res_slot_release", 0x80096130u, "i", 'v', 32, hs_release, 'h' };

static const PPPortInfo *const g_tab[] = { &hsi_A5BB8, &hsi_BB9B0, &hsi_F6AB8, &hsi_9508C, &hsi_8AD48, &hsi_96130, 0 };
const PPPortInfo *const *hand_snapfree_register(void) { return g_tab; }
