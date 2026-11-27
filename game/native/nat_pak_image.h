/*
 * nat_pak_image.h -- the image of a Controller Pak note as the save functions reach it: by offset in the note, never by address.
 *
 * The image is the heap payload of PakNote.image_handle: the note's file bytes [0, length), which the save code reads as the note's record (a
 * ProfileBlock, whose native layout is the file layout, or a ghost block), then the dirty bitmap of the file entry: paks[port].file_bitmap[file] bytes,
 * one bit per 32-byte block of the file. Defined in nat_res_typed.c.
 */
#ifndef NAT_PAK_IMAGE_H
#define NAT_PAK_IMAGE_H
#include "native/types.h"

u8 *pak_note_dirty_bitmap(PakNote *note);                                    /* the dirty bitmap behind the file bytes */
void pak_note_image_get(PakNote *note, u32 off, u8 *dst, u32 len);           /* bytes [off, off + len) of the image (file bytes, then the bitmap) */
void pak_note_image_put(PakNote *note, u32 off, const u8 *src, u32 len);     /* the same, written into the image */
u32 pak_note_image_offset(PakNote *note, const void *member);                /* the file offset of a member of the image's record */
#endif
