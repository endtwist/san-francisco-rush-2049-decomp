/*
 * pak_note_mark_dirty — marks a range of a note image as modified.
 *
 * Does nothing for a null handle. Otherwise sets the dirty bits of the range with pak_dirty_mark, then sets the file entry's
 * modified flag and the port's active flag so the next flush writes it back. The range is given as a pointer to a member of the record the image
 * holds (pp_pak_note_mark_dirty), as a member of the profile block (pak_note_mark_dirty_member), as an offset in the profile block
 * (pak_note_mark_dirty_block) or as an offset in the image (pak_note_mark_dirty_offset). A port outside the four records or a file outside the 16 entries is a fault.
 *
 * ROM: 0x800A2504 (188 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "save/pak_note_image.h"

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
    pak_note_mark_dirty_offset(h, offset, size);
}

/* Marks `size` bytes of the note image from offset `off` of the data block `block` (the image's record): the original's range is block + off with
 * no bound, so its offset in the image is the block's plus off, past the block too. */
void pak_note_mark_dirty_block(PakNoteHandle *h, const ProfileBlock *block, u32 off, u32 size)
{
    if (h == NULL) {
        return;
    }
    pak_note_mark_dirty_offset(h, pak_note_image_offset(h->note, block) + off, size);
}

/* Marks `size` bytes of the note image from the typed member `range` points at (a member of the record the image holds). */
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size)
{
    if (h == NULL) {
        return;
    }
    pak_note_mark_dirty_offset(h, pak_note_image_offset(h->note, range), size);
}

/* The same, by the offset of the range in the image. */
void pak_note_mark_dirty_offset(PakNoteHandle *h, u32 offset, u32 size)
{
    const PakNote *n;

    if (h == NULL) {
        return;
    }
    n = h->note;
    pak_dirty_mark(h, offset, size, 1);
    ARRAY_AT(ARRAY_AT(paks, n->port).file_on, n->file) = 1;
    ARRAY_AT(paks, n->port).active = 1;
}
