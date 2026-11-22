/*
 * pak_poll — polls the four controller ports for pak changes.
 *
 * Returns at once while the pak system is off (0x8011EAE0). Otherwise,
 * under the pak lock, it visits each port (skipping all but the port
 * currently showing an error, 0x8011EAE8, when there is one). A port with
 * no controller, no pak or a changed pak has its notes closed and its
 * record reset. A newly inserted pak is set up with osPfsInitPak, retried
 * through the error callback at 0x80144008 (codes 10 to 13, with
 * osPfsRepairId); when there is no memory pak it tries osMotorInit and
 * records a Rumble Pak (record +6). Errors are mapped with pak_err_map
 * into record +116. The pak's 32-byte ID is compared with the one last
 * stored for the port: if it matches, the free-block count is refreshed
 * and the notes are checked for unsaved changes; if the same pak is
 * found on another port, its note list and file table move to this port;
 * otherwise the port's modified notes are flushed (pak_port_flush), the
 * 16 file slots are read with osPfsFileState and a note handle is made
 * for each file (names decoded with pak_str_decode, linked with
 * pak_note_link). If arg1 is nonzero errors are not reported and the
 * port is just marked not enabled. At the end a per-port flag computed
 * during the call is stored into byte 0 of each record. arg0 is not
 * used.
 *
 * Native: the port records are PakState (paks[4]), the note lists pak_note_lists[4] of PakNoteHandle / PakNote, the free list
 * pak_801460E0; the per-port flags are a local array. The local OSPfs (104 bytes, ROM sp+0x138) and the two bytes the error
 * callback writes through their addresses live in cells of the frame the unconverted port had (NAT_FRAME_SLOT, PP_FRAME 0x100:
 * flags +0, callback bytes +5 and +6, OSPfs +8, message slots +0x70 ..): the callees that take them (osPfsInitPak, osPfsFileState,
 * osPfsFreeBlocks, osPfsRepairId, osMotorInit, memcpy, memcmp, the callback) are registry calls with N64 addresses, as are the lock
 * queue, pak_err_map, pak_notes_close_all, pak_state_reset, pak_port_flush, pak_str_decode, pak_note_link and list_remove.
 * The image bytes of a note (the dirty bitmap behind the payload) are read with nat_peek_u32. A note made here gets its length,
 * pages, callback word and extension through the PakNote members; a port index or file index outside the four records / sixteen
 * entries is a fault (NAT_AT). The immediate takeover branch of the original (same pak on another port while this port's
 * poll_pending is clear) cannot run: poll_pending is set just before the search, so it is not written.
 *
 * ROM: 0x800A377C (3200 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
s32 pp_pak_port_flush(s32 index, s32 mode);
void pp_pak_state_reset(u8 port);

extern void pak_error_box(u32 box, s32 mode, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6);   /* frontend/pak_error_box.c: the only target of pak_80144008.error_callback (nat_dispatch.h NAT_PAK_ERROR_TARGETS) */

void pp_pak_poll(s32 unused, s32 quiet);

#define PAK_QUEUE 0x801497D0u
#define PAK_QUEUE_BUF 0x801527E4u
#define POLL_FRAME 0x100u
#define PFS_SIZE 104u
#define PAK_MSG_QUEUE_ARG 0x80035458u
#define PAK_IS_DISABLED 0x8008A6A4u
#define PAK_STATUS_NO_MEMORY_PAK 10

/* The N64 address of a byte of the frame the unconverted port had (a callee that is not converted takes it). */
static u32 frame_n64(u32 off)
{
    return nat_map_n64(NAT_FRAME_SLOT(POLL_FRAME, off & ~3u)) + (off & 3u);
}

/* Takes the pak lock, creating its queue on first use; the message slot is a word of the frame. */
static void lock_take(u32 slot)
{
    if (siq_created == 0) {
        siq_created = 1;
        rom_osCreateMesgQueue(PAK_QUEUE, PAK_QUEUE_BUF, 1);
        rom_osSendMesg(PAK_QUEUE, 0, 0);
    }
    rom_osRecvMesg(PAK_QUEUE, frame_n64(slot), 1);
}

/* The two bytes the error callback sets (frame +5 and +6): what this function does with them, by effect. */
static u32 *callback_bytes(void)
{
    return NAT_FRAME_SLOT(POLL_FRAME, 4);
}

static int callback_ignore_requested(void)
{
    return ((*callback_bytes() >> 16) & 0xFFu) != 0;
}

static int callback_repair_requested(void)
{
    return ((*callback_bytes() >> 8) & 0xFFu) != 0;
}

/* Calls the error callback (pak_80144008.error_callback, a ROM address until it is converted) for a port. The caller clears
 * pak.error_port again. */
static void error_report(s32 port, s32 code, u32 last)
{
    pak.error_port = (s8)port;
    NAT_CALL(pp_call_i(pak_80144008.error_callback, "iiiiiii", "pak_error_callback", 7, pp_ai((u32)port), pp_ai((u32)code), pp_ai(0), pp_ai(0),
                       pp_ai(frame_n64(5)), pp_ai(frame_n64(6)), pp_ai(last)),
             pak_error_box((u32)port, code, 0, 0, frame_n64(5), frame_n64(6), last));
}

static u8 image_byte(u32 a)
{
    return (u8)(nat_peek_u32(a & ~3u) >> (24 - 8 * (a & 3u)));
}

void pp_pak_poll(s32 unused, s32 quiet)
{
    u8 flags[4] = { 0, 0, 0, 0 };
    u32 pfs = frame_n64(8);
    u32 pfs_id = frame_n64(20);
    u32 *pfs_queue = NAT_FRAME_SLOT(POLL_FRAME, 12);
    s32 port;

    (void)unused;
    *callback_bytes() &= ~0x00FFFF00u;
    if (pak.active == 0) {
        return;
    }
    pak_lock();
    for (port = 0; port < 4; port++) {
        PakState *p = &NAT_AT(paks, port);
        int same_pak = 0;
        s32 other_port = -1;
        s32 result;
        s32 i;

        if (pak.error_port >= 0 && port != pak.error_port) {
            continue;
        }
        if (pads[port].connected == 0 || p->inserted == 0 || p->changed != 0) {
            /* no controller, no pak or a changed pak: notes closed, record reset */
            p->changed = 0;
            if (p->enabled != 0) {
                p->enabled = 0;
                p->retained_9 = 0;
                p->status = 0;
                if (p->rumble_pak != 0) {
                    p->rumble_pak = 0;
                    p->phase = 0;
                    p->level = 0;
                    p->request = 0;
                    p->motorOn = 0;
                    flags[port] = 1;
                    continue;
                }
                if (p->files_active == 0 && p->active == 0 && p->busy == 0) {
                    pak_notes_close_all(port);
                    pp_pak_state_reset((u8)port);
                }
                p->retained_5 = 0;
                flags[port] = 1;
            } else if (p->poll_pending != 0 && p->files_active == 0 && p->active == 0 && p->busy == 0) {
                pak_notes_close_all(port);
                pp_pak_state_reset((u8)port);
            }
            continue;
        }
        if (p->enabled != 0) {
            continue;
        }

        /* a pak that was just inserted: set it up and settle its notes */
        flags[port] = 1;
        p->enabled = 1;
        /* the fourth argument is the register the original left in a3 (the port record offset of the loop); memcpy ignores it */
        pp_call_i(0x80007C68u, "iiii", "memcpy", 4, pp_ai(pfs), pp_ai(nat_map_n64(p) + 12u), pp_ai(PFS_SIZE), pp_ai((u32)port * 16u));
        for (;;) {
            int leave = 0;
            int reinit = 0;

            *pfs_queue = 0;
            result = osPfsInitPak(PAK_MSG_QUEUE_ARG, pfs, port);
            if (*pfs_queue == 0) {
                result = 1;
            }
            p->status = (u32)pak_err_map(result);
            if ((s32)p->status == PAK_STATUS_NO_MEMORY_PAK) {
                if (osMotorInit(PAK_MSG_QUEUE_ARG, pfs, port) == 0) {
                    if (p->rumble_pak == 0) {
                        p->rumble_pak = 1;
                    } else {
                        flags[port] = 0;
                    }
                    break;
                }
                if (quiet != 0) {
                    p->enabled = 0;
                    flags[port] = 0;
                    break;
                }
                rom_osSendMesg(PAK_QUEUE, 0, 0);
                for (;;) {
                    error_report(port, 10, PAK_IS_DISABLED);
                    pak.error_port = -1;
                    if (p->enabled == 0) {
                        lock_take(0x70);
                        flags[port] = 0;
                        leave = 1;
                        break;
                    }
                    if (callback_repair_requested()) {
                        lock_take(0x74);
                        result = osPfsInitPak(PAK_MSG_QUEUE_ARG, pfs, port);
                        if (result == 0) {
                            break;
                        }
                        if (osPfsRepairId(pfs) == 0) {
                            rom_osSendMesg(PAK_QUEUE, 0, 0);
                            error_report(port, 13, 0);
                            reinit = 1;
                            break;
                        }
                        rom_osSendMesg(PAK_QUEUE, 0, 0);
                        error_report(port, 12, 0);
                        pak.error_port = -1;
                        continue;
                    }
                    if (callback_ignore_requested()) {
                        lock_take(0x78);
                        p->retained_5 = 1;
                        p->retained_9 = 0;
                        flags[port] = 0;
                        leave = 1;
                        break;
                    }
                    error_report(port, 11, 0);
                    reinit = 1;
                    break;
                }
                if (leave) {
                    break;
                }
                if (reinit) {
                    pak.error_port = -1;
                    lock_take(0x7C);
                    continue;
                }
            }
            p->rumble_pak = 0;
            p->phase = 0;
            p->level = 0;
            p->request = 0;
            p->motorOn = 0;
            if (result == 2) {
                p->status = 0;
            } else if (result != 0) {
                flags[port] = 0;
                p->retained_5 = 1;
                p->retained_9 = 0;
                break;
            }
            if (p->poll_pending == 0) {
                p->poll_pending = 1;
            } else if (rom_memcmp(nat_map_n64(p) + 24u, pfs_id, 32) == 0) {
                /* the same pak as last time on this port: refresh the free blocks and look for notes with unsaved changes */
                const PakNoteHandle *h;

                flags[port] = 0;
                rom_memcpy(nat_map_n64(p) + 12u, pfs, PFS_SIZE);
                osPfsFreeBlocks(nat_map_n64(p) + 12u, nat_map_n64(p) + 120u);
                p->retained_9 = 1;
                if (p->busy != 0) {
                    break;
                }
                for (h = pak_note_lists[port].head; h != NULL; h = h->note->next) {
                    const PakNote *note = h->note;
                    int dirty = 0;

                    if (note->enabled != 0) {
                        /* the dirty bitmap of the file entry follows the payload of the note image */
                        u32 bitmap = nat_peek_u32((u32)note->enabled) + note->length;
                        u32 count = NAT_AT(NAT_AT(paks, note->port).file_bitmap, note->file);
                        u32 k;

                        for (k = 0; k < count && !dirty; k++) {
                            dirty = image_byte(bitmap + k) != 0;
                        }
                    }
                    if (dirty) {
                        NAT_AT(p->file_on, note->file) = 1;
                        p->active = 1;
                    }
                }
                same_pak = 1;
            }
            if (!same_pak) {
                /* a pak that another port held before moves its notes here, after the flush below */
                for (i = 0; i < 4; i++) {
                    if (i != port && paks[i].poll_pending != 0 && rom_memcmp(pfs_id, nat_map_n64(&paks[i]) + 24u, 32) == 0) {
                        other_port = i;
                        break;
                    }
                }
                if (other_port < 0 && p->busy != 0) {
                    flags[port] = 0;
                    break;
                }
                if (p->files_active != 0) {
                    flags[port] = 0;
                    break;
                }
            }
            /* write back the port's modified notes */
            rom_osSendMesg(PAK_QUEUE, 0, 0);
            if (pp_pak_port_flush(port, 0) == 0) {
                flags[port] = 0;
                lock_take(0x80);
                break;
            }
            lock_take(0x84);
            if (p->result != 0 && !same_pak) {
                /* the flush wrote something: set the pak up again */
                continue;
            }
            if (same_pak) {
                break;
            }
            pak_notes_close_all(port);
            if (other_port >= 0) {
                /* the pak of this port is the one `other_port` held: the port takes its note list and file table over */
                PakState *other = &paks[other_port];
                PakNoteHandle *h;

                rom_memcpy(nat_map_n64(p) + 12u, pfs, PFS_SIZE);
                osPfsFreeBlocks(nat_map_n64(p) + 12u, nat_map_n64(p) + 120u);
                p->retained_9 = 1;
                rom_memcpy(nat_map_n64(&pak_note_lists[port]), nat_map_n64(&pak_note_lists[other_port]), 16);
                pak_note_lists[other_port].head = NULL;
                pak_note_lists[other_port].tail = NULL;
                pak_note_lists[other_port].count = 0;
                for (h = pak_note_lists[port].head; h != NULL; h = h->note->next) {
                    h->note->port = (u8)port;
                }
                rom_memcpy(nat_map_n64(p) + 132u, nat_map_n64(other) + 132u, 640);
                flags[port] = 0;
                other->poll_pending = 0;
                other->retained_9 = 0;
                if (other->enabled != 0 && other->retained_5 == 0) {
                    other->changed = 1;
                }
                flags[other_port] = 1;
                break;
            }
            /* a new pak: read the 16 file entries and make a note handle for each file */
            p->retained_9 = 1;
            p->files_active = 0;
            p->active = 0;
            rom_memcpy(nat_map_n64(p) + 12u, pfs, PFS_SIZE);
            osPfsFreeBlocks(nat_map_n64(p) + 12u, nat_map_n64(p) + 120u);
            for (i = 0; i < 16; i++) {
                u32 entry = nat_map_n64(p) + 140u + 40u * (u32)i;
                s32 e = osPfsFileState(nat_map_n64(p) + 12u, (u32)i, entry);

                if (e != 0) {
                    p->file_size[i] = 0;
                }
                p->file_active[i] = 0;
                p->file_on[i] = 0;
                p->file_busy[i] = 0;
                p->file_bitmap[i] = (u16)((((u32)(p->file_size[i] + 31) >> 5) + 7) >> 3);
                p->status = (u32)pak_err_map(e);
                if (p->file_size[i] != 0) {
                    PakNoteHandle *h = pak_801460E0.head;
                    PakNote *note;

                    if (h == NULL) {
                        pp_fault("pak_poll: the free note list is empty", (u32)i);
                    }
                    list_remove(nat_map_n64(&pak_801460E0), nat_map_n64(h));
                    note = h->note;
                    note->func = 0;
                    note->func_arg = 0;
                    note->port = (u8)port;
                    note->file = (u8)i;
                    note->pages = (u32)(p->file_size[i] + 255) >> 8;
                    note->length = (u32)p->file_size[i];
                    pak_str_decode(nat_map_n64(note) + 18u, entry + 14u, 16);
                    pak_str_decode(nat_map_n64(note) + 53u, entry + 10u, 4);
                    if (note->ext_name[1] != 0) {
                        note->ext_name[2] = 0;
                    }
                    note->enabled = 0;
                    pak_note_link(0, nat_map_n64(h));
                }
            }
            break;
        }
    }
    rom_osSendMesg(PAK_QUEUE, 0, 0);
    for (port = 0; port < 4; port++) {
        NAT_AT(paks, port).has_pak = (s8)flags[port];
    }
}

PPRet pp_thunk_pak_poll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_pak_poll((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_poll = { "pak_poll", 0x800A377Cu, "ii", 'v', 32, pp_thunk_pak_poll, 'o' };
