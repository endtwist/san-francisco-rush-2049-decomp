/*
 * entity_hierarchy_update — changes the fourth parameter of a sound handle.
 *
 * Takes the sound queue lock (queue 0x80142728), asks snd_params_set to change
 * only the w value of handle h (the x, y and z arguments are -2.0, meaning
 * unchanged), and releases the lock. snd_params_set looks the handle up with
 * snd_handle_lookup (68-byte nodes in *0x80110244, index mask 0x80146104),
 * allocates a message with snd_cmd_alloc (128 messages of 24 bytes at
 * 0x80142DD8), fills type 4 with the changed values and posts it to the queue at
 * 0x801427A8.
 *
 * ROM: 0x80091F34 (136 bytes)  entity_hierarchy_update
 * ROM: 0x80091CA4  snd_params_set
 * ROM: 0x80091BA8  snd_handle_lookup
 * ROM: 0x80091B00  snd_cmd_alloc
 */
#include "pp_rt.h"

static u32 pp_snd_handle_lookup(s32 h);
static u32 pp_snd_cmd_alloc(void);
static void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w);
void pp_entity_hierarchy_update(s32 h, f32 value);

static /* snd_handle_lookup @ 0x80091BA8 */
u32 pp_snd_handle_lookup(s32 h)
{
    {
        if (h == -1)
            return 0;
        if (pp_ld_s32(pp_ld_u32(0x80110244u) + (u32)(h & pp_ld_s32(0x80146104u)) * 68u + 12 /*Entity.id*/) != h)
            return 0;
        return pp_ld_u32(0x80110244u) + (u32)(h & pp_ld_s32(0x80146104u)) * 68u;
    }
}

static /* snd_cmd_alloc @ 0x80091B00 */
u32 pp_snd_cmd_alloc(void)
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

static /* entity_transform_calc @ 0x80091CA4 */
void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w)
{
    {
        u32 m = 0;
        u32 e = pp_snd_handle_lookup(h);
        if (e != 0)
            {
                if ((x != -2.0f && x != pp_ld_f32(e + 36 /*Entity.x*/)) || (y != -2.0f && y != pp_ld_f32(e + 40 /*Entity.y*/)) || (z != -2.0f && z != pp_ld_f32(e + 44 /*Entity.z*/)) || (w != -2.0f && w != pp_ld_f32(e + 48 /*Entity.w*/)))
                    {
                        m = pp_snd_cmd_alloc();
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
            (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(m), pp_ai(0));
    }
}

/* entity_hierarchy_update @ 0x80091F34 */
void pp_entity_hierarchy_update(s32 h, f32 value)
{
    {
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        pp_snd_params_set(h, -2.0f, -2.0f, -2.0f, value);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_entity_hierarchy_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_hierarchy_update((s32)a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_entity_hierarchy_update = { "entity_hierarchy_update", 0x80091F34u, "if", 'v', 32, pp_thunk_entity_hierarchy_update, 'g' };
