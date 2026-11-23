/*
 * pak_note_mark_dirty — marks a range of a note image as modified.
 *
 * Does nothing for a null handle. Otherwise sets the dirty bits of the range with pak_dirty_mark, then sets the file entry's
 * modified flag and the port's active flag so the next flush writes it back. The range is given as a pointer into the image's
 * data block (or, for pak_note_mark_dirty_member, as a member of the profile block). A port outside the four records or a file
 * outside the 16 entries is a fault.
 *
 * dc-inline: 0x800A1DD4   (pak_dirty_mark is a native function called directly)
 * ROM: 0x800A2504 (188 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void pak_dirty_mark(PakNoteHandle *h, u32 addr, u32 len, s32 set);
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
void pak_note_mark_dirty_at(PakNoteHandle *h, u32 addr, u32 size);
void pak_note_mark_dirty_member(PakNoteHandle *h, const ProfileBlock *block, const void *member, u32 size);

/* Marks `size` bytes of the profile note image from the member of the data block `block` that `member` points at. */
void pak_note_mark_dirty_member(PakNoteHandle *h, const ProfileBlock *block, const void *member, u32 size)
{
    u32 offset;

    if (h == NULL) {
        return;
    }
    offset = (u32)((const u8 *)member - (const u8 *)block);
    if (offset > sizeof(ProfileBlock) || size > sizeof(ProfileBlock) - offset) {
        pp_fault("pak_note_mark_dirty_member: range outside the profile block", offset);
    }
    pak_note_mark_dirty_at(h, nat_peek_u32((u32)h->note->enabled) + offset, size);
}

/* Marks `size` bytes of the note image from the typed member `range` points at (a member of the data block the image holds). */
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size)
{
    if (h == NULL) {
        return;
    }
    pak_note_mark_dirty_at(h, nat_map_n64(range), size);
}

/* The same, by the image address of the range. */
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
