/*
 * race_load_slots_reset — resets the resource slots on a change into a race or the front end.
 *
 * Takes the lock queue 0x80035440 (a message the queue still holds is drained, then the token is put back), waits for the gfx task count to reach 0
 * (the wait would spin forever on the host, so it hands time on through race_load_spin_hook, which the boot host sets), clears the
 * scene, sprite, transform and primitive counters, the full-screen viewport, the scene root and scale, releases every resource slot that holds data and
 * is not active, numbers the language slot (one past the last slot with data), compacts the heap and initialises the language strings.
 *
 * ROM: 0x800A5BB8 (372 bytes)  race_load_slots_reset
 * Native: the counters are scene_node_count, ui_801613AC.sprite_count, xform_count and prim_pool.count; the slots are arr_80156D38[] (ResSlot), the
 * language slot lang.unk_0_0, the fourth task record's link word unk_80156CBC.unk_24 and the viewport record default_view. The lock queue is an OS object and
 * stays an address; the message the receive stores is a word of the original's frame. The callees are direct calls.
 *
 * dc-direct: 0x800A5A40=camera/viewport_fullscreen_set.c, 0x800A5488=hud/hud_obj_pool_init.c, 0x80096130=race/res_slot_release.c,
 * 0x800A51E0=memory/heap_compact.c, 0x800A5158=frontend/lang_init.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"

#undef viewport_fullscreen_set
#undef hud_obj_pool_init
#undef res_slot_release

void race_load_slots_reset(void);
void viewport_fullscreen_set(void);
void hud_obj_pool_init(void);
void res_slot_release(s32 i);
void pp_heap_compact(Heap *hint);
void pp_lang_init(void);

extern void (*race_load_spin_hook)(void);

#define RESOURCE_SLOTS 64
#define LOCK_QUEUE 0x80035440u          /* OS message queue the load takes */

static void spin_gfx_count(void)
{
    while (taskcount != 0) {
        if (!race_load_spin_hook)
            pp_fault("race_load: gfx task count != 0 and no host spin hook (only the threaded boot can wait here)", 0x800A5BB8u);
        race_load_spin_hook();
    }
}

/* 0x800A5BB8 */
void race_load_slots_reset(void)
{
    u32 msg = nat_map_n64(NAT_FRAME_SLOT(0x40, 0x34));   /* the received message: a word of the original's frame */
    s32 i;

    if (rom_osRecvMesg(LOCK_QUEUE, msg, 0) == -1)
        rom_osRecvMesg(LOCK_QUEUE, msg, 1);
    rom_osSendMesg(LOCK_QUEUE, 0, 1);
    spin_gfx_count();
    scene_node_count = 0;
    unk_80156CBC.unk_24 = 0;
    ui_801613AC.sprite_count = 0;
    xform_count = 0;
    prim_pool.count = 0;
    scene.root = -1;
    viewport_fullscreen_set();
    scene_801613B8.view_scale = 1.0f;
    unk_80140618 = 0;
    viewport_ptr = &default_view;
    hud_obj_pool_init();
    for (i = 0; i < RESOURCE_SLOTS; i++) {
        const ResSlot *slot = &arr_80156D38[i];

        if (slot->p0C != 0 && slot->active == 0)
            res_slot_release(i);
    }
    lang.unk_0_0 = 0;
    for (i = 0; i < RESOURCE_SLOTS; i++)
        if (arr_80156D38[i].p0C != 0)
            lang.unk_0_0 = (u8)(i + 1);
    pp_heap_compact(NULL);
    pp_lang_init();
}

PPRet pp_thunk_race_load_slots_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    race_load_slots_reset();
    return r;
}
const PPPortInfo pp_info_race_load_slots_reset = { "race_load_slots_reset", 0x800A5BB8u, "", 'v', 32, pp_thunk_race_load_slots_reset, 'h' };
