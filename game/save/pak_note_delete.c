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
 * file_size / file_game / file_company of the entry), the lists PakNote lists. The pak lock is the platform queue (nat_pak_lock_take / release);
 * the retry and quit flags the error box fills in are locals (pak_error_box_show). The lists are changed with pp_list_remove / pp_list_insert_before on
 * the typed headers. osPfsDeleteFile, osPfsFreeBlocks, pak_err_map and heap_free are registry calls with N64 addresses (the OSPfs and the directory
 * entry are bytes of the port record).
 *
 * ROM: 0x800A2680 (784 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "native/nat_stage.h"
#include "native/nat_locks.h"
#include "native/nat_list.h"
#include "rom_calls.h"
void heap_free(u32 address, s32 tag);
s32 pp_pak_err_map(s32 error);
#undef pak_note_delete      /* rom_calls.h: the registry call macro of this function */

extern void pak_error_box_show(s32 port, s32 mode, s8 *flag_a, s8 *flag_b, u32 poll);   /* frontend/pak_error_box.c: the error callback (pak_80144008.error_callback) on typed flags */
extern void pp_ghost_entries_drop(u32 identifier);   /* save/ghost_entries_drop.c: the only target of PakNote.func (nat_dispatch.h NAT_PAK_NOTE_TARGETS) */

void pak_note_delete(PakNoteHandle *node);

NAT_LIST_CHECK(pak_note_lists_t, head, tail);
NAT_LIST_CHECK(pak_801460E0_t, head, tail);

void pak_note_delete(PakNoteHandle *node)
{
    PakNote *req;
    PakState *ctl;
    s8 retry = 0;       /* the flags the error box fills in: retry the delete, quit */
    s8 quit = 0;
    s32 port;
    s32 file;
    PakNoteHandle *cur;
    u32 buf;

    nat_pak_lock_take(0);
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
        nat_pak_lock_release();
        pak.error_port = (s8)port;
        pak_error_box_show(port, (s32)ctl->status, &retry, &quit, 0x8008A6A4u);
        pak.error_port = -1;
        for (cur = NAT_AT(pak_note_lists, port).head; cur != NULL; cur = cur->note->next) {
            if (node == cur) {
                break;
            }
        }
        if (cur == NULL) {
            return;
        }
        nat_pak_lock_take(0);
        if (retry == 0) {
            nat_pak_lock_release();
            return;
        }
    }
    osPfsFreeBlocks(nat_map_n64(ctl) + 12u, nat_map_n64(ctl) + 120u);
    if (req->func != 0) {
        pp_ghost_entries_drop(nat_map_n64(node));
    }
    NAT_AT(ctl->file_size, file) = 0;
    buf = (u32)req->enabled;
    if (buf != 0) {
        nat_heap_lock_take();
        heap_free(buf, 0);
        nat_heap_lock_give();
        req->enabled = 0;
    }
    pp_list_remove((NatList *)&NAT_AT(pak_note_lists, node->note->port), node);
    pp_list_insert_before((NatList *)&pak_801460E0, node, pak_801460E0.head);
    nat_pak_lock_release();
}

PPRet pp_thunk_pak_note_delete(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pak_note_delete((PakNoteHandle *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_pak_note_delete = { "pak_note_delete", 0x800A2680u, "i", 'v', 32, pp_thunk_pak_note_delete, 'g' };
