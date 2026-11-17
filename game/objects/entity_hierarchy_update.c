/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : entity_hierarchy_update
 *   ROM addr : 0x80091F34   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/groups/codex_transform_b109/group.c (byte-matched; lock src/blob/groups/codex_transform_b109/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/entity_hierarchy_update.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80091BA8(s32 h);
static u32 pp_func_80091B00(void);
static void pp_entity_transform_calc(s32 h, f32 x, f32 y, f32 z, f32 w);
void pp_entity_hierarchy_update(s32 h, f32 value);

static /* func_80091BA8 @ 0x80091BA8: mechanically ported by port.py */
u32 pp_func_80091BA8(s32 h)
{
    {
        if (h == -1)
            return 0;
        if (pp_ld_s32(pp_ld_u32(0x80110244u) + (u32)(h & pp_ld_s32(0x80146104u)) * 68u + 12 /*Entity.id*/) != h)
            return 0;
        return pp_ld_u32(0x80110244u) + (u32)(h & pp_ld_s32(0x80146104u)) * 68u;
    }
}

static /* func_80091B00 @ 0x80091B00: mechanically ported by port.py */
u32 pp_func_80091B00(void)
{
    {
        s32 i;
        for (i = 0; i < 128; i++)
            {
                if (pp_ld_s8(0x80142DD8u + (u32)i * 24u + 3 /*Msg.used*/) == 0)
                    {
                        pp_st_s8(0x80142DD8u + (u32)i * 24u + 3 /*Msg.used*/, 1);
                        pp_st_s16(0x80142DD8u + (u32)i * 24u + 0 /*Msg.id*/, -1);
                        return 0x80142DD8u + (u32)i * 24u;
                    }
            }
        return 0;
    }
}

static /* entity_transform_calc @ 0x80091CA4: mechanically ported by port.py */
void pp_entity_transform_calc(s32 h, f32 x, f32 y, f32 z, f32 w)
{
    {
        u32 m = 0;
        u32 e = pp_func_80091BA8(h);
        if (e != 0)
            {
                if ((x != -2.0f && x != pp_ld_f32(e + 36 /*Entity.x*/)) || (y != -2.0f && y != pp_ld_f32(e + 40 /*Entity.y*/)) || (z != -2.0f && z != pp_ld_f32(e + 44 /*Entity.z*/)) || (w != -2.0f && w != pp_ld_f32(e + 48 /*Entity.w*/)))
                    {
                        m = pp_func_80091B00();
                        pp_st_s8(m + 2 /*Msg.type*/, 4);
                        pp_st_u32(m + 20 /*Msg.ent*/, e);
                        pp_st_u8(e + 26 /*Entity.msgCount*/, (u8)(pp_ld_u8(e + 26 /*Entity.msgCount*/) + 1));
                        if (x != -2.0f && x != pp_ld_f32(e + 36 /*Entity.x*/))
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 0 /*.x*/, x);
                        else
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 0 /*.x*/, -2.0f);
                        if (y != -2.0f && y != pp_ld_f32(e + 40 /*Entity.y*/))
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 4 /*.y*/, y);
                        else
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 4 /*.y*/, -2.0f);
                        if (z != -2.0f && z != pp_ld_f32(e + 44 /*Entity.z*/))
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 8 /*.z*/, z);
                        else
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 8 /*.z*/, -2.0f);
                        if (w != -2.0f && w != pp_ld_f32(e + 48 /*Entity.w*/))
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 12 /*.w*/, w);
                        else
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 12 /*.w*/, -2.0f);
                    }
            }
        if (m != 0)
            (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x801427A8u), pp_ai(m), pp_ai(0));
    }
}

/* entity_hierarchy_update @ 0x80091F34: mechanically ported by port.py */
void pp_entity_hierarchy_update(s32 h, f32 value)
{
    {
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        pp_entity_transform_calc(h, -2.0f, -2.0f, -2.0f, value);
        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_entity_hierarchy_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_hierarchy_update((s32)a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_entity_hierarchy_update = { "entity_hierarchy_update", 0x80091F34u, "if", 'v', 32, pp_thunk_entity_hierarchy_update, 'g' };
