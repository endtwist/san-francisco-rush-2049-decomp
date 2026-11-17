/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : track_bounds_compute
 *   ROM addr : 0x800B9740   size: 408 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w3c/track_bounds_compute/best.c:track_bounds_compute (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/track/track_bounds_compute.c. */
#include "pp_rt.h"

void pp_track_bounds_compute(void);

/* track_bounds_compute @ 0x800B9740: mechanically ported by port.py */
void pp_track_bounds_compute(void)
{
    {
        s32 i;
        s32 j;
        s32 axis;
        s32 eligible;
        u32 range;
        u32 vertex;
        pp_st_s16(0x801407D4u + 0 * 2u, pp_st_s16(0x801407D4u + 1 * 2u, pp_st_s16(0x801407D4u + 2 * 2u, 32767)));
        pp_st_s16(0x801407B4u + 0 * 2u, pp_st_s16(0x801407B4u + 1 * 2u, pp_st_s16(0x801407B4u + 2 * 2u, -32767)));
        for (i = 0; i < pp_ld_u16(0x801527A4u); i++)
            {
                if (i < pp_ld_u16(0x801407F0u + 0 /*VertexSelection.primary_count*/))
                    {
                        eligible = 1;
                    }
                else
                    {
                        eligible = 0;
                        vertex = pp_ld_u32(0x801409E8u) + (u32)i * 6u;
                        range = pp_ld_u32(0x801407F0u + 12 /*VertexSelection.ranges*/);
                        for (j = 0; j < pp_ld_u8(0x801407F0u + 8 /*VertexSelection.range_count*/); j++, ({ u32 _o = range; range += 16u; _o; }))
                            {
                                if (vertex >= pp_ld_u32(range + 12 /*VertexRange.points*/) && vertex < pp_ld_u32(range + 12 /*VertexRange.points*/) + (u32)(s32)pp_ld_u16(range + 10 /*VertexRange.count*/) * 6u && pp_ld_u8(range + 0 /*VertexRange.kind*/) == 1)
                                    eligible = 1;
                            }
                    }
                if (eligible == 1)
                    {
                        vertex = pp_ld_u32(0x801409E8u) + (u32)i * 6u;
                        for (axis = 0; axis < 3; axis++)
                            {
                                pp_st_s16(0x801407D4u + (u32)axis * 2u, (s16)(pp_ld_s16(0x801407D4u + (u32)axis * 2u) < pp_ld_s16(vertex + (u32)axis * 2u) ? (s32)pp_ld_s16(0x801407D4u + (u32)axis * 2u) : (s32)pp_ld_s16(vertex + (u32)axis * 2u)));
                                pp_st_s16(0x801407B4u + (u32)axis * 2u, (s16)(pp_ld_s16(vertex + (u32)axis * 2u) < pp_ld_s16(0x801407B4u + (u32)axis * 2u) ? (s32)pp_ld_s16(0x801407B4u + (u32)axis * 2u) : (s32)pp_ld_s16(vertex + (u32)axis * 2u)));
                            }
                    }
            }
    }
}

PPRet pp_thunk_track_bounds_compute(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_bounds_compute();
    return r;
}
const PPPortInfo pp_info_track_bounds_compute = { "track_bounds_compute", 0x800B9740u, "", 'v', 32, pp_thunk_track_bounds_compute, 'g' };
