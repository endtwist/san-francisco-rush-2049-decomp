/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : object_bytes_sum_global
 *   ROM addr : 0x800B3F50   size: 84 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/codex_sound_channel_extra/group.c : object_bytes_sum_global (draft_c, whole)
 *   oracle   : PASS 43/43 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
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
        (b = (u32)(pp_ld_u32((pp_ld_u32(((0x80156D44u + (u32)(pp_ld_s32(0x80149780u)) * 20u) + 0 /*.hdr*/)) + 0 /*.bank*/))));
        if ((force || (b != pp_ld_u32(0x801497F0u))))
            {
                pp_st_u32(0x801497F0u, b);
                pp_st_u32(0x80149800u, ((u32)((((u32)(((u32)(b))) + (u32)(16) * 1u)))));
                (p = (u32)(((u32)(((u32)(((u32)(b))) + (u32)(16) * 1u)) + (u32)((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/)))) * 12)) * 1u)));
                if ((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 10 /*Bank.f10*/)))) != 0))
                    {
                        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/))))); (i++))
                            {
                                pp_st_u32(((pp_ld_u32(0x80149800u) + (u32)(i) * 12u) + 0 /*.ptr*/), p);
                                (p += (u32)(((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/))))) * 1u);
                            }
                    }
                for ((q = (u32)(0x80149878u)); (q < (0x80149878u + (u32)(256) * 2u)); ({ u32 _o = q; q += 2u; _o; }))
                    {
                        pp_st_s16(q, ((s16)((-1))));
                    }
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/))))); (i++))
                    {
                        pp_st_s16((0x80149878u + (u32)(pp_ld_u8(((pp_ld_u32(0x80149800u) + (u32)(i) * 12u) + 4 /*.id*/))) * 2u), ((s16)(i)));
                    }
            }
        if (force)
            {
                (v = (s32)(pp_ld_s32(((0x80151AE8u + (u32)(pp_ld_s32(0x801497A4u)) * 8u) + 0 /*.first*/))));
                (r = (u32)(0x80149820u));
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 11 /*Bank.f11*/))))); (i++))
                    {
                        pp_st_s32(({ u32 _o = r; r += 4u; _o; }), v);
                        (v = (s32)((s32)v + (s32)(36)));
                    }
                pp_st_s8(0x80149B60u, ((s8)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 4 /*Bank.f4*/)))));
                pp_st_u8(0x80149B70u, pp_ld_u8((pp_ld_u32(0x801497F0u) + 8 /*Bank.f8*/)));
            }
        pp_st_s32(0x80149B08u, (((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/)))) == 1)) ? 4 : 3));
        pp_st_s32(0x80149B28u, (((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/)))) == 1)) ? 0 : 1));
    }
}

/* object_bytes_sum_global @ 0x800B3F50: mechanically ported by port.py */
s16 pp_object_bytes_sum_global(void)
{
    {
        u8 first;
        pp_sound_update_channel(0);
        (first = (u8)(pp_ld_u8((((u32)(((u32)(pp_ld_u32(0x801497F0u)))) + (u32)(3) * 1u)))));
        pp_sound_update_channel(0);
        return ((s16)((((((s32)(pp_ld_s8(0x80149B60u))) + ((s32)(pp_ld_u8((((u32)(((u32)(pp_ld_u32(0x801497F0u)))) + (u32)(2) * 1u)))))) + ((s32)(first))))));
    }
}

PPRet pp_thunk_object_bytes_sum_global(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_object_bytes_sum_global();
    return r;
}
const PPPortInfo pp_info_object_bytes_sum_global = { "object_bytes_sum_global", 0x800B3F50u, "", 'i', 16, pp_thunk_object_bytes_sum_global, 'g' };
