/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : stat_lap_complete
 *   ROM addr : 0x800FE924   size: 220 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/groups/codex_transform_b109/group.c (byte-matched; lock src/blob/groups/codex_transform_b109/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/stat_lap_complete.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80091BA8(s32 h);
static u32 pp_func_80091B00(void);
static void pp_entity_transform_calc(s32 h, f32 x, f32 y, f32 z, f32 w);
void pp_stat_lap_complete(s32 h, f32 value);

static /* func_80091BA8 @ 0x80091BA8: mechanically ported by port.py */
u32 pp_func_80091BA8(s32 h)
{
    {
        if ((h == (-1)))
            return ((u32)(0));
        if ((pp_ld_s32(((pp_ld_u32(0x80110244u) + (u32)((h & pp_ld_s32(0x80146104u))) * 68u) + 12 /*Entity.id*/)) != h))
            return ((u32)(0));
        return (pp_ld_u32(0x80110244u) + (u32)((h & pp_ld_s32(0x80146104u))) * 68u);
    }
}

static /* func_80091B00 @ 0x80091B00: mechanically ported by port.py */
u32 pp_func_80091B00(void)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < 128); (i++))
            {
                if ((((s32)(pp_ld_s8(((0x80142DD8u + (u32)(i) * 24u) + 3 /*Msg.used*/)))) == 0))
                    {
                        pp_st_s8(((0x80142DD8u + (u32)(i) * 24u) + 3 /*Msg.used*/), ((s8)(1)));
                        pp_st_s16(((0x80142DD8u + (u32)(i) * 24u) + 0 /*Msg.id*/), ((s16)((-1))));
                        return (0x80142DD8u + (u32)(i) * 24u);
                    }
            }
        return ((u32)(0));
    }
}

static /* entity_transform_calc @ 0x80091CA4: mechanically ported by port.py */
void pp_entity_transform_calc(s32 h, f32 x, f32 y, f32 z, f32 w)
{
    {
        u32 m = (u32)(((u32)(0)));
        u32 e = (u32)(pp_func_80091BA8(h));
        if ((e != ((u32)(0))))
            {
                if (((((((x != (-0x1.0000000000000p+1f)) && (x != pp_ld_f32((e + 36 /*Entity.x*/))))) || (((y != (-0x1.0000000000000p+1f)) && (y != pp_ld_f32((e + 40 /*Entity.y*/)))))) || (((z != (-0x1.0000000000000p+1f)) && (z != pp_ld_f32((e + 44 /*Entity.z*/)))))) || (((w != (-0x1.0000000000000p+1f)) && (w != pp_ld_f32((e + 48 /*Entity.w*/)))))))
                    {
                        (m = (u32)(pp_func_80091B00()));
                        pp_st_s8((m + 2 /*Msg.type*/), ((s8)(4)));
                        pp_st_u32((m + 20 /*Msg.ent*/), e);
                        ({ u32 _t1 = (e + 26 /*Entity.msgCount*/); u8 _o = pp_ld_u8(_t1); u8 _n = (u8)(_o + 1); pp_st_u8(_t1, _n); _o; });
                        if (((x != (-0x1.0000000000000p+1f)) && (x != pp_ld_f32((e + 36 /*Entity.x*/)))))
                            pp_st_f32((((m + 4 /*Msg.payload*/) + 0 /*.value*/) + 0 /*.x*/), x);
                        else
                            pp_st_f32((((m + 4 /*Msg.payload*/) + 0 /*.value*/) + 0 /*.x*/), (-0x1.0000000000000p+1f));
                        if (((y != (-0x1.0000000000000p+1f)) && (y != pp_ld_f32((e + 40 /*Entity.y*/)))))
                            pp_st_f32((((m + 4 /*Msg.payload*/) + 0 /*.value*/) + 4 /*.y*/), y);
                        else
                            pp_st_f32((((m + 4 /*Msg.payload*/) + 0 /*.value*/) + 4 /*.y*/), (-0x1.0000000000000p+1f));
                        if (((z != (-0x1.0000000000000p+1f)) && (z != pp_ld_f32((e + 44 /*Entity.z*/)))))
                            pp_st_f32((((m + 4 /*Msg.payload*/) + 0 /*.value*/) + 8 /*.z*/), z);
                        else
                            pp_st_f32((((m + 4 /*Msg.payload*/) + 0 /*.value*/) + 8 /*.z*/), (-0x1.0000000000000p+1f));
                        if (((w != (-0x1.0000000000000p+1f)) && (w != pp_ld_f32((e + 48 /*Entity.w*/)))))
                            pp_st_f32((((m + 4 /*Msg.payload*/) + 0 /*.value*/) + 12 /*.w*/), w);
                        else
                            pp_st_f32((((m + 4 /*Msg.payload*/) + 0 /*.value*/) + 12 /*.w*/), (-0x1.0000000000000p+1f));
                    }
            }
        if ((m != ((u32)(0))))
            ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801427A8u)))), pp_ai((u32)(((u32)(m)))), pp_ai((u32)(0))));
    }
}

/* stat_lap_complete @ 0x800FE924: mechanically ported by port.py */
void pp_stat_lap_complete(s32 h, f32 value)
{
    {
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        pp_entity_transform_calc(h, (-0x1.0000000000000p+1f), ((value < (-0x1.0000000000000p+0f)) ? (-0x1.0000000000000p+0f) : ((value > 0x1.0000000000000p+0f) ? 0x1.0000000000000p+0f : value)), (-0x1.0000000000000p+1f), (-0x1.0000000000000p+1f));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_stat_lap_complete(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_stat_lap_complete((s32)a[0].v.i, (f32)a[1].v.f);
    return r;
}
const PPPortInfo pp_info_stat_lap_complete = { "stat_lap_complete", 0x800FE924u, "if", 'v', 32, pp_thunk_stat_lap_complete, 'g' };
