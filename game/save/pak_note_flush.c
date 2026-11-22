/*
 * pak_note_flush — writes the dirty runs of a note image back to the Controller Pak.
 *
 * h -> note n (port n->port, file entry n->file). A zero handle, or a file entry that is not marked modified (paks[port].file_on[file]),
 * returns 1. Otherwise the image is written back from the data cache (osWritebackDCache on the whole image) and the dirty runs are
 * taken from pak_dirty_next one at a time: each is written with osPfsReadWriteFile(&pfs, file, write, offset, length, address) and
 * cleared with pak_dirty_mark(h, address, length, 0). With no run left the entry's modified flag is cleared, pak_port_dirty_refresh
 * recomputes the port flag, and the result is 1.
 * A write error e becomes the status word paks[port].status = pp_pak_err_map(e). With mode != 0 the function then returns 0 at once.
 * With mode == 0 the status is replaced by 3 (no pak: rumble pak present, or the port enabled with retained_9 clear) or 2 (port not
 * enabled), the pak lock is released, the error callback (pak_80144008.error_callback) is called as (port, status, 0, 0, &retry,
 * &abort, 0) with pak.error_port = port around it, the lock is taken again (the queue is created on first use) and the same write
 * is repeated while the callback sets `retry`; otherwise the flag is cleared as above and the result is 0.
 *
 * Native: the handle is a PakNoteHandle, the note a PakNote, the port a PakState (status, enabled, rumble_pak, retained_9, file_on).
 * The retry and abort bytes the callback writes live in the cell of the unconverted frame (NAT_FRAME_SLOT, frame 0x70, word 0x60) because
 * the callback is a computed registry call that takes their address. The lock queue calls, the cache write-backs, osPfsReadWriteFile
 * and pak_err_map stay registry calls (platform / convert callees); pak_dirty_next, pak_dirty_mark and pak_port_dirty_refresh are
 * native functions called directly.
 *
 * dc-inline: 0x800A1C6C, 0x800A1DD4, 0x800A1BB4
 *
 * ROM: 0x800A1F18 (652 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
s32 pp_pak_err_map(s32 error);
#undef pak_note_flush       /* rom_calls.h: the registry call macro of this function */
#undef pak_dirty_next       /* native functions called directly */
#undef pak_dirty_mark
#undef pak_port_dirty_refresh

extern void pak_error_box(u32 box, s32 mode, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6);   /* frontend/pak_error_box.c: the only target of pak_80144008.error_callback (nat_dispatch.h NAT_PAK_ERROR_TARGETS) */

s32 pak_note_flush(PakNoteHandle *h, s32 mode);
s32 pak_dirty_next(PakNoteHandle *h, u32 *len, u32 *off, u32 *ptr);
void pak_dirty_mark(PakNoteHandle *h, u32 addr, u32 len, s32 set);
void pp_pak_port_dirty_refresh(s32 index);

#define PAK_QUEUE 0x801497D0u
#define PAK_QUEUE_BUF 0x801527E4u

static void pak_lock_take(u32 *msg_cell)
{
    if (siq_created == 0) {
        siq_created = 1;
        rom_osCreateMesgQueue(PAK_QUEUE, PAK_QUEUE_BUF, 1);
        rom_osSendMesg(PAK_QUEUE, 0, 0);
    }
    rom_osRecvMesg(PAK_QUEUE, nat_map_n64(msg_cell), 1);
}

s32 pak_note_flush(PakNoteHandle *h, s32 mode)
{
    PakNote *n;
    PakState *pk;
    u32 *flags;
    u32 len;
    u32 off;
    u32 ptr;
    s32 port;
    s32 file;

    if (h == NULL) {
        return 1;
    }
    n = h->note;
    port = n->port;
    file = n->file;
    pk = &NAT_AT(paks, port);
    if (NAT_AT(pk->file_on, file) == 0) {
        return 1;
    }
    flags = NAT_FRAME_SLOT(0x70, 0x60);
    rom_osWritebackDCache(nat_peek_u32((u32)n->enabled), n->length);
    if (!pak_dirty_next(h, &len, &off, &ptr)) {
        NAT_AT(pk->file_on, file) = 0;
        pp_pak_port_dirty_refresh(port);
        return 1;
    }
    for (;;) {
        rom_osWritebackDCache(ptr, len);
        for (;;) {
            s32 e = osPfsReadWriteFile(nat_map_n64(pk) + 0xCu, (u32)file, 1, off, len, ptr);

            if (e == 0) {
                break;
            }
            pk->status = (u32)pp_pak_err_map(e);
            if (mode == 0) {
                if (pk->rumble_pak != 0) {
                    pk->status = 3;
                } else if (pk->enabled != 0 && pk->retained_9 == 0) {
                    pk->status = 3;
                } else if (pk->enabled == 0) {
                    pk->status = 2;
                }
                rom_osSendMesg(PAK_QUEUE, 0, 0);
                pak.error_port = (s8)port;
                NAT_CALL(pp_call_i(pak_80144008.error_callback, "iiiiiii", "pak_error_callback", 7, pp_ai((u32)port), pp_ai(pk->status), pp_ai(0), pp_ai(0),
                                   pp_ai(nat_map_n64(flags) + 3u), pp_ai(nat_map_n64(flags) + 2u), pp_ai(0)),
                         pak_error_box((u32)port, (s32)pk->status, 0, 0, nat_map_n64(flags) + 3u, nat_map_n64(flags) + 2u, 0));
                pak.error_port = -1;
                pak_lock_take(NAT_FRAME_SLOT(0x70, 0x3C));
                if ((*flags & 0xFFu) != 0) {
                    continue;
                }
            }
            if (mode == 0) {
                NAT_AT(pk->file_on, file) = 0;
                pp_pak_port_dirty_refresh(port);
            }
            return 0;
        }
        pak_dirty_mark(h, ptr, len, 0);
        if (!pak_dirty_next(h, &len, &off, &ptr)) {
            break;
        }
    }
    NAT_AT(pk->file_on, file) = 0;
    pp_pak_port_dirty_refresh(port);
    return 1;
}

PPRet pp_thunk_pak_note_flush(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pak_note_flush(a[0].v.i ? (PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, a[0].v.i) : NULL, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_flush = { "pak_note_flush", 0x800A1F18u, "ii", 'i', 32, pp_thunk_pak_note_flush, 'h' };
