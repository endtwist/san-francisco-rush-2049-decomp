/*
 * pak_note_load — reads a note's image from the pak into RAM.
 *
 * node -> object req (port +16, file index +17, image length +64). Does
 * nothing when an image is already loaded (+72). Otherwise allocates
 * length + one dirty byte per 256-byte page (file entry +136), clears the
 * dirty bytes, invalidates the data cache and, under the pak lock, reads
 * `size` bytes (rounded up to 32) from `offset` with osPfsReadWriteFile.
 * Success records at file +134 whether only part of the image was read.
 * An error is mapped with pak_err_map into record +116: code 9 deletes
 * the note; anything else goes through the error callback at 0x80144008
 * and the read is retried while it asks for that. If it gives up and the
 * node is still on the port's list the image is freed again.
 *
 * Native: the node is a PakNoteHandle, its object a PakNote (length +64, the image handle +72 = `enabled`: the N64 address of a heap handle slot
 * whose word is the payload), the port a PakState (status, file_busy, file_bitmap of the entry). The pak lock is the platform queue (nat_pak_lock_take /
 * release); the retry and quit flags the error box fills in are locals (pak_error_box_show). heap_handle_alloc, memset, osInvalDCache,
 * osPfsReadWriteFile, pak_err_map, heap_free and pak_note_delete (which makes registry calls of its own) stay registry calls with N64 addresses.
 *
 * ROM: 0x800A2990 (852 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "save/pak_note_cb.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "native/nat_stage.h"
#include "native/nat_locks.h"
#include "native/nat_buf.h"
#include "save/pak_pfs.h"
void heap_free(void *payload, s32 tag);
void pak_note_delete(PakNoteHandle *node);
u32 pp_heap_handle_alloc(Heap *heap, u32 size);
s32 pp_pak_err_map(s32 error);

extern void pak_error_box_show(s32 port, s32 mode, s8 *flag_a, s8 *flag_b, u32 poll);   /* frontend/pak_error_box.c: the error callback (pak_80144008.error_callback) on typed flags */

void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size);

void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size)
{
    PakNote *req = node->note;
    PakState *ctl;
    s8 retry = 0;       /* the flags the error box fills in: retry the read, quit */
    s8 quit = 0;
    s32 port = req->port;
    s32 index = req->file;
    u32 rounded;
    u32 h;
    PakNoteHandle *cur;
    u32 image;

    if (req->enabled != 0) {
        return;
    }
    ctl = &NAT_AT(paks, port);
    h = (u32)pp_heap_handle_alloc(NULL, (u32)NAT_AT(ctl->file_bitmap, index) + req->length);
    req->enabled = (s32)h;
    image = nat_peek_u32(h);                                  /* the payload of the note image: a heap block */
    {
        NatWin tail;
        u8 *bitmap = nat_win_open(&tail, image + req->length, NAT_AT(ctl->file_bitmap, index));   /* the dirty bitmap behind the payload */

        memset(bitmap, 0, NAT_AT(ctl->file_bitmap, index));
        nat_win_close(&tail);
    }
    nat_pak_lock_take(0);
    rounded = (((u32)size + 31u) >> 5) << 5;
    for (;;) {
        NatWin window;
        u8 *bytes = nat_win_open(&window, nat_peek_u32((u32)req->enabled), rounded);
        s32 result = pak_file_transfer(ctl, index, PFS_READ, offset, (s32)rounded, bytes);

        nat_win_close(&window);
        if (result == 0) {
            nat_pak_lock_release();
            NAT_AT(ctl->file_busy, index) = (s8)((u32)size != req->length);
            return;
        }
        ctl->status = (u32)pp_pak_err_map(result);
        if ((s32)ctl->status == 9) {
            nat_pak_lock_release();
            pak_note_delete(node);
            return;
        }
        nat_pak_lock_release();
        pak.error_port = (s8)port;
        pak_error_box_show(port, (s32)ctl->status, &retry, &quit, PAK_ERROR_POLL_IS_DISABLED);
        pak.error_port = -1;
        nat_pak_lock_take(0);
        if (retry == 0) {
            break;
        }
    }
    for (cur = NAT_AT(pak_note_lists, port).head; cur != NULL; cur = cur->note->next) {
        if (node == cur) {
            u32 buf = (u32)req->enabled;

            if (buf != 0) {
                nat_heap_lock_take();
                heap_free(nat_map_host(buf), 0);
                nat_heap_lock_give();
                req->enabled = 0;
            }
            break;
        }
    }
    nat_pak_lock_release();
}

PPRet pp_thunk_pak_note_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_pak_note_load((PakNoteHandle *)nat_ptr(a[0].v.i), (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_load = { "pak_note_load", 0x800A2990u, "iii", 'v', 32, pp_thunk_pak_note_load, 'g' };
