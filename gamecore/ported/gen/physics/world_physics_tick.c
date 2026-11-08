/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : world_physics_tick
 *   ROM addr : 0x800EC2F8   size: 1564 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/world_physics_tick.c (byte-matched; lock src/blob/world_physics_tick.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/world_physics_tick.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_func_800B930C(s32 index);
void pp_world_physics_tick(void);

static /* func_800B930C @ 0x800B930C: mechanically ported by port.py */
s32 pp_func_800B930C(s32 index)
{
    {
        if (((index + 1) == ((s32)(pp_ld_s16((0x80151CE8u + 8 /*Route.count*/))))))
            return ((s32)(pp_ld_s16((0x80151CE8u + 2 /*Route.first*/))));
        return (index + 1);
    }
}

/* world_physics_tick @ 0x800EC2F8: mechanically ported by port.py */
void pp_world_physics_tick(void)
{
    {
        s32 i;
        s32 j;
        s32 index;
        u32 car;
        u32 player;
        u32 bounds;
        f32 preserved;
        f32 value;
        f32 maxlen;
        pp_st_s8(0x80152744u, ((s8)(0)));
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x801543CAu)))); (i++))
            {
                (car = (u32)((0x8014A250u + (u32)(i) * 2056u)));
                (player = (u32)((0x80152818u + (u32)(i) * 952u)));
                (preserved = (f32)(pp_ld_f32((car + 1816 /*Car.preserved*/))));
                for ((j = (s32)(0)); (((u32)(j)) < 2056u); (j++))
                    pp_st_s8(((((u32)(car))) + (u32)(j) * 1u), ((s8)(0)));
                pp_st_f32((car + 1816 /*Car.preserved*/), preserved);
                for ((j = (s32)(0)); (((u32)(j)) < 952u); (j++))
                    pp_st_s8(((((u32)(player))) + (u32)(j) * 1u), ((s8)(0)));
                pp_st_u32((car + 0 /*Car.object*/), pp_ld_u32(0x80110D08u));
                pp_st_s16((car + 1994 /*Car.half1994*/), ((s16)((((s32)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 7 /*Config.owner*/)))) == 0))));
                pp_st_s8((player + 862 /*Player.byte862*/), ((s8)(2)));
                pp_st_s8((player + 860 /*Player.byte860*/), ((s8)((-1))));
                pp_st_s8((player + 861 /*Player.byte861*/), pp_ld_s8((player + 862 /*Player.byte862*/)));
                (index = (s32)(((((s32)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 7 /*Config.owner*/)))) == 6) ? (6 - i) : ((i - ((s32)(pp_ld_s16(0x8014A108u)))) + 1))));
                pp_st_f32((player + 256 /*Player.distance*/), ((f32)((-index))));
                pp_st_s8((car + 2027 /*Car.byte2027*/), ((s8)(1)));
                pp_st_s8((car + 2026 /*Car.byte2026*/), ((s8)(1)));
                pp_st_s8((player + 777 /*Player.byte777*/), pp_ld_s8((car + 2027 /*Car.byte2027*/)));
                pp_st_s8((player + 785 /*Player.byte785*/), ((s8)((-1))));
                pp_st_s16((car + 2022 /*Car.half2022*/), ((s16)(0)));
                pp_st_f32((car + 2028 /*Car.scale*/), 0x1.0000000000000p+0f);
                pp_st_f32((car + 2032 /*Car.time_boost*/), 0x1.0000000000000p+0f);
                pp_st_f32((player + 260 /*Player.last_distance*/), (-0x1.9000000000000p+6f));
                pp_st_f32((car + 1024 /*Car.value1024*/), 0x1.0000000000000p+0f);
                pp_st_s16((car + 1988 /*Car.half1988*/), ((s16)(0)));
                pp_st_s16((car + 1732 /*Car.half1732*/), ((s16)((-1))));
                pp_st_s8((player + 856 /*Player.byte856*/), ((s8)(0)));
                pp_st_s32((car + 1020 /*Car.word1020*/), (-1));
                pp_call_v(0x800B27E4u, "i", "func_800B27E4", 1, pp_ai((u32)(player)));
                pp_st_s16((car + 1992 /*Car.half1992*/), ((s16)((((((s32)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 6 /*Config.flags*/)))) & 128)) != 0))));
                if (pp_ld_s16((car + 1992 /*Car.half1992*/)))
                    {
                        pp_st_s16(((0x8014A250u + (u32)(({ u32 _t1 = 0x80152744u; s8 _o = pp_ld_s8(_t1); s8 _n = (s8)(_o + 1); pp_st_s8(_t1, _n); _o; })) * 2056u) + 1990 /*Car.half1990*/), ((s16)(i)));
                        pp_st_s8((player + 859 /*Player.byte859*/), ((s8)(i)));
                        pp_st_s8((player + 238 /*Player.byte238*/), ((s8)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 5 /*Config.place*/)))));
                        pp_st_s8((car + 1996 /*Car.byte1996*/), ((s8)(((((s32)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 7 /*Config.owner*/)))) < 6) ? 1 : 2))));
                        if ((((s32)(pp_ld_s8((car + 1996 /*Car.byte1996*/)))) == 2))
                            {
                                pp_st_u32((player + 896 /*Player.reference*/), (0x8014A118u + (u32)(i) * 76u));
                                switch (((s32)(pp_ld_s8((0x80146180u + (u32)(i) * 1u)))))
                                    {
                                        case 1:
                                            pp_st_s32((player + 232 /*Player.word232*/), 112);
                                        pp_st_s32((car + 2004 /*Car.word2004*/), 112);
                                        break;
                                        case 2:
                                            pp_st_s32((player + 232 /*Player.word232*/), 16);
                                        pp_st_s32((car + 2004 /*Car.word2004*/), 16);
                                        break;
                                    }
                            }
                        if (pp_ld_u32((player + 896 /*Player.reference*/)))
                            {
                                pp_st_s8((car + 8 /*Car.byte8*/), ((s8)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 1 /*Config.body*/)))));
                                pp_st_s8((car + 9 /*Car.byte9*/), ((s8)(pp_ld_u8((pp_ld_u32((player + 896 /*Player.reference*/)) + 66 /*Reference.flags*/)))));
                                pp_st_s8((car + 10 /*Car.byte10*/), ((s8)((((((s32)(pp_ld_s8((car + 9 /*Car.byte9*/)))) & 1)) ^ 1))));
                                pp_st_s8((car + 11 /*Car.byte11*/), pp_ld_s8(((0x8011103Cu + (u32)((((s32)(pp_ld_s16((car + 1990 /*Car.half1990*/)))) + 1)) * 13u) + (u32)(((u8)(pp_ld_s8((car + 8 /*Car.byte8*/))))) * 1u)));
                                pp_st_s8((car + 12 /*Car.byte12*/), pp_ld_s8(((0x80111080u + (u32)((((s32)(pp_ld_s16((car + 1990 /*Car.half1990*/)))) + 1)) * 13u) + (u32)(((u8)(pp_ld_s8((car + 8 /*Car.byte8*/))))) * 1u)));
                                pp_st_s8((car + 13 /*Car.byte13*/), pp_ld_s8(((0x8011119Cu + (u32)((((s32)(pp_ld_s16((car + 1990 /*Car.half1990*/)))) + 1)) * 13u) + (u32)(((u8)(pp_ld_s8((car + 8 /*Car.byte8*/))))) * 1u)));
                                pp_st_s8((car + 14 /*Car.byte14*/), pp_ld_s8(((0x80111230u + (u32)((((s32)(pp_ld_s16((car + 1990 /*Car.half1990*/)))) + 1)) * 13u) + (u32)(((u8)(pp_ld_s8((car + 8 /*Car.byte8*/))))) * 1u)));
                                pp_st_s8((car + 15 /*Car.byte15*/), pp_ld_s8(((0x8011157Cu + (u32)((((s32)(pp_ld_s16((car + 1990 /*Car.half1990*/)))) + 1)) * 13u) + (u32)(((u8)(pp_ld_s8((car + 8 /*Car.byte8*/))))) * 1u)));
                                pp_st_s8((car + 1997 /*Car.byte1997*/), ((s8)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 2 /*Config.field2*/)))));
                                pp_st_s8((car + 1998 /*Car.byte1998*/), ((s8)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 3 /*Config.field3*/)))));
                                pp_st_s8((car + 1999 /*Car.byte1999*/), ((s8)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 4 /*Config.field4*/)))));
                                pp_st_s8((car + 2013 /*Car.byte2013*/), ((s8)(1)));
                                pp_st_s8((player + 236 /*Player.byte236*/), ((s8)(1)));
                            }
                        else
                            if (pp_ld_s16((car + 1994 /*Car.half1994*/)))
                                {
                                    pp_st_s8((car + 8 /*Car.byte8*/), ((s8)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 1 /*Config.body*/)))));
                                    pp_st_s8((car + 9 /*Car.byte9*/), ((s8)(0)));
                                    pp_st_s8((car + 10 /*Car.byte10*/), ((s8)(1)));
                                    pp_st_s8((car + 11 /*Car.byte11*/), pp_ld_s8(((0x8011103Cu + (u32)(0) * 13u) + (u32)(((u8)(pp_ld_s8((car + 8 /*Car.byte8*/))))) * 1u)));
                                    pp_st_s8((car + 12 /*Car.byte12*/), ((s8)((((s32)(pp_ld_s16((car + 1990 /*Car.half1990*/)))) & 3))));
                                    pp_st_s8((car + 13 /*Car.byte13*/), pp_ld_s8(((0x8011119Cu + (u32)(0) * 13u) + (u32)(((u8)(pp_ld_s8((car + 8 /*Car.byte8*/))))) * 1u)));
                                    pp_st_s8((car + 14 /*Car.byte14*/), pp_ld_s8(((0x80111230u + (u32)(0) * 13u) + (u32)(((u8)(pp_ld_s8((car + 8 /*Car.byte8*/))))) * 1u)));
                                    pp_st_s8((car + 15 /*Car.byte15*/), pp_ld_s8(((0x8011157Cu + (u32)(0) * 13u) + (u32)(((u8)(pp_ld_s8((car + 8 /*Car.byte8*/))))) * 1u)));
                                    pp_st_s8((car + 1997 /*Car.byte1997*/), ((s8)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 2 /*Config.field2*/)))));
                                    pp_st_s8((car + 1998 /*Car.byte1998*/), ((s8)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 3 /*Config.field3*/)))));
                                    pp_st_s8((car + 1999 /*Car.byte1999*/), ((s8)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 4 /*Config.field4*/)))));
                                    pp_st_s8((car + 2013 /*Car.byte2013*/), ((s8)(1)));
                                    pp_st_s8((player + 236 /*Player.byte236*/), ((s8)(1)));
                                }
                        pp_st_s16((car + 2018 /*Car.half2018*/), ((s16)(0)));
                        pp_st_s16((car + 2020 /*Car.half2020*/), ((s16)(pp_func_800B930C(((s32)(pp_ld_s16((car + 2018 /*Car.half2018*/))))))));
                        pp_call_v(0x800EC270u, "ii", "func_800EC270", 2, pp_ai((u32)(car)), pp_ai((u32)(player)));
                        if (((!pp_ld_u32((player + 896 /*Player.reference*/))) && (!pp_ld_s16((car + 1994 /*Car.half1994*/)))))
                            {
                                (bounds = (u32)((0x8011F844u + (u32)(((u8)(pp_ld_s8((car + 8 /*Car.byte8*/))))) * 16u)));
                                (value = (f32)(pp_ld_f32((bounds + 8 /*Bounds.side*/))));
                                pp_st_f32((car + 268 /*Car.value268*/), value);
                                pp_st_f32((car + 244 /*Car.value244*/), value);
                                (value = (f32)((-pp_ld_f32((bounds + 8 /*Bounds.side*/)))));
                                pp_st_f32((car + 280 /*Car.value280*/), value);
                                pp_st_f32((car + 256 /*Car.value256*/), value);
                                (value = (f32)(pp_ld_f32((bounds + 12 /*Bounds.height*/))));
                                pp_st_f32((car + 260 /*Car.value260*/), value);
                                pp_st_f32((car + 248 /*Car.value248*/), value);
                                (value = (f32)(pp_ld_f32((bounds + 12 /*Bounds.height*/))));
                                pp_st_f32((car + 284 /*Car.value284*/), value);
                                pp_st_f32((car + 272 /*Car.value272*/), value);
                                (value = (f32)(pp_ld_f32((bounds + 0 /*Bounds.front*/))));
                                pp_st_f32((car + 264 /*Car.value264*/), value);
                                pp_st_f32((car + 252 /*Car.value252*/), value);
                                (value = (f32)((-pp_ld_f32((bounds + 4 /*Bounds.rear*/)))));
                                pp_st_f32((car + 288 /*Car.value288*/), value);
                                pp_st_f32((car + 276 /*Car.value276*/), value);
                                (maxlen = (f32)(((pp_ld_f32((bounds + 0 /*Bounds.front*/)) > pp_ld_f32((bounds + 4 /*Bounds.rear*/))) ? pp_ld_f32((bounds + 0 /*Bounds.front*/)) : pp_ld_f32((bounds + 4 /*Bounds.rear*/)))));
                                pp_st_f32((car + 1620 /*Car.radius*/), sqrtf(((((maxlen * maxlen) + (pp_ld_f32((bounds + 8 /*Bounds.side*/)) * pp_ld_f32((bounds + 8 /*Bounds.side*/))))) + (pp_ld_f32((bounds + 12 /*Bounds.height*/)) * pp_ld_f32((bounds + 12 /*Bounds.height*/))))));
                            }
                    }
            }
        for ((i = (s32)(((s32)(pp_ld_s16(0x801543CAu))))); (i < 6); (i++))
            {
                (car = (u32)((0x8014A250u + (u32)(i) * 2056u)));
                pp_st_s16((car + 1994 /*Car.half1994*/), ((s16)((((s32)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 7 /*Config.owner*/)))) == 0))));
                pp_st_s8((car + 1996 /*Car.byte1996*/), ((s8)(0)));
                pp_st_s16((car + 1992 /*Car.half1992*/), ((s16)(0)));
            }
        if ((pp_ld_s32(0x801174B4u) & 8))
            {
                pp_st_s8(((0x8014A250u + (u32)(0) * 2056u) + 9 /*Car.byte9*/), ((s8)(0)));
                pp_st_s8(((0x8014A250u + (u32)(0) * 2056u) + 10 /*Car.byte10*/), ((s8)(1)));
            }
        pp_st_s8(0x80152015u, ((s8)(0)));
        pp_st_s16(0x80153E84u, pp_ld_s16(0x8015274Cu));
        if ((((s32)(pp_ld_s16(0x80153FD2u))) >= 2))
            ({ u32 _t2 = 0x80153E84u; pp_st_s16(_t2, (s16)((s32)pp_ld_s16(_t2) + (s32)(7))); });
        pp_st_s16(0x80153F08u, pp_ld_s16(0x80153E84u));
        pp_st_s16(0x80153F24u, ((s16)((-1))));
        pp_st_s16(0x80153F40u, ((s16)(0)));
    }
}

PPRet pp_thunk_world_physics_tick(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_world_physics_tick();
    return r;
}
const PPPortInfo pp_info_world_physics_tick = { "world_physics_tick", 0x800EC2F8u, "", 'v', 32, pp_thunk_world_physics_tick, 'g' };
