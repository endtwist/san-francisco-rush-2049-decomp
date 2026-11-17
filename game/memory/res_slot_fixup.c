/*
 * res_slot_fixup — parses and relocates a loaded resource's chunks.
 *
 * Called after res_load (first = 1) and again when a movable resource has moved
 * (first = 0). If the slot's byte +3 is 0 it only sets the loaded byte (+1).
 * Otherwise, when first is set or the slot's byte +5 is non-zero, it builds
 * relocation flags from the player count (0x8014A108 = 1 gives 2, = 2 gives 4)
 * and the byte at 0x80152570 (16 if non-zero, else 8), finds the data
 * (through the slot's handle when byte +5 is set), and parses its chunk table
 * (res_chunks_init, or res_chunks_rebase using the move delta). It then
 * stores the OBHD (objects), TXHD (textures) and PLHD (palettes) tables in the
 * per-slot tables at 0x801161F4, 0x80151AE8 and 0x80138670, plus the PTHD table
 * at 0x801392D0 for ids 101-119, adds the IMAG chunk address to the texture and
 * palette records, and, on the first load, adds the data address to each
 * object's sub-records and relocates their display lists with the function at
 * 0x80096734. Ids 101-119 also get their PTHD records offset. It finishes by
 * setting the loaded byte and calling res_models_mirror_apply.
 *
 * ROM: 0x80096CA8 (1204 bytes)
 */
#include "pp_rt.h"

void pp_res_slot_fixup(s32 slot, s32 first);

/* res_slot_fixup @ 0x80096CA8 */
void pp_res_slot_fixup(s32 slot, s32 first)
{
    PP_FRAME(_fp, 32);
    {
        u32 r;
        s32 flags;
        u32 src;
        u32 base;
        u32 objs;
        u32 texs;
        u32 pals;
        s32 i;
        s32 j;
        s32 fix;
        s32 tx;
        s32 img;
        r = 0x80156D38u + (u32)slot * 20u;
        flags = 0;
        if (pp_ld_s8(r + 3 /*ResSlot.f3*/) == 0)
            {
                pp_st_s8(r + 1 /*ResSlot.loaded*/, 1);
                return;
            }
        if (first != 0 || pp_ld_s8(r + 5 /*ResSlot.f5*/) != 0)
            {
                if (pp_ld_s16(0x8014A108u) == 1)
                    {
                        flags = 2;
                    }
                else
                    if (pp_ld_s16(0x8014A108u) == 2)
                        {
                            flags = 4;
                        }
                if (pp_ld_s8(0x80152570u) != 0)
                    {
                        flags = flags | 16;
                    }
                else
                    {
                        flags = flags | 8;
                    }
                if (pp_ld_s8(r + 5 /*ResSlot.f5*/) != 0)
                    {
                        src = pp_ld_u32(pp_ld_u32(r + 12 /*ResSlot.p0C*/));
                    }
                else
                    {
                        src = pp_ld_u32(r + 12 /*ResSlot.p0C*/);
                    }
                if (first != 0)
                    {
                        pp_call_v(0x80096C28u, "ii", "res_chunks_init", 2, pp_ai(_fp + 0 + 20 /*ParseCtx.ctx*/), pp_ai(src));
                        base = pp_ld_u32(_fp + 0 + 0 /*ParseCtx.base*/);
                    }
                else
                    {
                        base = pp_ld_u32(pp_ld_u32(r + 12 /*ResSlot.p0C*/)) - pp_ld_u32(r + 16 /*ResSlot.w10*/) * 1u;
                        pp_call_v(0x80096BBCu, "iii", "res_chunks_rebase", 3, pp_ai(_fp + 0 + 20 /*ParseCtx.ctx*/), pp_ai((u32)(s32)src), pp_ai((u32)(s32)base));
                    }
                objs = 0x801161F4u + (u32)slot * 8u;
                pp_st_u32(r + 16 /*ResSlot.w10*/, pp_ld_u32(pp_ld_u32(r + 12 /*ResSlot.p0C*/)));
                pp_st_u32(objs + 0 /*Tab.ptr*/, (u32)(s32)pp_call_i(0x80096B5Cu, "iii", "lookup_with_output", 3, pp_ai(_fp + 0 + 20 /*ParseCtx.ctx*/), pp_ai(1329743940), pp_ai(objs + 4 /*Tab.count*/)));
                texs = 0x80151AE8u + (u32)slot * 8u;
                pp_st_u32(texs + 0 /*Tab.ptr*/, (u32)(s32)pp_call_i(0x80096B5Cu, "iii", "lookup_with_output", 3, pp_ai(_fp + 0 + 20 /*ParseCtx.ctx*/), pp_ai(1415071812), pp_ai(texs + 4 /*Tab.count*/)));
                pals = 0x80138670u + (u32)slot * 8u;
                pp_st_u32(pals + 0 /*Tab.ptr*/, (u32)(s32)pp_call_i(0x80096B5Cu, "iii", "lookup_with_output", 3, pp_ai(_fp + 0 + 20 /*ParseCtx.ctx*/), pp_ai(1347176516), pp_ai(pals + 4 /*Tab.count*/)));
                if (pp_ld_u8(r + 6 /*ResSlot.type*/) >= 101 && pp_ld_u8(r + 6 /*ResSlot.type*/) < 120)
                    {
                        pp_st_u32(0x801392D0u, (u32)(s32)pp_call_i(0x80096B5Cu, "iii", "lookup_with_output", 3, pp_ai(_fp + 0 + 20 /*ParseCtx.ctx*/), pp_ai(1347700804), pp_ai(0x801392D4u)));
                    }
                tx = (s32)pp_call_i(0x80096B5Cu, "iii", "lookup_with_output", 3, pp_ai(_fp + 0 + 20 /*ParseCtx.ctx*/), pp_ai(1415072836), pp_ai(_fp + 0 + 8 /*ParseCtx.size*/));
                img = (s32)pp_call_i(0x80096B5Cu, "iii", "lookup_with_output", 3, pp_ai(_fp + 0 + 20 /*ParseCtx.ctx*/), pp_ai(1229799751), pp_ai(0));
                pp_call_v(0x80096A00u, "iii", "dl_image_addrs_rebase", 3, pp_ai((u32)tx), pp_ai((u32)(tx + pp_ld_s32(_fp + 0 + 8 /*ParseCtx.size*/))), pp_ai((u32)img));
                for (i = 0; i < pp_ld_s32(texs + 4 /*Tab.count*/); i++)
                    {
                        ({ u32 _t1 = pp_ld_u32(texs + 0 /*Tab.ptr*/) + (u32)i * 36u + 24 /*TexRec.w18*/; pp_st_u32(_t1, pp_ld_u32(_t1) + (u32)img * 1u); });
                    }
                for (i = 0; i < pp_ld_s32(pals + 4 /*Tab.count*/); i++)
                    {
                        ({ u32 _t2 = pp_ld_u32(pals + 0 /*Tab.ptr*/) + (u32)i * 24u + 20 /*PalRec.w14*/; pp_st_u32(_t2, pp_ld_u32(_t2) + (u32)img * 1u); });
                    }
                if (first != 0)
                    {
                        for (i = 0; i < pp_ld_s32(objs + 4 /*Tab.count*/); i++)
                            {
                                for (j = 0; j < pp_ld_s16(pp_ld_u32(0x801161F4u + (u32)slot * 8u + 0 /*Tab.ptr*/) + (u32)i * 88u + 22 /*ObjRec.nsub*/); j++)
                                    {
                                        ({ u32 _t3 = pp_ld_u32(objs + 0 /*Tab.ptr*/) + (u32)i * 88u + 32 /*ObjRec.sub*/ + (u32)j * 16u + 0 /*SubRec.a*/; pp_st_u32(_t3, pp_ld_u32(_t3) + (first != 0 ? src : base) * 1u); });
                                        ({ u32 _t4 = pp_ld_u32(objs + 0 /*Tab.ptr*/) + (u32)i * 88u + 32 /*ObjRec.sub*/ + (u32)j * 16u + 4 /*SubRec.b*/; pp_st_u32(_t4, pp_ld_u32(_t4) + (first != 0 ? src : base) * 1u); });
                                        pp_call_v(0x80096734u, "iiiii", "dl_relocate", 5, pp_ai(pp_ld_u32(pp_ld_u32(objs + 0 /*Tab.ptr*/) + (u32)i * 88u + 32 /*ObjRec.sub*/ + (u32)j * 16u + 0 /*SubRec.a*/)), pp_ai((u32)(s32)(first != 0 ? src : base)), pp_ai((u32)-1), pp_ai((u32)(pp_ld_s8(0x80140A04u) != 0)), pp_ai((u32)flags));
                                    }
                            }
                    }
                if (pp_ld_u8(r + 6 /*ResSlot.type*/) >= 101 && pp_ld_u8(r + 6 /*ResSlot.type*/) < 120)
                    {
                        for (i = 0; i < pp_ld_s32(0x801392D4u); i++)
                            {
                                ({ u32 _t5 = pp_ld_u32(0x801392D0u) + (u32)i * 36u + 28 /*TexRec.w1C*/; pp_st_u32(_t5, pp_ld_u32(_t5) + (first != 0 ? src : base) * 1u); });
                                ({ u32 _t6 = pp_ld_u32(0x801392D0u) + (u32)i * 36u + 24 /*TexRec.w18*/; pp_st_u32(_t6, pp_ld_u32(_t6) + (first != 0 ? src : base) * 1u); });
                            }
                    }
                pp_st_s8(r + 1 /*ResSlot.loaded*/, 1);
                pp_call_v(0x800965BCu, "i", "res_models_mirror_apply", 1, pp_ai((u32)slot));
            }
    }
}

PPRet pp_thunk_res_slot_fixup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_slot_fixup((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_res_slot_fixup = { "res_slot_fixup", 0x80096CA8u, "ii", 'v', 32, pp_thunk_res_slot_fixup, 'g' };
