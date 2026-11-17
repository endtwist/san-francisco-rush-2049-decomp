/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F68A4
 *   ROM addr : 0x800F68A4   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/codex_sound_channel_extra/group.c (byte-matched; lock src/blob/groups/codex_sound_channel_extra/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/func_800F68A4.c (see docs/058). */
#include "pp_rt.h"

static void pp_res_debug_hook(s32 a, s32 b, s32 c);
static void pp_sound_update_channel(s32 force);
void pp_func_800F68A4(u32 out);

static /* res_debug_hook @ 0x80096288: mechanically ported by port.py */
void pp_res_debug_hook(s32 a, s32 b, s32 c)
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
        pp_res_debug_hook(pp_ld_s32(0x80149780u), 0, 0);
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

/* func_800F68A4 @ 0x800F68A4: mechanically ported by port.py */
void pp_func_800F68A4(u32 out)
{
    {
        s32 offset;
        s32 i;
        pp_sound_update_channel(0);
        for (i = 0, offset = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/); offset = offset + 12, i++)
            {
                pp_st_u8(out + (u32)i * 1u, pp_ld_u8(pp_ld_u32(0x80149800u) + (u32)offset * 1u + 4 * 1u));
            }
        pp_st_u8(out + (u32)i * 1u, 0);
    }
}

PPRet pp_thunk_func_800F68A4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F68A4(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F68A4 = { "func_800F68A4", 0x800F68A4u, "i", 'v', 32, pp_thunk_func_800F68A4, 'g' };
