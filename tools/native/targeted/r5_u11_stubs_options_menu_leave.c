/* r5_u11_stubs_options_menu_leave.c -- link stubs of options_menu_leave for the harness (diffcheck --extra): the callees of the function that carry a lot of state of
 * their own (the UI boxes, the blit pool, the scene tree) are `dc-inline` for it (dc_headers.tsv): the native code calls them directly, and here a direct call goes through the
 * registry, where the harness answers it from the recorded log (return value and changed words). The reference runs the real callee ports when it records a case, so the
 * recorded words are what they really did; each callee has its own diffcheck. */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_ui_boxes_release_all(s32 arg0)
{
    pp_call_v(0x800B45BCu, "i", "ui_boxes_release_all", 1, pp_ai((u32)arg0));
}

void RemoveBlit(Blit *blit)
{
    pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(nat_map_n64(blit)));
}

void pp_view_frame_quads_free(void)
{
    pp_call_v(0x800B557Cu, "", "view_frame_quads_free", 0);
}

void scene_node_free(s16 index, s32 free_children, s32 free_siblings)
{
    pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)(s32)index), pp_ai((u32)free_children), pp_ai((u32)free_siblings));
}
