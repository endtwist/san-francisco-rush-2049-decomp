/*
 * camera_scene_trigger_update — object callback that triggers a camera scene from the road.
 *
 * When a car's wheel polygon carries the camera scene id, sets the scene's
 * trigger bit.
 *
 * ROM: 0x8010C2E4 (356 bytes)
 *
 * Native: cam is the scene camera's AnimObj (control record, scene: camera_native.h), the player a pointer to the halfword with the car
 * index (the caller's frame slot: the thunk reads it), the car cars[idx], its wheel polygons CollPoly records of the road's table. The
 * callback arguments arg2 and arg3 are unused.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "camera_native.h"

s32 camera_scene_trigger_update(AnimObj *cam, s16 player, s32 arg2, s32 arg3)
{
    s32 idx = player;
    const Car *car = &cars[nat_idx(idx, 6)];
    AnimScene *sc;
    s32 id;
    u16 f0, f1, f2, f3;

    (void)arg2;
    (void)arg3;
    if (car->enabled != 0 || car->respawn >= 0)
        return 0;
    sc = cam->ctl->scene;
    id = (s32)((u32)(s32)sc->id << 11);
    f0 = coll_poly_at(car->wheelPoly[0])->cnt;
    f1 = coll_poly_at(car->wheelPoly[1])->cnt;
    f2 = coll_poly_at(car->wheelPoly[2])->cnt;
    f3 = coll_poly_at(car->wheelPoly[3])->cnt;
    if (((f0 & 32) && (f0 & 63488) == id) || ((f1 & 32) && (f1 & 63488) == id) || ((f2 & 32) && (f2 & 63488) == id) || ((f3 & 32) && (f3 & 63488) == id)) {
        if (((u32)sc->flags >> 24) == 0 || (sc->flags & 16384))
            sc->flags = (s32)((u32)sc->flags | 512);
        sc->flags = (s32)((u32)sc->flags | (u32)(1 << ((idx + 24) & 31)));
    } else {
        sc->flags = (s32)((u32)sc->flags & (u32)~(1 << ((idx + 24) & 31)));
    }
    return 0;
}
