/*
 * render_adapters — registers the hand-written render functions for the per-frame graphics-task build.
 *
 * Functions reached by the frame build that are replaced here:
 *   - the race clock HUD element (rdl_hud.c).
 *   - the sprintf wrapper and the text printf (the variadic ports of rdl_text_sprintf.c and rdl_text_printf.c; their registry thunks are here).
 *     They take every argument word the caller placed, so they can shadow the generated fcvt_wrapper / music_tempo_adjust entries.
 * rdl_hud.c is a production source of its own (runtime/Makefile HAND_SRCS); this table is test infrastructure (libgamecore_registry.a).
 *
 * ROM: none (C helper)
 */
#include "native/types.h"
#include "runtime/pp_registry.h"
#include "../tools/native/harness/rdl_args.h"   /* from the game include root */

s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);   /* render/rdl_text_sprintf.c */
void pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArg *args);   /* render/rdl_text_printf.c */

s32 rdl_hud_race_clock(Blit *blit);   /* render/rdl_hud.c */

static PPRet hr_race_clock(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a;
    r.i = (u32)rdl_hud_race_clock(NULL);   /* the clock reads nothing of its blit (rdl_hud.c) */
    return r;
}

static const PPPortInfo hri_clock = { "hud_race_clock",   0x8010761Cu, "i",   'i', 32, hr_race_clock,   'h' };
#define RDL_SPRINTF_MAX 4096    /* the longest text a thunk call formats (the game's buffers are 256 bytes or less) */

static PPRet pp_thunk_text_sprintf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    const u8 *fmt = n64_bytes_view(a[1].v.i, 128);
    RdlArg args[RDL_MAXARGS + 1];
    u8 out[RDL_SPRINTF_MAX];
    s32 n, i;

    rdl_args_from_pp(a, 2, fmt, args);
    n = pp_text_sprintf(out, fmt, args);
    if (n < 0 || n >= (s32)sizeof out)
        pp_fault("text_sprintf: formatted text longer than the thunk buffer", (u32)n);
    /* the caller's buffer is a word run of its emulated frame or of the native state: the text and its NUL go in byte by byte */
    for (i = 0; i <= n; i++)
        nt_wr8(a[0].v.i + (u32)i, out[i]);
    r.i = (u32)n;
    return r;
}
static const PPPortInfo pp_info_text_sprintf = { "text_sprintf", 0x800B4360u, "ii", 'v', 32, pp_thunk_text_sprintf, 'h' };

static PPRet pp_thunk_text_printf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    const u8 *fmt = n64_bytes_view(a[2].v.i, 128);
    RdlArg args[RDL_MAXARGS + 1];

    rdl_args_from_pp(a, 3, fmt, args);
    pp_text_printf((s32)a[0].v.i, (s32)a[1].v.i, fmt, args);
    return r;
}
static const PPPortInfo pp_info_text_printf = { "text_printf", 0x800BE9E8u, "iii", 'v', 32, pp_thunk_text_printf, 'h' };
static const PPPortInfo *const pp_hand_render_registry[] = { &hri_clock, &pp_info_text_sprintf, &pp_info_text_printf, 0 };

static const PPPortInfo *const k_vararg_ports[] = { &pp_info_text_sprintf, &pp_info_text_printf, 0 };
const PPPortInfo *const *rdl_hud_vararg_ports(void) { return k_vararg_ports; }

const PPPortInfo *const *hand_render_register(void) { return pp_hand_render_registry; }
