/*
 * pak_note_delete — deletes a note's file from the pak and drops the node.
 *
 * Under the pak lock, deletes the file the note names (port and file index). A failure is mapped with pak_err_map into the port's
 * status and reported through the error box (pak_error_box_show); the delete is retried while the box asks for it, and abandoned
 * when the node has left the port's note list. On success the free-block count is refreshed, the note's completion callback
 * (ghost_entries_drop) runs, the file's size is cleared, the image is freed under the heap lock and the node moves from the port's
 * note list to the free list.
 *
 * ROM: 0x800A2680 (784 bytes)
 */
#include "save/pak_note_cb.h"
#include "native/array_bounds.h"
#include "native/mutexes.h"
#include "native/list.h"
#include "save/pak_pfs.h"
void pak_note_image_drop(PakNote *note);   /* save/pak_note_image_free.c */
s32 pp_pak_err_map(s32 error);


void pak_note_delete(PakNoteHandle *node);

HOST_LIST_CHECK(pak_note_lists_t, head, tail);
HOST_LIST_CHECK(pak_note_free_list_t, head, tail);

void pak_note_delete(PakNoteHandle *node)
{
    PakNote *req;
    PakState *ctl;
    s8 retry = 0;       /* set by the error box: retry the delete */
    s8 quit = 0;
    s32 port;
    s32 file;
    PakNoteHandle *cur;

    pak_mutex_take(0);
    req = node->note;
    port = req->port;
    file = req->file;
    ctl = &ARRAY_AT(paks, port);
    for (;;) {
        s32 result = pak_file_delete(ctl, file);

        if (result == 0) {
            break;
        }
        ctl->status = (u32)pp_pak_err_map(result);
        pak_mutex_release();
        pak.error_port = (s8)port;
        pak_error_box_show(port, (s32)ctl->status, &retry, &quit, pak_error_poll_is_disabled);
        pak.error_port = -1;
        for (cur = ARRAY_AT(pak_note_lists, port).head; cur != NULL; cur = cur->note->next) {
            if (node == cur) {
                break;
            }
        }
        if (cur == NULL) {
            return;
        }
        pak_mutex_take(0);
        if (retry == 0) {
            pak_mutex_release();
            return;
        }
    }
    pak_free_blocks(ctl);
    if (req->func != NULL) {
        req->func(node);
    }
    ARRAY_AT(ctl->file_size, file) = 0;
    pak_note_image_drop(req);
    pp_list_remove((HostList *)&ARRAY_AT(pak_note_lists, node->note->port), node);
    pp_list_insert_before((HostList *)&pak_note_free_list, node, pak_note_free_list.head);
    pak_mutex_release();
}
