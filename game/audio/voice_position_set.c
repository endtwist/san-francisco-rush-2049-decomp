/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_clip_planes
 *   ROM addr : 0x800BF2B8   size: 220 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/groups/codex_entity_helpers_a10/group.c (byte-matched; lock src/blob/groups/codex_entity_helpers_a10/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/voice_position_set.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_snd_handle_lookup(s32 h);
static void pp_voice_slot_hook_noop(u32 c);
void pp_voice_position_set(s32 h, u32 p, s32 unused, f32 a, f32 b);

static /* snd_handle_lookup @ 0x80091BA8: mechanically ported by port.py */
u32 pp_snd_handle_lookup(s32 h)
{
    {
        if (h == -1)
            {
                return 0;
            }
        if (pp_ld_s32(pp_ld_u32(0x80110244u) + (u32)(h & pp_ld_s32(0x80146104u)) * 68u + 12 /*Entity.id*/) != h)
            {
                return 0;
            }
        return pp_ld_u32(0x80110244u) + (u32)(h & pp_ld_s32(0x80146104u)) * 68u;
    }
}

static /* voice_slot_hook_noop @ 0x800BF01C: mechanically ported by port.py */
void pp_voice_slot_hook_noop(u32 c)
{
    {
        if (c)
            {
            }
        /* if (0) block dropped */
    }
}

/* camera_clip_planes @ 0x800BF2B8: mechanically ported by port.py */
void pp_voice_position_set(s32 h, u32 p, s32 unused, f32 a, f32 b)
{
    {
        u32 e;
        u32 c;
        f32 value;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        e = pp_snd_handle_lookup(h);
        if (e != 0)
            {
                c = pp_ld_u32(e + 64 /*Entity.cam*/);
                pp_voice_slot_hook_noop(c);
                pp_st_f32(c + 12 /*CamSlot.x*/, pp_ld_f32(p + 0 * 4u));
                pp_st_f32(c + 16 /*CamSlot.y*/, pp_ld_f32(p + 1 * 4u));
                pp_st_f32(c + 20 /*CamSlot.z*/, pp_ld_f32(p + 2 * 4u));
                if (a < 0.0f)
                    {
                        pp_st_f32(c + 28 /*CamSlot.blend*/, 0.0f);
                    }
                else
                    {
                        if (a > 1.0f)
                            value = 1.0f;
                        else
                            value = a;
                        pp_st_f32(c + 28 /*CamSlot.blend*/, value);
                    }
                pp_st_f32(c + 36 /*CamSlot.extra*/, b);
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_voice_position_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_position_set((s32)a[0].v.i, a[1].v.i, (s32)a[2].v.i, a[3].v.f, a[4].v.f);
    return r;
}
const PPPortInfo pp_info_voice_position_set = { "voice_position_set", 0x800BF2B8u, "iiiff", 'v', 32, pp_thunk_voice_position_set, 'g' };
