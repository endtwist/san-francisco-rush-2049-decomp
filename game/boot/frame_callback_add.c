/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : frame_callback_add
 *   ROM addr : 0x800B7438   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_func_800B7438/group.c (byte-matched; lock src/blob/groups/codex_func_800B7438/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/boot/frame_callback_add.c (see docs/058). */
#include "pp_rt.h"

static void pp_frame_callbacks_init(void);
void pp_frame_callback_add(s32 arg0);

static /* frame_callbacks_init @ 0x800B73E4: mechanically ported by port.py */
void pp_frame_callbacks_init(void)
{
    {
        s32 i;
        if (pp_ld_s8(0x801147C4u) == 0)
            {
                pp_st_s8(0x801147C4u, 1);
                for (i = 0; i < 10; i++)
                    pp_st_s32(0x801551E8u + (u32)i * 4u, 0);
            }
    }
}

/* frame_callback_add @ 0x800B7438: mechanically ported by port.py */
void pp_frame_callback_add(s32 arg0)
{
    {
        u32 p;
        if (pp_ld_s8(0x801147C4u) == 0)
            {
                pp_frame_callbacks_init();
            }
        for (p = 0x801551E8u; ; )
            {
                if (pp_ld_s32(p) == 0)
                    {
                        pp_st_s32(p, arg0);
                        break;
                    }
                ({ u32 _o = p; p += 4u; _o; });
                if (p == 0x80155210u)
                    break;
            }
    }
}

PPRet pp_thunk_frame_callback_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_frame_callback_add((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_frame_callback_add = { "frame_callback_add", 0x800B7438u, "i", 'v', 32, pp_thunk_frame_callback_add, 'g' };
