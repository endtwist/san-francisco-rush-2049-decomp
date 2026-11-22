/*
 * pak_note_mark_dirty — marks a range of a note image as modified.
 *
 * Does nothing for a zero handle. Otherwise calls pak_dirty_mark with
 * (handle, addr, size, 1) to set the dirty bytes of that range, then sets
 * the file entry's modified byte (record +0x85 + file * 40) and the
 * port's modified byte (+0x0B) so the next flush writes it back.
 *
 * Native: the handle is a PakNoteHandle, the note a PakNote (port, file), the port a PakState (`active` = the modified byte) and the
 * file entry flag paks[port].file_on[file]. A port outside the four records or a file outside the 16 entries is a fault (NAT_AT).
 *
 * dc-inline: 0x800A1DD4   (pak_dirty_mark is a native function called directly)
 *
 * ROM: 0x800A2504 (188 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef pak_dirty_mark   /* the native function (game/save/pak_dirty_mark.c) is called directly */

void pak_dirty_mark(PakNoteHandle *h, u32 addr, u32 len, s32 set);
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
void pak_note_mark_dirty_at(PakNoteHandle *h, u32 addr, u32 size);

/* Marks `size` bytes of the note image from the typed member `range` points at (a member of the data block the image holds). */
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size)
{
    pak_note_mark_dirty_at(h, nat_map_n64(range), size);
}

/* The same by the image address of the range (the registry thunk's entry: the caller of the original passes an address word). */
void pak_note_mark_dirty_at(PakNoteHandle *h, u32 addr, u32 size)
{
    const PakNote *n;

    if (h == NULL) {
        return;
    }
    n = h->note;
    pak_dirty_mark(h, addr, size, 1);
    NAT_AT(NAT_AT(paks, n->port).file_on, n->file) = 1;
    NAT_AT(paks, n->port).active = 1;
}

PPRet pp_thunk_pak_note_mark_dirty(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pak_note_mark_dirty_at(a[0].v.i ? (PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, a[0].v.i) : NULL, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_mark_dirty = { "pak_note_mark_dirty", 0x800A2504u, "iii", 'v', 32, pp_thunk_pak_note_mark_dirty, 'o' };
