/*
 * pak_note_image.h -- the image of a Controller Pak note as the save functions reach it: by offset in the note, never by address.
 *
 * The image is the heap payload of PakNote.image_handle: the file bytes [0, length) (read as the note's record: a ProfileBlock or a ghost block),
 * then the dirty bitmap, paks[port].file_bitmap[file] bytes, one bit per 32-byte block of the file. The byte model of the image (the bitmap, the
 * file bytes of the record, the file offset of a member of it) is the native model's.
 *
 * ROM: none (C helper)
 */
#ifndef PAK_NOTE_IMAGE_H
#define PAK_NOTE_IMAGE_H
#include "native/types.h"

u8 *pak_note_dirty_bitmap(PakNote *note);                                    /* the dirty bitmap behind the file bytes */
void pak_note_image_get(PakNote *note, u32 off, u8 *dst, u32 len);           /* bytes [off, off + len) of the image */
void pak_note_image_put(PakNote *note, u32 off, const u8 *src, u32 len);     /* the same, written into the image */
u32 pak_note_image_offset(PakNote *note, const void *member);                /* the file offset of a member of the image's record */

/* The ghost block of a ghost note or record: the 88-byte header (GhostHeader), then the stream bytes to the end of the heap block (the deflated
 * samples, GhostHeader.bytes of them, and what the block holds past them): the stream of a block, by the native model. */
u8 *ghost_stream(GhostHeader *block);

/* the save side: save/pak_dirty_mark.c, pak_dirty_next.c, pak_note_mark_dirty.c */
void pak_dirty_mark(PakNoteHandle *h, u32 off, u32 len, s32 set);
s32 pak_dirty_next(PakNoteHandle *h, u32 *len, u32 *off);
void pak_note_mark_dirty_offset(PakNoteHandle *h, u32 offset, u32 size);
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
void pak_note_mark_dirty_member(PakNoteHandle *h, const ProfileBlock *block, const void *member, u32 size);
#endif
