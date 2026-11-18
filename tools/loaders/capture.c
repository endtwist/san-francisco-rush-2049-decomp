/*
 * tools/loaders/capture.c -- loader acceptance hook for the headless runner (development only).
 *
 * Linked into a copy of the runner (tools/loaders/build_runner.sh), it wraps the resource loader
 * res_load (0x80097164) with a hand entry. After the game's own loader has put a resource into RDRAM
 * (decoded bytes, relocated chunk table, relocated display lists), it hands the slot to the native
 * loaders (game/native/loaders): the decoded resource file is parsed into native structs, serialized
 * again for the same N64 base address and flags, and compared byte for byte with what the game's
 * loader left in RDRAM. One line per load goes to $NL_LOG (default stderr):
 *
 *   NLRES session id slot base size f3=.. f5=.. flags=.. mirror=.. format OK|FAIL detail
 *
 * Not part of the game: nothing in game/ includes this file.
 */
#include "pp_rt.h"
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nl_verify.h"

#define RES_LOAD 0x80097164u
#define SLOT0 0x80156D38u

static FILE *g_log;
static int g_installed;
static const PPPortInfo *g_real;

typedef struct { u32 slot, id, f3, f5, base, size, flags, mirror, nhum, hhigh; } Pre;

static void pre_capture(u32 slot, Pre *p)
{
    u32 r = SLOT0 + slot * 20u;
    p->slot = slot;
    p->id = pp_ld_u8(r + 6);
    p->f3 = (u8)pp_ld_s8(r + 3);
    p->f5 = (u8)pp_ld_s8(r + 5);
    u32 d = pp_ld_u32(r + 12);
    p->base = p->f5 ? pp_ld_u32(d) : d;
    p->size = pp_ld_u32(r + 8);
    p->nhum = (u32)(s32)(s16)pp_ld_u16(0x8014A108u);
    p->hhigh = (u8)pp_ld_s8(0x80152570u);
    p->mirror = (u8)pp_ld_s8(0x80140A04u);
    {   /* the relocation mask res_slot_fixup builds */
        u32 f = 0;
        if ((s16)p->nhum == 1) f = 2; else if ((s16)p->nhum == 2) f = 4;
        f |= p->hhigh ? 16 : 8;
        p->flags = f;
    }
}

static PPRet cap_res_load(const PPArg *a)
{
    Pre pre;
    pre_capture(a[0].v.i, &pre);
    PPRet r = g_real->fn(a);
    NlVerifyIn in = { .slot = pre.slot, .id = pre.id, .f3 = pre.f3, .f5 = pre.f5, .base = pre.base,
                      .size = pre.size, .flags = pre.flags, .mirror = pre.mirror != 0,
                      .nhum = (s16)pre.nhum, .hhigh = pre.hhigh,
                      .session = getenv("NL_SESSION") ? getenv("NL_SESSION") : "run" };
    NlVerifyOut out;
    nl_verify_load(&in, &out);
    fprintf(g_log, "NLRES %s %u %u 0x%08X 0x%X f3=%u f5=%u flags=%u mirror=%u %s %s %s\n", in.session, pre.id, pre.slot,
            pre.base, out.file_size, pre.f3, pre.f5, pre.flags, pre.mirror != 0, out.format[0] ? out.format : "-",
            out.ok ? "OK" : "FAIL", out.detail);
    fflush(g_log);
    return r;
}
static const PPPortInfo g_info = { "res_load", RES_LOAD, "i", 'v', 32, cap_res_load, 'h' };

static void reach(const PPPortInfo *p)
{
    (void)p;
    if (g_installed) return;
    g_installed = 1;
    g_real = pp_lookup_generated(RES_LOAD);
    if (!g_real) { fprintf(stderr, "capture: res_load not in the registry\n"); return; }
    pp_hand_add(&g_info);
}

__attribute__((constructor)) static void cap_init(void)
{
    const char *lp = getenv("NL_LOG");
    g_log = lp ? fopen(lp, "w") : stderr;
    if (!g_log) g_log = stderr;
    pp_port_reach_hook = reach;
}
