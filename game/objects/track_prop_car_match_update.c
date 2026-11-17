/*
 * track_prop_car_match_update — effect-node callback that hides a track prop while a player uses its car.
 *
 * With on == 0 the node is freed. Nothing happens while 0x801170FC is non-zero.
 * A prop already flagged 2 only spins: its velocity times the frame time
 * (0x8002EB94) rotates its matrix. Otherwise, when the prop's scene node is
 * flagged visible-capable (top bit of its flags), the prop type (+80) is mapped
 * to a car index (350, 351, 352, 355, 356, 357, 358, 360 become 0 to 7, anything
 * else -1). If any player's car index (+900) equals it the prop stays hidden;
 * otherwise the node is shown and the prop flagged 2. Props without the top
 * bit are hidden.
 *
 * ROM: 0x8010D680 (476 bytes)
 */
#include "pp_rt.h"

void pp_track_prop_car_match_update(u32 h, s16 on);

/* track_prop_car_match_update @ 0x8010D680 */
void pp_track_prop_car_match_update(u32 h, s16 on)
{
    PP_FRAME(_fp, 16);
    {
        u32 t;
        s32 handle;
        s32 index;
        s32 ok;
        u32 flags;
        s32 i;
        u32 vel;
        if (on == 0)
            {
                pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(h), pp_ai(1));
                return;
            }
        if (pp_ld_s32(0x801170FCu) != 0)
            return;
        t = pp_ld_u32(h + 12 /*.thing*/);
        if (pp_ld_u8(t + 4 /*.flags*/) & 2)
            {
                vel = pp_ld_u32(t + 108 /*.vel*/);
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(vel + 0 * 4u) * pp_ld_f32(0x8002EB94u));
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(vel + 1 * 4u) * pp_ld_f32(0x8002EB94u));
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(vel + 2 * 4u) * pp_ld_f32(0x8002EB94u));
                pp_call_v(0x800D03DCu, "ii", "rotateuv", 2, pp_ai(_fp + 0), pp_ai(t + 20 /*.pos*/));
                return;
            }
        handle = pp_ld_s32(t + 12 /*.handle*/);
        flags = pp_ld_u32(0x8012E700u + (u32)(s16)handle * 68u + 0 /*.flags*/);
        if (flags & 2147483648u)
            {
                switch ((s32)pp_ld_s16(t + 80 /*.type*/))
                    {
                        case 350:
                            index = 0;
                        break;
                        case 351:
                            index = 1;
                        break;
                        case 352:
                            index = 2;
                        break;
                        case 355:
                            index = 3;
                        break;
                        case 356:
                            index = 4;
                        break;
                        case 357:
                            index = 5;
                        break;
                        case 358:
                            index = 6;
                        break;
                        case 360:
                            index = 7;
                        break;
                        default:
                            index = -1;
                        break;
                    }
                if (index != -1)
                    {
                        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                            {
                                if (index == pp_ld_s8(0x80152818u + (u32)i * 952u + 900 /*.index*/))
                                    on = 0;
                            }
                        if (on)
                            {
                                pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)handle), pp_ai(0), pp_ai(15));
                                pp_st_u8(t + 4 /*.flags*/, (u8)(pp_ld_u8(t + 4 /*.flags*/) | 2));
                            }
                    }
            }
        else
            {
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)handle), pp_ai(0), pp_ai(15));
            }
    }
}

PPRet pp_thunk_track_prop_car_match_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_prop_car_match_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_track_prop_car_match_update = { "track_prop_car_match_update", 0x8010D680u, "ii", 'v', 32, pp_thunk_track_prop_car_match_update, 'g' };
