/*
 * voice_position_set — moves a playing voice to a new position.
 *
 * Under the sound lock (0x80142728), looks the handle up and, if it is
 * valid, copies the three floats at p into the voice's position record
 * (+12, +16, +20), stores a clamped to 0..1 at +28 and b at +36. A stale
 * handle does nothing. The third argument is unused. The static helpers
 * are copies of snd_handle_lookup (ROM 0x80091BA8) and the empty
 * voice_slot_hook_noop (ROM 0x800BF01C).
 *
 * ROM: 0x800BF2B8 (220 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

static u32 pp_snd_handle_lookup(s32 h);
static void pp_voice_slot_hook_noop(u32 c);
void pp_voice_position_set(s32 h, u32 p, s32 unused, f32 a, f32 b);

static
u32 pp_snd_handle_lookup(s32 h)
{
    {
        if (h == -1)
            {
                return 0;
            }
        if (pp_ld_s32(LD(snd_sources.table) + (u32)(h & LD(snd_handle.index_mask)) * 68u + 12 /*Entity.id*/) != h)
            {
                return 0;
            }
        return LD(snd_sources.table) + (u32)(h & LD(snd_handle.index_mask)) * 68u;
    }
}

static
void pp_voice_slot_hook_noop(u32 c)
{
    {
        if (c)
            {
            }
        /* if (0) block dropped */
    }
}

void pp_voice_position_set(s32 h, u32 p, s32 unused, f32 a, f32 b)
{
    {
        u32 e;
        u32 c;
        f32 value;
        rom_osRecvMesg(0x80142728u, 0, 1);
        e = pp_snd_handle_lookup(h);
        if (e != 0)
            {
                c = LDR(heap_800992AC_5440, e, camera);
                pp_voice_slot_hook_noop(c);
                STR(heap_800C84FC_2816, c, x_c, pp_ld_f32(p + 0 * 4u));
                STR(heap_800C84FC_2816, c, y_10, pp_ld_f32(p + 1 * 4u));
                STR(heap_800C84FC_2816, c, z, pp_ld_f32(p + 2 * 4u));
                if (a < 0.0f)
                    {
                        STR(heap_800C84FC_2816, c, x_1c, 0.0f);
                    }
                else
                    {
                        if (a > 1.0f)
                            value = 1.0f;
                        else
                            value = a;
                        STR(heap_800C84FC_2816, c, x_1c, value);
                    }
                STR(heap_800C84FC_2816, c, f36, b);
            }
        rom_osSendMesg(0x80142728u, 0, 0);
    }
}

PPRet pp_thunk_voice_position_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_position_set((s32)a[0].v.i, a[1].v.i, (s32)a[2].v.i, a[3].v.f, a[4].v.f);
    return r;
}
const PPPortInfo pp_info_voice_position_set = { "voice_position_set", 0x800BF2B8u, "iiiff", 'v', 32, pp_thunk_voice_position_set, 'g' };
