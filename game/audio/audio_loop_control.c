/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_loop_control
 *   ROM addr : 0x800962D4   size: 184 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/codex_counter_guard_a30/group.c (byte-matched; lock src/blob/groups/codex_counter_guard_a30/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/audio_loop_control.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80095F8C(u32 arg0);
static u32 pp_func_80095EF4(u32 heap, u32 addr, s32 tag);
void pp_audio_loop_control(u32 address, s32 decrement);

static /* func_80095F8C @ 0x80095F8C: mechanically ported by port.py */
u32 pp_func_80095F8C(u32 arg0)
{
    {
        s32 var_v0;
        s32 var_v1;
        var_v0 = pp_ld_s32(0x801527C8u);
        var_v1 = 0;
        if (var_v0 != 0)
            {
                do
                    {
                        if (arg0 >= pp_ld_u32((u32)var_v0 + 8 * 1u) && arg0 < pp_ld_u32((u32)var_v0 + 16 * 1u))
                            {
                                var_v1 = var_v0;
                            }
                        var_v0 = pp_ld_s32((u32)var_v0 + 4 * 1u);
                    }
                while (var_v0 != 0);
            }
        return (u32)var_v1;
    }
}

static /* func_80095EF4 @ 0x80095EF4: mechanically ported by port.py */
u32 pp_func_80095EF4(u32 heap, u32 addr, s32 tag)
{
    {
        u32 p;
        u32 b;
        p = heap + 24 /*Heap.pool*/;
        while (1)
            {
                if (p == 0 || pp_ld_u32(p + 4 /*Pool.base*/) == 0)
                    break;
                if (addr >= pp_ld_u32(p + 4 /*Pool.base*/) && addr < pp_ld_u32(p + 4 /*Pool.base*/) + (u32)pp_ld_s32(p + 0 /*Pool.count*/) * 4u)
                    {
                        addr = pp_ld_u32(addr);
                        break;
                    }
                p = pp_ld_u32(p + 8 /*Pool.next*/);
            }
        b = pp_ld_u32(heap + 8 /*Heap.blocks*/);
        while (b != 0)
            {
                if (tag != pp_ld_s8(b + 21 /*Block.tag*/) || addr < b || (pp_ld_u32(b + 4 /*Block.next*/) != 0 && addr >= pp_ld_u32(b + 4 /*Block.next*/)))
                    {
                        b = pp_ld_u32(b + 4 /*Block.next*/);
                    }
                else
                    break;
            }
        return b;
    }
}

/* audio_loop_control @ 0x800962D4: mechanically ported by port.py */
void pp_audio_loop_control(u32 address, s32 decrement)
{
    {
        u32 owner;
        u32 block;
        s32 count;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        owner = pp_func_80095F8C(address);
        block = pp_func_80095EF4(owner, address, 0);
        if (pp_ld_u32(block + 16 * 1u) != 0)
            {
                (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
                return;
            }
        if (decrement)
            {
                count = pp_ld_u8(block + 22 * 1u);
                if (count > 0)
                    pp_st_u8(block + 22 * 1u, (u8)(count - 1));
            }
        else
            {
                count = pp_ld_u8(block + 22 * 1u);
                if (count < 255)
                    pp_st_u8(block + 22 * 1u, (u8)(count + 1));
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_audio_loop_control(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_loop_control(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_audio_loop_control = { "audio_loop_control", 0x800962D4u, "ii", 'v', 32, pp_thunk_audio_loop_control, 'g' };
