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
 * whose word is the payload), the port a PakState (status, file_busy, file_bitmap of the entry). The retry byte the error callback writes lives in
 * the cell of the unconverted frame (16 bytes: words 0 and 4 the lock message slots, word 8 the retry byte, word 12 the abort byte). The lock
 * queue, heap_handle_alloc, memset, osInvalDCache, osPfsReadWriteFile, pak_err_map, heap_free and pak_note_delete (which makes registry calls of
 * its own) stay registry calls with N64 addresses.
 *
 * ROM: 0x800A2990 (852 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
u32 pp_heap_handle_alloc(Heap *heap, u32 size);
s32 pp_pak_err_map(s32 error);

extern void pak_error_box(u32 box, s32 mode, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6);   /* frontend/pak_error_box.c: the only target of pak_80144008.error_callback (nat_dispatch.h NAT_PAK_ERROR_TARGETS) */

void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size);

#define PAK_QUEUE 0x801497D0u
#define PAK_QUEUE_BUF 0x801527E4u

static void load_lock_take(u32 *msg_cell)
{
    if (siq_created == 0) {
        siq_created = 1;
        rom_osCreateMesgQueue(PAK_QUEUE, PAK_QUEUE_BUF, 1);
        rom_osSendMesg(PAK_QUEUE, 0, 0);
    }
    rom_osRecvMesg(PAK_QUEUE, nat_map_n64(msg_cell), 1);
}

void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size)
{
    PakNote *req = node->note;
    PakState *ctl;
    u32 *retry = NAT_FRAME_SLOT(16, 8);
    s32 port = req->port;
    s32 index = req->file;
    u32 rounded;
    u32 h;
    PakNoteHandle *cur;

    if (req->enabled != 0) {
        return;
    }
    ctl = &NAT_AT(paks, port);
    h = (u32)pp_heap_handle_alloc(NULL, (u32)NAT_AT(ctl->file_bitmap, index) + req->length);
    req->enabled = (s32)h;
    rom_memset(nat_peek_u32(h) + req->length, 0, NAT_AT(ctl->file_bitmap, index));
    rom_osInvalDCache(nat_peek_u32((u32)req->enabled), req->length);
    load_lock_take(NAT_FRAME_SLOT(16, 0));
    rounded = (((u32)size + 31u) >> 5) << 5;
    for (;;) {
        s32 result = osPfsReadWriteFile(nat_map_n64(ctl) + 12u, index, 0, offset, (s32)rounded, nat_peek_u32((u32)req->enabled));

        if (result == 0) {
            rom_osSendMesg(PAK_QUEUE, 0, 0);
            NAT_AT(ctl->file_busy, index) = (s8)((u32)size != req->length);
            return;
        }
        ctl->status = (u32)pp_pak_err_map(result);
        if ((s32)ctl->status == 9) {
            rom_osSendMesg(PAK_QUEUE, 0, 0);
            pak_note_delete(nat_map_n64(node));
            return;
        }
        rom_osSendMesg(PAK_QUEUE, 0, 0);
        pak.error_port = (s8)port;
        NAT_CALL(pp_call_v(pak_80144008.error_callback, "iiiiiii", "indirect", 7, pp_ai((u32)port), pp_ai(ctl->status), pp_ai(0), pp_ai(0),
                           pp_ai(nat_map_n64(retry)), pp_ai(nat_map_n64(retry) + 4u), pp_ai(0x8008A6A4u)),
                 pak_error_box((u32)port, (s32)ctl->status, 0, 0, nat_map_n64(retry), nat_map_n64(retry) + 4u, 0x8008A6A4u));
        pak.error_port = -1;
        load_lock_take(NAT_FRAME_SLOT(16, 4));
        if ((s8)(*retry >> 24) == 0) {
            break;
        }
    }
    for (cur = NAT_AT(pak_note_lists, port).head; cur != NULL; cur = cur->note->next) {
        if (node == cur) {
            u32 buf = (u32)req->enabled;

            if (buf != 0) {
                rom_osRecvMesg(0x80152770u, 0, 1);
                heap_free(buf, 0);
                rom_osSendMesg(0x80152770u, 0, 0);
                req->enabled = 0;
            }
            break;
        }
    }
    rom_osSendMesg(PAK_QUEUE, 0, 0);
}

PPRet pp_thunk_pak_note_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_pak_note_load((PakNoteHandle *)nat_ptr(a[0].v.i), (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_load = { "pak_note_load", 0x800A2990u, "iii", 'v', 32, pp_thunk_pak_note_load, 'g' };
