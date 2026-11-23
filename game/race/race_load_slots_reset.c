/*
 * race_load_slots_reset — resets the resource slots on a change into a race or the front end.
 *
 * Takes the loader lock queue (a message the queue still holds is drained, then the token is put back), waits for the gfx task count to reach 0
 * (the wait would spin forever on the host, so it hands time on through race_load_spin_hook, which the boot host sets), clears the
 * scene, sprite, transform and primitive counters, the full-screen viewport, the scene root and scale, releases every resource slot that holds data and
 * is not active, numbers the language slot (one past the last slot with data), compacts the heap and initialises the language strings.
 *
 * ROM: 0x800A5BB8 (372 bytes)  race_load_slots_reset
 * Native: the counters are scene_node_count, ui_sprite_list.sprite_count, xform_count and prim_pool.count; the slots are res_slots[] (ResSlot), the
 * language slot lang.language, the word scene_misc_state.bbox_slot_count after the task records and the viewport record default_view. The lock queue is the loader lock of nat_queues.h.
 * The callees are direct calls.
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
#include "native/nat_queues.h"

#undef viewport_fullscreen_set
#undef hud_obj_pool_init

void race_load_slots_reset(void);
void viewport_fullscreen_set(void);
void hud_obj_pool_init(void);
void res_slot_release(s32 i);
void pp_heap_compact(Heap *hint);
void pp_lang_init(void);

extern void (*race_load_spin_hook)(void);

#define RESOURCE_SLOTS 64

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
    OSMesg msg;
    s32 i;

    if (osRecvMesg(nat_queue(NAT_Q_LOADER_LOCK), &msg, OS_MESG_NOBLOCK) == -1)
        osRecvMesg(nat_queue(NAT_Q_LOADER_LOCK), &msg, OS_MESG_BLOCK);
    osSendMesg(nat_queue(NAT_Q_LOADER_LOCK), NULL, OS_MESG_BLOCK);
    spin_gfx_count();
    scene_node_count = 0;
    scene_misc_state.bbox_slot_count = 0;
    ui_sprite_list.sprite_count = 0;
    xform_count = 0;
    prim_pool.count = 0;
    scene.root = -1;
    viewport_fullscreen_set();
    scene_scale.view_scale = 1.0f;
    viewport_lights_layout = 0;
    viewport_ptr = &default_view;
    hud_obj_pool_init();
    for (i = 0; i < RESOURCE_SLOTS; i++) {
        const ResSlot *slot = &res_slots[i];

        if (slot->p0C != 0 && slot->active == 0)
            res_slot_release(i);
    }
    lang.language = 0;
    for (i = 0; i < RESOURCE_SLOTS; i++)
        if (res_slots[i].p0C != 0)
            lang.language = (u8)(i + 1);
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
