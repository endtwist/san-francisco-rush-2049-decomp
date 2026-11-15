/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_update_a
 *   ROM addr : 0x800F4D94   size: 600 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_update_a.c (byte-matched; lock src/blob/audio_update_a.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_update_a.c (see docs/058). */
#include "pp_rt.h"

void pp_audio_update_a(void);

/* audio_update_a @ 0x800F4D94: mechanically ported by port.py */
void pp_audio_update_a(void)
{
    {
        s32 player;
        s32 which;
        s32 j;
        s32 offset;
        s32 selector = (s32)((((s32)(pp_ld_s8(0x8014978Cu))) - 14));
        u32 record;
        u32 live;
        u32 stats;
        u32 value;
        for ((player = (s32)(0)); (player < ((s32)(pp_ld_s16(0x8014A108u)))); (player++))
            {
                (record = (u32)((0x8014A118u + (u32)(player) * 76u)));
                (offset = (s32)((selector * 64)));
                if ((pp_ld_u32((record + 72 /*Player76.handle*/)) == ((u32)(0))))
                    pp_st_u32((record + 72 /*Player76.handle*/), ((u32)((0x80146150u + (u32)(pp_ld_u8((record + 1 /*Player76.selector*/))) * 4u))));
                if ((pp_ld_u32((pp_ld_u32((pp_ld_u32((record + 72 /*Player76.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) == ((u32)(0))))
                    return;
                (live = (u32)((0x80152038u + (u32)(player) * 120u)));
                for ((which = (s32)(0)); (which < 2); (which++))
                    {
                        if ((which == 0))
                            (stats = (u32)(((u32)((((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((pp_ld_u32((record + 72 /*Player76.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)(offset) * 1u)) + (u32)(1292) * 1u))))));
                        else
                            (stats = (u32)(((u32)((((u32)(((u32)(0x80151410u))) + (u32)(offset) * 1u))))));
                        if ((pp_ld_u32((stats + 4 /*.maximum*/)) < pp_ld_u32((live + 8 /*.maximum*/))))
                            pp_st_u32((stats + 4 /*.maximum*/), pp_ld_u32((live + 8 /*.maximum*/)));
                        (value = (u32)(((u32)(pp_div_s32(pp_ld_s32((live + 20 /*.total*/)), pp_ld_s32(0x80140804u))))));
                        if ((pp_ld_u32((stats + 8 /*.rate*/)) < value))
                            pp_st_u32((stats + 8 /*.rate*/), value);
                        ({ u32 _t1 = (stats + 12 /*.total*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) + (u32)(((u32)(pp_ld_s32((live + 20 /*.total*/))))))); });
                        ({ u32 _t2 = (stats + 16 /*.frames*/); pp_st_u16(_t2, (u16)((s32)pp_ld_u16(_t2) + (s32)(pp_ld_s32(0x80140804u)))); });
                        ({ u32 _t3 = (stats + 18 /*.extra*/); pp_st_u16(_t3, (u16)((s32)pp_ld_u16(_t3) + (s32)(((s32)(pp_ld_u16((record + 64 /*Player76.half64*/))))))); });
                        for ((j = (s32)(0)); (j < 10); (j++))
                            ({ u32 _t4 = ((stats + 20 /*.counters*/) + (u32)(j) * 4u); pp_st_u32(_t4, (u32)((u32)pp_ld_u32(_t4) + (u32)(((u32)(pp_ld_s16(((live + 72 /*.counters*/) + (u32)(j) * 2u))))))); });
                    }
                pp_call_v(0x800CD8ECu, "ii", "func_800CD8EC", 2, pp_ai((u32)(pp_ld_u32((record + 72 /*Player76.handle*/)))), pp_ai((u32)(((u8)(pp_ld_s8(0x8014978Cu))))));
            }
    }
}

PPRet pp_thunk_audio_update_a(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_update_a();
    return r;
}
const PPPortInfo pp_info_audio_update_a = { "audio_update_a", 0x800F4D94u, "", 'v', 32, pp_thunk_audio_update_a, 'g' };
