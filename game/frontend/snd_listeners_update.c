/*
 * snd_listeners_update — places the node of each player with one.
 *
 * For each of the num_humans (0x8014A108) player records (0x8014A118, 76 bytes) whose node (+0x44) is not -1, calls snd_listener_vectors_set with the node and the vectors of the player's car model
 * (0x8014A250 + 0x808 * model).
 *
 * ROM: 0x800DEC8C (236 bytes)
 */
#include "pp_rt.h"

void pp_snd_listeners_update(void);

void pp_snd_listeners_update(void)
{
    {
        s32 i;
        u32 node;
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
                if (pp_ld_u32(0x8014A118u + (u32)i * 76u + 68 /*.node*/) != (u32)-1)
                    {
                        node = pp_ld_u32(0x8014A118u + (u32)i * 76u + 68 /*.node*/);
                        pp_call_v(0x800DEBACu, "iiiii", "snd_listener_vectors_set", 5, pp_ai(node), pp_ai(0x8014A250u + pp_ld_u8(0x8014A118u + (u32)i * 76u + 0 /*.model*/) * 2056u + 556 /*.pos*/), pp_ai(0x801141B0u), pp_ai(0x80150B70u + (u32)i * 152u + 24 /*.b*/), pp_ai(0x80150B70u + (u32)i * 152u + 12 /*.a*/));
                    }
            }
    }
}

PPRet pp_thunk_snd_listeners_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_listeners_update();
    return r;
}
const PPPortInfo pp_info_snd_listeners_update = { "snd_listeners_update", 0x800DEC8Cu, "", 'v', 32, pp_thunk_snd_listeners_update, 'g' };
