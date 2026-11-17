/*
 * ui_boxes_release_all — releases the blits of all UI box records (the name does
 * not match).
 *
 * Walks the 16 records of 32 bytes at 0x80116DE4 (the table ends at
 * 0x80116FE4). A record whose flag byte (+0) is set is released when `arg0` is
 * nonzero or its byte +1 is zero: its five blit handles (words at +12 to +28)
 * are removed with RemoveBlit and zeroed, and the flag byte is cleared.
 *
 * ROM: 0x800B45BC (176 bytes)
 */
#include "pp_rt.h"

void pp_ui_boxes_release_all(s32 arg0);

void pp_ui_boxes_release_all(s32 arg0)
{
    {
        u32 entry;
        u32 handle;
        s32 i;
        s32 h;
        do
            {
                entry = 0x80116DE4u;
                do
                    {
                        if (pp_ld_s8(entry + 0 * 1u) != 0 && ((i = 0, arg0 != 0) || pp_ld_s8(entry + 1 * 1u) == 0))
                            {
                                handle = entry;
                                do
                                    {
                                        h = pp_ld_s32(handle + 12 * 1u);
                                        if (h != 0)
                                            {
                                                pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai((u32)h));
                                                pp_st_s32(handle + 12 * 1u, 0);
                                            }
                                        i = i + 4;
                                        handle += 4 * 1u;
                                    }
                                while (i != 20);
                                pp_st_s8(entry + 0 * 1u, 0);
                            }
                        entry += 32 * 1u;
                    }
                while (entry != 0x80116FE4u);
            }
        while (0);
    }
}

PPRet pp_thunk_ui_boxes_release_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_boxes_release_all((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ui_boxes_release_all = { "ui_boxes_release_all", 0x800B45BCu, "i", 'v', 32, pp_thunk_ui_boxes_release_all, 'g' };
