/*
 * view_scene_nodes_create — creates one scene node per view.
 *
 * When the byte 0x8013F1D8 is positive, or the track selector 0x8014978C is
 * between 7 and 11, it only runs player_xform_table_clear. Otherwise, for each
 * view (count in the s16 0x80151AD0) it allocates a transform (xform_alloc),
 * stores it in the table at 0x80124FD0 and creates a scene node from the name
 * string at 0x8012120C (res_record_find_by_name) with the view's bit in the mask.
 *
 * ROM: 0x800BB69C (344 bytes)
 */
#include "pp_rt.h"

void pp_view_scene_nodes_create(void);

/* view_scene_nodes_create @ 0x800BB69C */
void pp_view_scene_nodes_create(void)
{
    {
        s32 i;
        u32 dst;
        s32 handle;
        s32 val;
        if (pp_ld_s8(0x8013F1D8u) > 0)
            {
                pp_call_v(0x800B90F8u, "", "player_xform_table_clear", 0);
                return;
            }
        if (pp_ld_s8(0x8014978Cu) == 7 || pp_ld_s8(0x8014978Cu) == 8 || pp_ld_s8(0x8014978Cu) == 9 || pp_ld_s8(0x8014978Cu) == 10 || pp_ld_s8(0x8014978Cu) == 11 || pp_ld_s8(0x8014978Cu) == 12 || pp_ld_s8(0x8014978Cu) == 13 || pp_ld_s8(0x8014978Cu) == 17 || pp_ld_s8(0x8014978Cu) == 18)
            {
                pp_call_v(0x800B90F8u, "", "player_xform_table_clear", 0);
                return;
            }
        dst = 0x80124FD0u;
        for (i = 0; i < (s16)pp_ld_u16(0x80151AD0u); i++)
            {
                handle = (s32)pp_call_i(0x80092E2Cu, "iiii", "res_record_find_by_name", 4, pp_ai(0x8012120Cu), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                val = (s32)pp_call_i(0x800A7D6Cu, "", "xform_alloc", 0);
                pp_st_s32(dst, val);
                (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai((u32)handle), pp_ai((u32)val), pp_ai((u32)-1), pp_ai((u32)(((s16)(1 << (i & 31)) << 8) ^ 3840)));
                ({ u32 _o = dst; dst += 4u; _o; });
            }
    }
}

PPRet pp_thunk_view_scene_nodes_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_scene_nodes_create();
    return r;
}
const PPPortInfo pp_info_view_scene_nodes_create = { "view_scene_nodes_create", 0x800BB69Cu, "", 'v', 32, pp_thunk_view_scene_nodes_create, 'g' };
