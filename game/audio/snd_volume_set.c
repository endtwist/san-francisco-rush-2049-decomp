/*
 * snd_volume_set — sets the volume of a sound handle.
 *
 * Under the command lock 0x80142728 it calls snd_params_set with the volume
 * clamped to 0..1 and the other three parameters unchanged (-2.0), which posts
 * sound command 4 if the value differs from the current one.
 *
 * ROM: 0x80091E5C (216 bytes)
 */
#include "pp_rt.h"

static u32 pp_snd_handle_lookup(s32 h);
static u32 pp_snd_cmd_alloc(void);
static void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w);
void pp_snd_volume_set(s32 h, f32 opacity);

/* Maps a sound handle to its 68-byte node, or 0 if the handle is stale (ROM 0x80091BA8). */
static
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

/* Takes a free 24-byte command block from the pool, or 0 if none is free (ROM 0x80091B00). */
static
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

/* Posts command 4 (update parameters) for a sound handle (ROM 0x80091CA4). */
static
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

void pp_snd_volume_set(s32 h, f32 opacity)
{
    {
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        pp_snd_params_set(h, opacity < 0.0f ? 0.0f : (opacity > 1.0f ? 1.0f : opacity), -2.0f, -2.0f, -2.0f);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_snd_volume_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_volume_set((s32)a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_snd_volume_set = { "snd_volume_set", 0x80091E5Cu, "if", 'v', 32, pp_thunk_snd_volume_set, 'g' };
