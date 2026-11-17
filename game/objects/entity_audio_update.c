/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : entity_audio_update
 *   ROM addr : 0x800B6138   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/entity_audio_update.c (byte-matched; lock src/blob/entity_audio_update.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/entity_audio_update.c (see docs/058). */
#include "pp_rt.h"

void pp_entity_audio_update(void);

/* entity_audio_update @ 0x800B6138: mechanically ported by port.py */
void pp_entity_audio_update(void)
{
    {
        u32 var_v0;
        s32 var_v1;
        pp_call_v(0x800B6024u, "", "audio_occlusion", 0);
        var_v0 = 0x8014A118u;
        var_v1 = 0;
        if (pp_ld_s16(0x8014A108u) > 0)
            {
                do
                    {
                        pp_st_s32(var_v0 + 8 * 1u, 0);
                        pp_st_s32(var_v0 + 4 * 1u, 0);
                        pp_st_s32(var_v0 + 12 * 1u, 0);
                        pp_st_f32(var_v0 + 16 * 1u, 0.0f);
                        pp_st_f32(var_v0 + 20 * 1u, 0.0f);
                        var_v1 = var_v1 + 1;
                        var_v0 += 76 * 1u;
                    }
                while (var_v1 < pp_ld_s16(0x8014A108u));
            }
    }
}

PPRet pp_thunk_entity_audio_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_audio_update();
    return r;
}
const PPPortInfo pp_info_entity_audio_update = { "entity_audio_update", 0x800B6138u, "", 'v', 32, pp_thunk_entity_audio_update, 'g' };
