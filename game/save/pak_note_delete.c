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
#include "rom_calls.h"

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
                rom_osCreateMesgQueue(0x801497D0u, 0x801527E4u, 1);
                rom_osSendMesg(0x801497D0u, 0, 0);
            }
        rom_osRecvMesg(0x801497D0u, _fp + 0, 1);
        req = pp_ld_u32(node);
        port = pp_ld_u8(req + 16 * 1u);
        file = 0x80144030u + port * 772 * 1u + (u32)(pp_ld_u8(req + 17 * 1u) * 40) * 1u + 140 * 1u;
        ctl = 0x80144030u + port * 772 * 1u;
        for (; ; )
            {
                s32 result = osPfsDeleteFile(ctl + 12 * 1u, pp_ld_u16(file + 8 * 1u), pp_ld_u32(file + 4 * 1u), file + 14 * 1u, file + 10 * 1u);
                if (result == 0)
                    {
                        break;
                    }
                pp_st_s32(ctl + 116 * 1u, pak_err_map(result));
                rom_osSendMesg(0x801497D0u, 0, 0);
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
                        rom_osCreateMesgQueue(0x801497D0u, 0x801527E4u, 1);
                        rom_osSendMesg(0x801497D0u, 0, 0);
                    }
                rom_osRecvMesg(0x801497D0u, _fp + 4, 1);
                if (pp_ld_s8(_fp + 8) == 0)
                    {
                        rom_osSendMesg(0x801497D0u, 0, 0);
                        return;
                    }
            }
        osPfsFreeBlocks(ctl + 12 * 1u, ctl + 120 * 1u);
        done = pp_ld_u32(req + 8 * 1u);
        if (done != 0)
            {
                pp_call_v(done, "i", "indirect", 1, pp_ai(node));
            }
        pp_st_u32(file, 0);
        buf = pp_ld_u32(req + 72 * 1u);
        if (buf != 0)
            {
                rom_osRecvMesg(0x80152770u, 0, 1);
                heap_free(buf, 0);
                rom_osSendMesg(0x80152770u, 0, 0);
                pp_st_u32(req + 72 * 1u, 0);
            }
        list_remove(0x80144D60u + (u32)(pp_ld_u8(pp_ld_u32(node) + 16 * 1u) * 16) * 1u, node);
        list_insert_before(0x801460E0u, node, pp_ld_u32(0x801460E0u + 8 * 1u));
        rom_osSendMesg(0x801497D0u, 0, 0);
    }
}

PPRet pp_thunk_pak_note_delete(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_note_delete(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_delete = { "pak_note_delete", 0x800A2680u, "i", 'v', 32, pp_thunk_pak_note_delete, 'g' };
