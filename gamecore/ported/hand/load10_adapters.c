/* gamecore/ported/hand/load10_adapters.c — hand ports of the load10 lane (docs/077): race-frame
 * functions the first seconds after the race load reach (gamecore/race/load_frame.c).
 * The race-load ports themselves stay registered by snapfree_adapters.c (docs/075). Registered by
 * the auto-discovery of gamecore/ported/Makefile (hand_load10_register()). */
#include "pp_rt.h"
#include <string.h>

void race_frame_human_visibility(void);
s32 race_frame_edge_near(u32 e, u32 p, u32 out, f32 tol);

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet hl_visibility(const PPArg *a) { RET0; (void)a; race_frame_human_visibility(); return r; }

static PPRet hl_edge(const PPArg *a) { RET0; r.i = (u32)race_frame_edge_near(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.f); return r; }

static const PPPortInfo hli_AEB54 = { "race_frame_human_visibility", 0x800AEB54u, "", 'v', 32, hl_visibility, 'h' };

/* 0x800AD4C8: IPA f18 (the registry signature of its callers is "iiif") */
static const PPPortInfo hli_AD4C8 = { "race_frame_edge_near", 0x800AD4C8u, "iiif", 'i', 32, hl_edge, 'h' };

static const PPPortInfo *const g_tab[] = { &hli_AEB54, &hli_AD4C8, 0 };
const PPPortInfo *const *hand_load10_register(void) { return g_tab; }
