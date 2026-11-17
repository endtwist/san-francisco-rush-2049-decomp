/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_part_slots_init
 *   ROM addr : 0x800AC8D4   size: 232 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800AC8D4.c (byte-matched; lock src/blob/func_800AC8D4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/car_part_slots_init.c (see docs/058). */
#include "pp_rt.h"

void pp_car_part_slots_init(s16 idx);

/* car_part_slots_init @ 0x800AC8D4: mechanically ported by port.py */
void pp_car_part_slots_init(s16 idx)
{
    {
        u32 car;
        u32 r;
        if (pp_ld_u32(0x801174B4u) & 8)
            {
                return;
            }
        car = 0x80152818u + (u32)idx * 952u;
        r = 0x80139320u + (u32)idx * 64u;
        pp_st_u32(car + 300 /*.slot*/ + 0 * 24u + 16 /*.func*/, 0x8008BD9Cu);
        pp_st_s16(car + 300 /*.slot*/ + 0 * 24u + 0 /*.state*/, -1);
        pp_st_s16(car + 300 /*.slot*/ + 0 * 24u + 4 /*.owner*/, idx);
        pp_st_s16(car + 300 /*.slot*/ + 0 * 24u + 2 /*.id*/, (s16)pp_ld_s32(r + 44 /*.id*/ + 0 * 4u));
        pp_st_u32(car + 300 /*.slot*/ + 1 * 24u + 16 /*.func*/, 0x8008BC94u);
        pp_st_s16(car + 300 /*.slot*/ + 1 * 24u + 0 /*.state*/, -1);
        pp_st_s16(car + 300 /*.slot*/ + 1 * 24u + 4 /*.owner*/, idx);
        pp_st_s16(car + 300 /*.slot*/ + 1 * 24u + 2 /*.id*/, (s16)pp_ld_s32(r + 44 /*.id*/ + 1 * 4u));
        pp_st_u32(car + 300 /*.slot*/ + 2 * 24u + 16 /*.func*/, 0x8008BB8Cu);
        pp_st_s16(car + 300 /*.slot*/ + 2 * 24u + 0 /*.state*/, -1);
        pp_st_s16(car + 300 /*.slot*/ + 2 * 24u + 4 /*.owner*/, idx);
        pp_st_s16(car + 300 /*.slot*/ + 2 * 24u + 2 /*.id*/, (s16)pp_ld_s32(r + 44 /*.id*/ + 2 * 4u));
        pp_st_u32(car + 300 /*.slot*/ + 3 * 24u + 16 /*.func*/, 0x8008BA84u);
        pp_st_s16(car + 300 /*.slot*/ + 3 * 24u + 0 /*.state*/, -1);
        pp_st_s16(car + 300 /*.slot*/ + 3 * 24u + 4 /*.owner*/, idx);
        pp_st_s16(car + 300 /*.slot*/ + 3 * 24u + 2 /*.id*/, (s16)pp_ld_s32(r + 44 /*.id*/ + 3 * 4u));
        pp_st_u32(car + 300 /*.slot*/ + 4 * 24u + 16 /*.func*/, 0x8008B964u);
        pp_st_s16(car + 300 /*.slot*/ + 4 * 24u + 0 /*.state*/, -1);
        pp_st_s16(car + 300 /*.slot*/ + 4 * 24u + 4 /*.owner*/, idx);
        pp_st_s16(car + 300 /*.slot*/ + 4 * 24u + 2 /*.id*/, (s16)pp_ld_s32(r + 44 /*.id*/ + 4 * 4u));
    }
}

PPRet pp_thunk_car_part_slots_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_part_slots_init((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_part_slots_init = { "car_part_slots_init", 0x800AC8D4u, "i", 'v', 32, pp_thunk_car_part_slots_init, 'g' };
