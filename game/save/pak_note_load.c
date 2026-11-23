/*
 * pak_note_load — reads a note's image from the pak into RAM.
 *
 * `node` is a pak note handle. Does nothing when the note already has an image. Otherwise allocates a heap block of the note's length
 * plus the file entry's dirty bitmap, clears the bitmap and, under the pak lock, reads `size` bytes (rounded up to 32) from `offset`
 * of the file. Success records in the file entry's busy flag whether only part of the image was read. An error is mapped with
 * pak_err_map into the port's status: code 9 deletes the note; anything else goes through the error box and the read is retried while
 * the box asks for that. If it gives up and the node is still on the port's list, the image is freed again.
 *
 * ROM: 0x800A2990 (852 bytes)
 */
#include "save/pak_note_cb.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "native/nat_locks.h"
#include "native/nat_buf.h"
#include "save/pak_pfs.h"
void pak_note_image_drop(PakNote *note);   /* save/pak_note_image_free.c */
void pak_note_delete(PakNoteHandle *node);
u32 pp_heap_handle_alloc(Heap *heap, u32 size);
s32 pp_pak_err_map(s32 error);

extern void pak_error_box_show(s32 port, s32 mode, s8 *flag_a, s8 *flag_b, u32 poll);   /* frontend/pak_error_box.c: the error callback (pak_error_hook.error_callback) on typed flags */

void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size);

void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size)
{
    PakNote *req = node->note;
    PakState *ctl;
    s8 retry = 0;       /* set by the error box: retry the read */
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
    image = nat_peek_u32(h);
    {
        NatWin tail;
        u8 *bitmap = nat_win_open(&tail, image + req->length, NAT_AT(ctl->file_bitmap, index));   /* the dirty bitmap follows the image */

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
            pak_note_image_drop(req);
            break;
        }
    }
    nat_pak_lock_release();
}
