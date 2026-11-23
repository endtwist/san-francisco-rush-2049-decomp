/*
 * car_path_point_from_section — looks up a car's path point from its section.
 *
 * Sets the s16 at +826 of the car record (0x80152818 + 952 * car) from the
 * table at 0x80151D18, indexed by the car's s16 at +828 plus the section
 * (s16 at 0x8014AA32 in its 2056-byte state record) times 40 entries.
 *
 * Native: the car record is game_car[index] (CarData), its section is cars[index].last_cp and the table is the run of nine
 * s16 words of checkpoints[section] from first_point_24_ (checked contiguous below). The two s16 at +826 and +828 are the low
 * half of nav_point (+824, s32) and the high half of route (+828, s32): the model holds them as the words they sit in, so
 * they are read and written with explicit shifts (PUNNING).
 *
 * ROM: 0x800C4078 (112 bytes)
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

/* the nine s16 path-point words of a checkpoint record are consecutive */
_Static_assert(offsetof(Checkpoint, first_point_alt) == offsetof(Checkpoint, first_point_24_) + 2 &&
               offsetof(Checkpoint, second_point) == offsetof(Checkpoint, first_point_24_) + 8 &&
               offsetof(Checkpoint, second_point_rest) == offsetof(Checkpoint, first_point_24_) + 10,
               "Checkpoint path points are not nine consecutive s16");

void car_path_point_from_section(s16 index);

/* car_path_point_from_section @ 0x800C4078 */
void car_path_point_from_section(s16 index)
{
    CarData *gc = &game_car[NAT_IDX(index, 6)];
    s16 *points = &checkpoints[NAT_IDX(cars[NAT_IDX(index, 6)].last_cp, 10)].first_point_24_;
    s16 slot = (s16)(gc->route >> 16);                          /* s16 at +828: the high half of route */
    s16 point = points[NAT_IDX(slot, 9)];

    gc->nav_point = (s32)(((u32)gc->nav_point & 0xFFFF0000u) | (u16)point);   /* s16 at +826: the low half of nav_point */
}

PPRet pp_thunk_car_path_point_from_section(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_path_point_from_section((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_path_point_from_section = { "car_path_point_from_section", 0x800C4078u, "i", 'v', 32, pp_thunk_car_path_point_from_section, 'g' };
