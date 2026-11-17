/*
 * race_car_object_hit_test — tests one car against the world objects it can touch and runs their hit handlers.
 *
 * Despite its name it sets nothing up; it is the per-car object hit test. The argument
 * is the player slot. It returns at once in attract mode (game state bit 8) unless the
 * byte at 0x80156994 is set. In battle mode (game_mode 6) it first walks the active
 * object pool at 0x80151AA8: each object whose type's shape test (function table at
 * 0x80117518) accepts the car gets flag bit 4 and the player recorded, its onHit is
 * called, and it is removed from the pool. Then it finds the leaf of the track's
 * spatial tree (28-byte nodes at the pointer 0x80149770, bounds in x and z) that holds
 * the car's position, and returns if the car is outside the tree. For every object in
 * that leaf's list (indices at the pointer 0x801497C0) with flag bits 2 and 8 set it
 * runs the shape test for the object's shape (0..5; shapes 0 to 2 and 3 to 5 take
 * their arguments in a different order) and, on a hit, sets flag bit 4, records
 * the player and calls onHit.
 *
 * ROM: 0x800BEAA0 (908 bytes)
 */
#include "pp_rt.h"

void pp_race_car_object_hit_test(s16 _a_player);

void pp_race_car_object_hit_test(s16 _a_player)
{
    PP_FRAME(_fp, 80);
    pp_st_s16(_fp + 0, _a_player);
    {
        u32 car;
        u32 node;
        u32 next;
        u32 obj;
        u32 type;
        u32 tree;
        s32 idx;
        s32 i;
        s32 shape;
        u32 a0;
        u32 a1;
        u32 a2;
        f32 x;
        f32 z;
        car = 0x80152818u + (u32)pp_ld_s16(_fp + 0) * 952u;
        if ((pp_ld_s32(0x801174B4u) & 8) && pp_ld_s8(0x80156994u) == 0)
            {
                return;
            }
        if (pp_ld_s32(0x8014A110u) == 6)
            {
                for (node = pp_ld_u32(0x80151AA8u + 16 /*Pool.active*/); node != 0; node = next)
                    {
                        obj = pp_ld_u32(node + 4 /*Node.obj*/);
                        next = pp_ld_u32(node + 0 /*Node.next*/);
                        type = 0x80117530u + (u32)pp_ld_s16(obj + 16 /*Object.type*/) * 48u;
                        if ((s32)pp_call_i(pp_ld_u32(0x80117518u + (u32)pp_ld_s16(type + 16 /*ObjType.shape*/) * 4u), "iiii", "indirect", 4, pp_ai(_fp + 0), pp_ai(obj + 68 /*Object.unk44*/), pp_ai(obj + 84 /*Object.unk54*/), pp_ai(0)))
                            {
                                pp_st_u8(obj + 4 /*Object.flags*/, (u8)(pp_ld_u8(obj + 4 /*Object.flags*/) | 4));
                                pp_st_s8(obj + 92 /*Object.player*/, (s8)pp_ld_s16(_fp + 0));
                                if (pp_ld_u32(type + 8 /*ObjType.onHit*/) != 0)
                                    {
                                        pp_call_v(pp_ld_u32(type + 8 /*ObjType.onHit*/), "i", "indirect", 1, pp_ai(obj));
                                    }
                                pp_call_v(0x800AFA84u, "ii", "pool_node_remove", 2, pp_ai(0x80151AA8u), pp_ai(node));
                            }
                    }
            }
        pp_st_f32(_fp + 28 + 0 * 4u, pp_ld_f32(car + 8 /*Car.pos*/ + 0 * 4u));
        pp_st_f32(_fp + 28 + 1 * 4u, pp_ld_f32(car + 8 /*Car.pos*/ + 1 * 4u));
        pp_st_f32(_fp + 28 + 2 * 4u, pp_ld_f32(car + 8 /*Car.pos*/ + 2 * 4u));
        idx = 0;
        for (; ; )
            {
                tree = pp_ld_u32(0x80149770u) + (u32)idx * 28u;
                if (pp_ld_f32(tree + 4 /*Tree.minx*/) <= pp_ld_f32(_fp + 28 + 0 * 4u) && pp_ld_f32(_fp + 28 + 0 * 4u) < pp_ld_f32(tree + 8 /*Tree.maxx*/) && pp_ld_f32(tree + 12 /*Tree.minz*/) <= pp_ld_f32(_fp + 28 + 2 * 4u) && pp_ld_f32(_fp + 28 + 2 * 4u) < pp_ld_f32(tree + 16 /*Tree.maxz*/))
                    {
                        if (pp_ld_u8(tree + 3 /*Tree.flags*/) & 1)
                            {
                                z = pp_ld_f32(pp_ld_u32(0x80149770u) + pp_ld_u16(tree + 24 /*Tree.child2*/) * 28u + 16 /*Tree.maxz*/);
                                x = pp_ld_f32(pp_ld_u32(0x80149770u) + pp_ld_u16(tree + 24 /*Tree.child2*/) * 28u + 8 /*Tree.maxx*/);
                                if (z <= pp_ld_f32(_fp + 28 + 2 * 4u))
                                    {
                                        if (pp_ld_f32(_fp + 28 + 0 * 4u) < x)
                                            {
                                                idx = pp_ld_u16(tree + 20 /*Tree.count*/);
                                            }
                                        else
                                            {
                                                idx = pp_ld_u16(tree + 22 /*Tree.first*/);
                                            }
                                    }
                                else
                                    {
                                        if (pp_ld_f32(_fp + 28 + 0 * 4u) < x)
                                            {
                                                idx = pp_ld_u16(tree + 24 /*Tree.child2*/);
                                            }
                                        else
                                            {
                                                idx = pp_ld_u16(tree + 26 /*Tree.child3*/);
                                            }
                                    }
                            }
                        else
                            {
                                break;
                            }
                    }
                else
                    {
                        return;
                    }
            }
        for (i = 0; i < pp_ld_u16(tree + 20 /*Tree.count*/); i++)
            {
                obj = pp_ld_u32(pp_ld_u32(0x801497C0u) + (u32)(pp_ld_u16(tree + 22 /*Tree.first*/) + i) * 4u);
                if (obj != 0 && (pp_ld_u8(obj + 4 /*Object.flags*/) & 2) && (pp_ld_u8(obj + 4 /*Object.flags*/) & 8))
                    {
                        type = 0x80117530u + (u32)pp_ld_s16(obj + 16 /*Object.type*/) * 48u;
                        shape = pp_ld_s16(type + 16 /*ObjType.shape*/);
                        switch (shape)
                            {
                                case 0:
                                    case 1:
                                        case 2:
                                            a0 = _fp + 0;
                                a1 = obj + 68 /*Object.unk44*/;
                                a2 = obj + 84 /*Object.unk54*/;
                                break;
                                case 3:
                                    case 4:
                                        case 5:
                                            a0 = obj;
                                a1 = _fp + 0;
                                a2 = 0;
                                break;
                                default:
                                    continue;
                            }
                        if ((s32)pp_call_i(pp_ld_u32(0x80117518u + (u32)shape * 4u), "iiii", "indirect", 4, pp_ai(a0), pp_ai(a1), pp_ai(a2), pp_ai(0)))
                            {
                                pp_st_u8(obj + 4 /*Object.flags*/, (u8)(pp_ld_u8(obj + 4 /*Object.flags*/) | 4));
                                pp_st_s8(obj + 92 /*Object.player*/, (s8)pp_ld_s16(_fp + 0));
                                if (pp_ld_u32(type + 8 /*ObjType.onHit*/) != 0)
                                    {
                                        pp_call_v(pp_ld_u32(type + 8 /*ObjType.onHit*/), "i", "indirect", 1, pp_ai(obj));
                                    }
                            }
                    }
            }
    }
}

PPRet pp_thunk_race_car_object_hit_test(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_car_object_hit_test((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_car_object_hit_test = { "race_car_object_hit_test", 0x800BEAA0u, "i", 'v', 32, pp_thunk_race_car_object_hit_test, 'g' };
