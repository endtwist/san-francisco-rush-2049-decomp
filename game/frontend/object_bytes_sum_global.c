/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; game/tests/oracle_ui/STATUS.md)
 *   function : object_bytes_sum_global
 *   ROM addr : 0x800B3F50   size: 84 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/codex_sound_channel_extra/group.c : object_bytes_sum_global (draft_c, whole)
 *   oracle   : PASS 43/43 differentials on game/tests/oracle_ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in game/frontend/). Do not edit: fix the override. */
#include "pp_rt.h"

static void pp_func_80096288(s32 a, s32 b, s32 c);
static void pp_sound_update_channel(s32 force);
s16 pp_object_bytes_sum_global(void);

static /* func_80096288 @ 0x80096288: mechanically ported by port.py */
void pp_func_80096288(s32 a, s32 b, s32 c)
{
    {
        /* if (0) block dropped */
        if (c)
            {
            }
    }
}

static /* sound_update_channel @ 0x800B3D18: mechanically ported by port.py */
void pp_sound_update_channel(s32 force)
{
    {
        u32 b;
        u32 p;
        s32 i;
        u32 q;
        u32 r;
        s32 v;
        pp_func_80096288(pp_ld_s32(0x80149780u), 0, 0);
        b = pp_ld_u32(pp_ld_u32(0x80156D44u + (u32)pp_ld_s32(0x80149780u) * 20u + 0 /*.hdr*/) + 0 /*.bank*/);
        if (force || b != pp_ld_u32(0x801497F0u))
            {
                pp_st_u32(0x801497F0u, b);
                pp_st_u32(0x80149800u, b + 16 * 1u);
                p = b + 16 * 1u + (u32)(pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/) * 12) * 1u;
                if (pp_ld_u8(pp_ld_u32(0x801497F0u) + 10 /*Bank.f10*/) != 0)
                    {
                        for (i = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/); i++)
                            {
                                pp_st_u32(pp_ld_u32(0x80149800u) + (u32)i * 12u + 0 /*.ptr*/, p);
                                p += (u32)(s32)pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/) * 1u;
                            }
                    }
                for (q = 0x80149878u; q < 0x80149878u + 256 * 2u; ({ u32 _o = q; q += 2u; _o; }))
                    {
                        pp_st_s16(q, -1);
                    }
                for (i = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/); i++)
                    {
                        pp_st_s16(0x80149878u + pp_ld_u8(pp_ld_u32(0x80149800u) + (u32)i * 12u + 4 /*.id*/) * 2u, (s16)i);
                    }
            }
        if (force)
            {
                v = pp_ld_s32(0x80151AE8u + (u32)pp_ld_s32(0x801497A4u) * 8u + 0 /*.first*/);
                r = 0x80149820u;
                for (i = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 11 /*Bank.f11*/); i++)
                    {
                        pp_st_s32(({ u32 _o = r; r += 4u; _o; }), v);
                        v = v + 36;
                    }
                pp_st_s8(0x80149B60u, (s8)pp_ld_u8(pp_ld_u32(0x801497F0u) + 4 /*Bank.f4*/));
                pp_st_u8(0x80149B70u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 8 /*Bank.f8*/));
            }
        pp_st_s32(0x80149B08u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/) == 1 ? 4 : 3);
        pp_st_s32(0x80149B28u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/) == 1 ? 0 : 1);
    }
}

/* object_bytes_sum_global @ 0x800B3F50: mechanically ported by port.py */
s16 pp_object_bytes_sum_global(void)
{
    {
        u8 first;
        pp_sound_update_channel(0);
        first = pp_ld_u8(pp_ld_u32(0x801497F0u) + 3 * 1u);
        pp_sound_update_channel(0);
        return (s16)(pp_ld_s8(0x80149B60u) + pp_ld_u8(pp_ld_u32(0x801497F0u) + 2 * 1u) + first);
    }
}

PPRet pp_thunk_object_bytes_sum_global(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_object_bytes_sum_global();
    return r;
}
const PPPortInfo pp_info_object_bytes_sum_global = { "object_bytes_sum_global", 0x800B3F50u, "", 'i', 16, pp_thunk_object_bytes_sum_global, 'g' };
