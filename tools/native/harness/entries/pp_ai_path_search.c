/*
 * ai_path_search -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The original's third argument is the address of the car's navigation fields (the CarData record's nav_along, 0x314 bytes into the record:
 * ai_drive passes car data + 0x314); the native function takes the CarData record and reaches the same fields by name. The entry gives it the
 * record that holds the navigation fields at that address.
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "dc_road.h"

void pp_ai_path_search(s32 flag, Car *car, CarData *nav);

/* the N64 offset of CarData.nav_along, from the layout tables */
static u32 dc_nav_off(void)
{
    const LayoutStruct *st = &layout_structs[SID_CarData];
    for (u32 i = 0; i < st->nmem; i++)
        if (!strcmp(layout_members[st->first + i].name, "nav_along")) return layout_members[st->first + i].n64_off;
    pp_fault("dc entry ai_path_search: CarData has no nav_along", 0);
    return 0;
}

static PPRet dc_thunk_pp_ai_path_search(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    dc_begin();
    dc_road_tables_load();
    pp_ai_path_search((s32)a[0].v.i, (Car *)dc_arg_struct(SID_Car, a[1].v.i),
                      (CarData *)dc_arg_struct(SID_CarData, a[2].v.i ? a[2].v.i - dc_nav_off() : 0));
    dc_end();
    return r;
}
const PPPortInfo dc_info_pp_ai_path_search = { "ai_path_search", 0x800E451Cu, "iii", 'v', 32, dc_thunk_pp_ai_path_search, 'g' };
