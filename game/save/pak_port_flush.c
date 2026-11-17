/*
 * pak_port_flush — writes back every modified note of a port.
 *
 * Clears the port's result byte (record +8) and returns 1 at once if the
 * modified byte (+11) is clear. Otherwise, under the pak lock with the
 * busy byte (+7) set, calls pak_note_flush(node, mode) for each handle on
 * the port's list whose note has an image and a modified file entry,
 * stopping at the first failure; each success sets the result byte.
 * Returns 1 when the whole list was processed, 0 if a flush failed.
 *
 * ROM: 0x800A21A4 (468 bytes)
 */
#include "pp_rt.h"

s32 pp_pak_port_flush(s32 index, s32 mode);

s32 pp_pak_port_flush(s32 index, s32 mode)
{
    PP_FRAME(_fp, 8);
    {
        u32 channel = 0x80144030u + (u32)index * 772u;
        u32 node;
        u32 next;
        u32 file;
        pp_st_s8(channel + 8 /*C96Channel.result*/, 0);
        if (!pp_ld_s8(channel + 11 /*C96Channel.modified*/))
            return 1;
        if (!pp_ld_s8(0x8011194Cu))
            {
                pp_st_s8(0x8011194Cu, 1);
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x801497D0u), pp_ai(0x801527E4u), pp_ai(1));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497D0u), pp_ai(0), pp_ai(0));
            }
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801497D0u), pp_ai(_fp + 0), pp_ai(1));
        pp_st_s8(channel + 7 /*C96Channel.busy*/, 1);
        node = pp_ld_u32(0x80144D68u + (u32)index * 16u + 0 /*C96List.head*/);
        while (node)
            {
                file = pp_ld_u32(node + 0 /*C96Handle.file*/);
                next = pp_ld_u32(file + 0 /*C96File.next*/);
                if (pp_ld_u32(file + 72 /*C96File.data*/) && pp_ld_s8(channel + 132 /*C96Channel.slots*/ + pp_ld_u8(file + 17 /*C96File.slot*/) * 40u + 1 /*C96Slot.modified*/))
                    {
                        if (!(s32)pp_call_i(0x800A1F18u, "ii", "pak_note_flush", 2, pp_ai(node), pp_ai((u32)mode)))
                            break;
                        pp_st_s8(channel + 8 /*C96Channel.result*/, 1);
                    }
                node = next;
            }
        pp_st_s8(channel + 7 /*C96Channel.busy*/, 0);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497D0u), pp_ai(0), pp_ai(0));
        return node == 0;
    }
}

PPRet pp_thunk_pak_port_flush(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_pak_port_flush((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_port_flush = { "pak_port_flush", 0x800A21A4u, "ii", 'i', 32, pp_thunk_pak_port_flush, 'g' };
