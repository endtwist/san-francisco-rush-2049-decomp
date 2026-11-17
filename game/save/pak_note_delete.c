/*
 * pak_note_delete — deletes a note's file from the pak and drops the node.
 *
 * Under the pak lock, calls osPfsDeleteFile for the file named by the
 * note's object (port +16, file index +17). A failure is mapped with
 * pak_err_map into record +116 and reported through the error callback at
 * 0x80144008 with the port in 0x8011EAE8; the delete is retried while the
 * callback asks for it, and abandoned if the node has left the port's
 * list. On success the free-block count is refreshed (osPfsFreeBlocks),
 * the object's completion callback (+8) runs, the file's size word is
 * cleared, the image (+72) is freed under the 0x80152770 lock, and the
 * node moves from the port's list to the free list at 0x801460E0.
 *
 * ROM: 0x800A2680 (784 bytes)
 */
#include "pp_rt.h"

void pp_pak_note_delete(u32 node);

void pp_pak_note_delete(u32 node)
{
    PP_FRAME(_fp, 16);
    {
        u32 req;
        u32 file;
        u32 ctl;
        u32 cur;
        u32 port;
        u32 buf;
        u32 done;
        if (pp_ld_s8(0x8011194Cu) == 0)
            {
                pp_st_s8(0x8011194Cu, 1);
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x801497D0u), pp_ai(0x801527E4u), pp_ai(1));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497D0u), pp_ai(0), pp_ai(0));
            }
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801497D0u), pp_ai(_fp + 0), pp_ai(1));
        req = pp_ld_u32(node);
        port = pp_ld_u8(req + 16 * 1u);
        file = 0x80144030u + port * 772 * 1u + (u32)(pp_ld_u8(req + 17 * 1u) * 40) * 1u + 140 * 1u;
        ctl = 0x80144030u + port * 772 * 1u;
        for (; ; )
            {
                s32 result = (s32)pp_call_i(0x8000A700u, "iiiii", "osPfsDeleteFile", 5, pp_ai(ctl + 12 * 1u), pp_ai(pp_ld_u16(file + 8 * 1u)), pp_ai(pp_ld_u32(file + 4 * 1u)), pp_ai(file + 14 * 1u), pp_ai(file + 10 * 1u));
                if (result == 0)
                    {
                        break;
                    }
                pp_st_s32(ctl + 116 * 1u, (s32)pp_call_i(0x800A1E94u, "i", "pak_err_map", 1, pp_ai((u32)result)));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497D0u), pp_ai(0), pp_ai(0));
                pp_st_s8(0x8011EAE8u, (s8)port);
                pp_call_v(pp_ld_u32(0x80144008u), "iiiiiii", "indirect", 7, pp_ai((u32)(s32)port), pp_ai((u32)pp_ld_s32(ctl + 116 * 1u)), pp_ai(0), pp_ai(0), pp_ai(_fp + 8), pp_ai(_fp + 12), pp_ai(0x8008A6A4u));
                pp_st_s8(0x8011EAE8u, -1);
                cur = pp_ld_u32(0x80144D60u + port * 16 * 1u + 8 * 1u);
                while (cur != 0)
                    {
                        if (node == cur)
                            {
                                break;
                            }
                        cur = pp_ld_u32(pp_ld_u32(cur));
                    }
                if (cur == 0)
                    {
                        return;
                    }
                if (pp_ld_s8(0x8011194Cu) == 0)
                    {
                        pp_st_s8(0x8011194Cu, 1);
                        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x801497D0u), pp_ai(0x801527E4u), pp_ai(1));
                        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497D0u), pp_ai(0), pp_ai(0));
                    }
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801497D0u), pp_ai(_fp + 4), pp_ai(1));
                if (pp_ld_s8(_fp + 8) == 0)
                    {
                        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497D0u), pp_ai(0), pp_ai(0));
                        return;
                    }
            }
        (s32)pp_call_i(0x8000B240u, "ii", "osPfsFreeBlocks", 2, pp_ai(ctl + 12 * 1u), pp_ai(ctl + 120 * 1u));
        done = pp_ld_u32(req + 8 * 1u);
        if (done != 0)
            {
                pp_call_v(done, "i", "indirect", 1, pp_ai(node));
            }
        pp_st_u32(file, 0);
        buf = pp_ld_u32(req + 72 * 1u);
        if (buf != 0)
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
                pp_call_v(0x80095FD8u, "ii", "heap_free", 2, pp_ai(buf), pp_ai(0));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
                pp_st_u32(req + 72 * 1u, 0);
            }
        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80144D60u + (u32)(pp_ld_u8(pp_ld_u32(node) + 16 * 1u) * 16) * 1u), pp_ai(node));
        pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x801460E0u), pp_ai(node), pp_ai(pp_ld_u32(0x801460E0u + 8 * 1u)));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497D0u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_pak_note_delete(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_note_delete(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_delete = { "pak_note_delete", 0x800A2680u, "i", 'v', 32, pp_thunk_pak_note_delete, 'g' };
