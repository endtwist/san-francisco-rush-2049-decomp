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
 * Native: the node is a PakNoteHandle, its object a PakNote (done +8, image handle +72 = `enabled`), the port a PakState (status, free_bytes,
 * file_size / file_game / file_company of the entry), the lists PakNote lists. The retry byte the error callback writes lives in the cell of the
 * unconverted frame (16 bytes, words 0 and 4 the lock message slots, word 8 the callback's retry byte, word 12 its abort byte). The registry
 * callees (lock queue, osPfsDeleteFile, osPfsFreeBlocks, pak_err_map, heap_free, list_remove, list_insert_before) take N64 addresses.
 *
 * ROM: 0x800A2680 (784 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
s32 pp_pak_err_map(s32 error);
#undef pak_note_delete      /* rom_calls.h: the registry call macro of this function */

extern void pak_error_box(u32 box, s32 mode, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6);   /* frontend/pak_error_box.c: the only target of pak_80144008.error_callback (nat_dispatch.h NAT_PAK_ERROR_TARGETS) */
extern void pp_ghost_entries_drop(u32 identifier);   /* save/ghost_entries_drop.c: the only target of PakNote.func (nat_dispatch.h NAT_PAK_NOTE_TARGETS) */

void pak_note_delete(PakNoteHandle *node);

#define PAK_QUEUE 0x801497D0u
#define PAK_QUEUE_BUF 0x801527E4u

static void delete_lock_take(u32 *msg_cell)
{
    if (siq_created == 0) {
        siq_created = 1;
        rom_osCreateMesgQueue(PAK_QUEUE, PAK_QUEUE_BUF, 1);
        rom_osSendMesg(PAK_QUEUE, 0, 0);
    }
    rom_osRecvMesg(PAK_QUEUE, nat_map_n64(msg_cell), 1);
}

void pak_note_delete(PakNoteHandle *node)
{
    PakNote *req;
    PakState *ctl;
    u32 *retry = NAT_FRAME_SLOT(16, 8);
    s32 port;
    s32 file;
    PakNoteHandle *cur;
    u32 buf;

    delete_lock_take(NAT_FRAME_SLOT(16, 0));
    req = node->note;
    port = req->port;
    file = req->file;
    ctl = &NAT_AT(paks, port);
    for (;;) {
        s32 result = osPfsDeleteFile(nat_map_n64(ctl) + 12u, NAT_AT(ctl->file_company, file), NAT_AT(ctl->file_game, file),
                                     nat_map_n64(ctl) + 140u + (u32)file * 40u + 14u, nat_map_n64(ctl) + 140u + (u32)file * 40u + 10u);

        if (result == 0) {
            break;
        }
        ctl->status = (u32)pp_pak_err_map(result);
        rom_osSendMesg(PAK_QUEUE, 0, 0);
        pak.error_port = (s8)port;
        NAT_CALL(pp_call_v(pak_80144008.error_callback, "iiiiiii", "indirect", 7, pp_ai((u32)port), pp_ai(ctl->status), pp_ai(0), pp_ai(0),
                           pp_ai(nat_map_n64(retry)), pp_ai(nat_map_n64(retry) + 4u), pp_ai(0x8008A6A4u)),
                 pak_error_box((u32)port, (s32)ctl->status, 0, 0, nat_map_n64(retry), nat_map_n64(retry) + 4u, 0x8008A6A4u));
        pak.error_port = -1;
        for (cur = NAT_AT(pak_note_lists, port).head; cur != NULL; cur = cur->note->next) {
            if (node == cur) {
                break;
            }
        }
        if (cur == NULL) {
            return;
        }
        delete_lock_take(NAT_FRAME_SLOT(16, 4));
        if ((s8)(*retry >> 24) == 0) {
            rom_osSendMesg(PAK_QUEUE, 0, 0);
            return;
        }
    }
    osPfsFreeBlocks(nat_map_n64(ctl) + 12u, nat_map_n64(ctl) + 120u);
    if (req->func != 0) {
        NAT_CALL(pp_call_v(req->func, "i", "indirect", 1, pp_ai(nat_map_n64(node))), pp_ghost_entries_drop(nat_map_n64(node)));
    }
    NAT_AT(ctl->file_size, file) = 0;
    buf = (u32)req->enabled;
    if (buf != 0) {
        rom_osRecvMesg(0x80152770u, 0, 1);
        heap_free(buf, 0);
        rom_osSendMesg(0x80152770u, 0, 0);
        req->enabled = 0;
    }
    list_remove(nat_map_n64(&NAT_AT(pak_note_lists, node->note->port)), nat_map_n64(node));
    list_insert_before(nat_map_n64(&pak_801460E0), nat_map_n64(node), nat_map_n64(pak_801460E0.head));
    rom_osSendMesg(PAK_QUEUE, 0, 0);
}

PPRet pp_thunk_pak_note_delete(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pak_note_delete((PakNoteHandle *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_pak_note_delete = { "pak_note_delete", 0x800A2680u, "i", 'v', 32, pp_thunk_pak_note_delete, 'g' };
