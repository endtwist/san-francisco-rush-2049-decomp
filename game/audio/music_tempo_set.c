/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : music_tempo_set
 *   ROM addr : 0x800B200C   size: 980 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/music_tempo_set.c (byte-matched; lock src/blob/music_tempo_set.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/music_tempo_set.c (see docs/058). */
#include "pp_rt.h"

static void pp_resource_set_object(s16 index, u16 object);
void pp_music_tempo_set(s16 player, u8 mode, s32 apply);

static /* resource_set_object @ 0x00000000: mechanically ported by port.py */
void pp_resource_set_object(s16 index, u16 object)
{
    {
        pp_st_u16(((0x8012E700u + (u32)(index) * 68u) + 20 /*Resource68.object*/), object);
    }
}

/* music_tempo_set @ 0x800B200C: mechanically ported by port.py */
void pp_music_tempo_set(s16 player, u8 mode, s32 apply)
{
    {
        u32 model;
        u32 slot;
        s32 mask;
        u16 color;
        s16 i;
        if ((apply && (((s32)(mode)) != 13)))
            {
                if ((pp_ld_u32(((0x80152818u + (u32)(player) * 952u) + 232 /*Model952.flags*/)) & ((u32)(16))))
                    {
                        pp_call_v(0x8000BD90u, "i", "osPfsChecker_full", 1, pp_ai((u32)(0x80034840u)));
                        if (((((s32)(pp_ld_u8(((0x80153E88u + (u32)(player) * 8u) + 7 /*Config8.mode*/)))) != 6) || (((s32)(pp_ld_s8((0x80146180u + (u32)(player) * 1u)))) == 0)))
                            (mask = (s32)((~16)));
                        else
                            if ((((s32)(pp_ld_s8((0x80146180u + (u32)(player) * 1u)))) == 2))
                                (mask = (s32)((~96)));
                            else
                                (mask = (s32)((-1)));
                        ({ u32 _t1 = ((0x8014A250u + (u32)(player) * 2056u) + 2004 /*Vehicle2056.flags*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) & (u32)(((u32)(mask))))); });
                        ({ u32 _t2 = ((0x80152818u + (u32)(player) * 952u) + 232 /*Model952.flags*/); pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) & (u32)(((u32)(mask))))); });
                        pp_call_v(0x80007080u, "i", "osStartThread", 1, pp_ai((u32)(0x80034840u)));
                    }
            }
        (model = (u32)((0x80152818u + (u32)(player) * 952u)));
        if (model)
            {
            }
        (color = (u16)(((u16)pp_call_i(0x80092B80u, "ii", "func_80092B80", 2, pp_ai((u32)(player)), pp_ai((u32)(mode))))));
        (slot = (u32)((0x80139320u + (u32)(player) * 64u)));
        pp_resource_set_object(((s16)(pp_ld_s32((slot + 0 /*Slot64.root*/)))), color);
        pp_st_s32((model + 244 /*Model952.model*/), pp_ld_s32((slot + 0 /*Slot64.root*/)));
        pp_resource_set_object(((s16)(pp_ld_s32((slot + 16 /*Slot64.body*/)))), pp_ld_u16((0x801427C2u + (u32)(((s16)(((((s32)(player)) * 3))))) * 2u)));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 4); (i++))
            pp_resource_set_object(((s16)(pp_ld_s32((((0x80139320u + (u32)(player) * 64u) + 28 /*Slot64.wheels*/) + (u32)(i) * 4u)))), pp_ld_u16(0x801428F8u));
        if ((((s32)(pp_ld_s8(0x80156994u))) || (((s32)(pp_ld_s8(0x8014978Cu))) >= 6)))
            {
                pp_call_v(0x8008D870u, "iii", "func_8008D870", 3, pp_ai((u32)(((s16)(pp_ld_s32(((slot + 28 /*Slot64.wheels*/) + (u32)(0) * 4u)))))), pp_ai((u32)(pp_ld_u32((0x80143F74u + (u32)(pp_ld_s8(((0x8014A250u + (u32)(player) * 2056u) + 15 /*Vehicle2056.type*/))) * 4u)))), pp_ai((u32)((-1))));
            }
        else
            {
                pp_call_v(0x8008D870u, "iii", "func_8008D870", 3, pp_ai((u32)(((s16)(pp_ld_s32(((slot + 28 /*Slot64.wheels*/) + (u32)(0) * 4u)))))), pp_ai((u32)(pp_ld_u32((0x80143F74u + (u32)(13) * 4u)))), pp_ai((u32)((-1))));
            }
        pp_call_v(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)(pp_ld_s32((slot + 0 /*Slot64.root*/)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
        if ((((s32)(pp_ld_s8((model + 861 /*Model952.selection*/)))) != 1))
            pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32((slot + 16 /*Slot64.body*/)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
        if (apply)
            {
                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((slot + 44 /*Slot64.extras*/) + (u32)(0) * 4u)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((slot + 44 /*Slot64.extras*/) + (u32)(1) * 4u)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((slot + 44 /*Slot64.extras*/) + (u32)(2) * 4u)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((slot + 44 /*Slot64.extras*/) + (u32)(3) * 4u)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((slot + 44 /*Slot64.extras*/) + (u32)(4) * 4u)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
                if (((((s32)(mode)) == 13) || (((s32)(pp_ld_s8((model + 861 /*Model952.selection*/)))) < 2)))
                    {
                        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 4); (i++))
                            pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32((((0x80139320u + (u32)(player) * 64u) + 28 /*Slot64.wheels*/) + (u32)(i) * 4u)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
                        if ((((s32)(mode)) == 13))
                            {
                                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32((slot + 16 /*Slot64.body*/)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
                                pp_call_v(0x8000BD90u, "i", "osPfsChecker_full", 1, pp_ai((u32)(0x80034840u)));
                                ({ u32 _t3 = ((0x8014A250u + (u32)(player) * 2056u) + 2004 /*Vehicle2056.flags*/); pp_st_u32(_t3, (u32)((u32)pp_ld_u32(_t3) | (u32)(((u32)(16))))); });
                                ({ u32 _t4 = (model + 232 /*Model952.flags*/); pp_st_u32(_t4, (u32)((u32)pp_ld_u32(_t4) | (u32)(((u32)(16))))); });
                                pp_call_v(0x80007080u, "i", "osStartThread", 1, pp_ai((u32)(0x80034840u)));
                            }
                    }
            }
    }
}

PPRet pp_thunk_music_tempo_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_tempo_set((s16)a[0].v.i, (u8)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_music_tempo_set = { "music_tempo_set", 0x800B200Cu, "iii", 'v', 32, pp_thunk_music_tempo_set, 'g' };
