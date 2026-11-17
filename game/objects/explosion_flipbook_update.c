/*
 * explosion_flipbook_update — effect-node callback of the car explosion flipbook.
 *
 * Does nothing while 0x801170FC is non-zero. The effect is freed when the
 * update flag is 0 or the car's active byte is clear. Otherwise the car
 * vector is copied into the scene node's data (+36..+44), the node value
 * counts down by the frame time and each time it expires it is reset to
 * 0x801239C8 and the texture is advanced through the table at 0x80142908
 * (30 frames, then the node is freed). On frame 3 it calls car_explosion_spawn
 * for the car; on frame 4, with fewer than four players and either 0x80156994
 * or 0x8014978C >= 6, it calls the scorch-mark overlay function 0x8038A408
 * with the car position and the car slot (the same s16 the car address was
 * computed from).
 *
 * ROM: 0x800908A0 (712 bytes)
 */
#include "pp_rt.h"

void pp_explosion_flipbook_update(u32 node, s16 update);

/* explosion_flipbook_update @ 0x800908A0 */
void pp_explosion_flipbook_update(u32 node, s16 update)
{
    {
        if (pp_ld_s32(0x801170FCu))
            return;
        if (!update || (pp_ld_s16(node + 8 /*Node.state*/) >= 0 && !pp_ld_s8(0x8014A250u + (u32)pp_ld_s16(node + 8 /*Node.state*/) * 2056u + 1600 /*Model2056.active*/)))
            {
                pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)pp_ld_s16(node + 6 /*Node.id*/)), pp_ai(0), pp_ai(0));
                pp_st_s16(node + 6 /*Node.id*/, -1);
                pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(node), pp_ai(1));
                return;
            }
        if (pp_ld_s16(node + 8 /*Node.state*/) >= 0)
            {
                pp_st_f32(pp_ld_u32(0x8012E700u + (u32)pp_ld_s16(node + 6 /*Node.id*/) * 68u + 8 /*Object68.data*/) + 9 * 4u, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(node + 8 /*Node.state*/) * 952u + 8 /*Car952.pos*/ + 0 * 4u));
                pp_st_f32(pp_ld_u32(0x8012E700u + (u32)pp_ld_s16(node + 6 /*Node.id*/) * 68u + 8 /*Object68.data*/) + 10 * 4u, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(node + 8 /*Node.state*/) * 952u + 8 /*Car952.pos*/ + 1 * 4u));
                pp_st_f32(pp_ld_u32(0x8012E700u + (u32)pp_ld_s16(node + 6 /*Node.id*/) * 68u + 8 /*Object68.data*/) + 11 * 4u, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(node + 8 /*Node.state*/) * 952u + 8 /*Car952.pos*/ + 2 * 4u));
            }
        pp_st_f32(node + 16 /*Node.value*/, pp_ld_f32(node + 16 /*Node.value*/) - pp_ld_f32(0x8002EB94u));
        if (pp_ld_s16(node + 8 /*Node.state*/) < 0 || pp_ld_f32(node + 16 /*Node.value*/) <= 0.0f)
            {
                pp_st_f32(node + 16 /*Node.value*/, pp_ld_f32(0x801239C8u));
                if (pp_ld_s16(node + 4 /*Node.count*/) == 30)
                    {
                        pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)pp_ld_s16(node + 6 /*Node.id*/)), pp_ai(0), pp_ai(0));
                        pp_st_s16(node + 6 /*Node.id*/, -1);
                        pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(node), pp_ai(1));
                        return;
                    }
                pp_st_u16(0x8012E700u + (u32)pp_ld_s16(node + 6 /*Node.id*/) * 68u + 20 /*Object68.texture*/, pp_ld_u16(0x80142908u + (u32)pp_ld_s16(node + 4 /*Node.count*/) * 2u));
                pp_st_s16(node + 4 /*Node.count*/, (s16)(pp_ld_s16(node + 4 /*Node.count*/) + 1));
                if (pp_ld_s16(node + 8 /*Node.state*/) >= 0)
                    {
                        if (pp_ld_s16(0x8014A108u) < 4 && (pp_ld_s8(0x80156994u) || pp_ld_s8(0x8014978Cu) >= 6) && pp_ld_s16(node + 4 /*Node.count*/) == 4)
                            pp_call_v(0x8038A408u, "ii", "func_8038A408", 2, pp_ai(0x80152818u + (u32)pp_ld_s16(node + 8 /*Node.state*/) * 952u + 8 /*Car952.pos*/), pp_ai((u32)(s32)pp_ld_s16(node + 8 /*Node.state*/)));   /* ROM: a1 = (s16)node->state */
                        if (pp_ld_s16(node + 4 /*Node.count*/) == 3)
                            pp_call_v(0x80090308u, "i", "car_explosion_spawn", 1, pp_ai((u32)pp_ld_s16(node + 8 /*Node.state*/)));
                    }
            }
    }
}

PPRet pp_thunk_explosion_flipbook_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_explosion_flipbook_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_explosion_flipbook_update = { "explosion_flipbook_update", 0x800908A0u, "ii", 'v', 32, pp_thunk_explosion_flipbook_update, 'o' };
