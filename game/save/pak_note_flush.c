/*
 * pak_note_flush — writes the dirty runs of a note image back to the Controller Pak.
 *
 * `h` is a pak note handle. A null handle, or a file entry that is not marked modified (paks[port].file_on[file]), returns 1.
 * Otherwise the dirty runs are taken from pak_dirty_next one at a time: each is written to the file and cleared with
 * pak_dirty_mark. With no run left the entry's modified flag is cleared, pak_port_dirty_refresh recomputes the port flag, and the
 * result is 1.
 * A write error becomes the port's status (pak_err_map). With mode != 0 the function then returns 0 at once. With mode == 0 the
 * status is replaced by 3 (no pak: a rumble pak is present, or the port is enabled with no file table) or 2 (port not enabled),
 * the pak lock is released, the error box is shown with the port in pak.error_port, the lock is taken again and the same write is
 * repeated while the box asks for a retry; otherwise the flag is cleared as above and the result is 0.
 *
 * ROM: 0x800A1F18 (652 bytes)
 */
#include "native/host.h"
#include "save/pak_note_cb.h"
#include "native/array_bounds.h"
#include "save/pak_note_image.h"
#include "save/pak_pfs.h"
s32 pp_pak_err_map(s32 error);


s32 pak_note_flush(PakNoteHandle *h, s32 mode);
void pp_pak_port_dirty_refresh(s32 index);

/* the bytes of the dirty run being written: a run is at most a whole note (123 pages of 256 bytes, the pak's data area) */
static u8 run_bytes[123 * 256];

static void pak_lock_take(void)
{
    if (siq_created == 0) {
        siq_created = 1;
        si_mutex_queue_create();
        si_mutex_give();
    }
    si_mutex_take();
}

s32 pak_note_flush(PakNoteHandle *h, s32 mode)
{
    PakNote *n;
    PakState *pk;
    s8 retry = 0;       /* set by the error box: retry the write */
    s8 quit = 0;
    u32 len;
    u32 off;
    s32 port;
    s32 file;

    if (h == NULL) {
        return 1;
    }
    n = h->note;
    port = n->port;
    file = n->file;
    pk = &ARRAY_AT(paks, port);
    if (ARRAY_AT(pk->file_on, file) == 0) {
        return 1;
    }
    if (!pak_dirty_next(h, &len, &off)) {
        ARRAY_AT(pk->file_on, file) = 0;
        pp_pak_port_dirty_refresh(port);
        return 1;
    }
    for (;;) {
        for (;;) {
            s32 e;

            if (len > sizeof run_bytes) {
                pp_fault("pak_note_flush: dirty run longer than a note", len);
            }
            pak_note_image_get(n, off, run_bytes, len);       /* the dirty run of the note image */
            e = pak_file_transfer(pk, file, PFS_WRITE, (s32)off, (s32)len, run_bytes);

            if (e == 0) {
                break;
            }
            pk->status = (u32)pp_pak_err_map(e);
            if (mode == 0) {
                if (pk->rumble_pak != 0) {
                    pk->status = 3;
                } else if (pk->enabled != 0 && pk->file_table_valid == 0) {
                    pk->status = 3;
                } else if (pk->enabled == 0) {
                    pk->status = 2;
                }
                si_mutex_give();
                pak.error_port = (s8)port;
                pak_error_box_show(port, (s32)pk->status, &retry, &quit, NULL);
                pak.error_port = -1;
                pak_lock_take();
                if (retry != 0) {
                    continue;
                }
            }
            if (mode == 0) {
                ARRAY_AT(pk->file_on, file) = 0;
                pp_pak_port_dirty_refresh(port);
            }
            return 0;
        }
        pak_dirty_mark(h, off, len, 0);
        if (!pak_dirty_next(h, &len, &off)) {
            break;
        }
    }
    ARRAY_AT(pk->file_on, file) = 0;
    pp_pak_port_dirty_refresh(port);
    return 1;
}
