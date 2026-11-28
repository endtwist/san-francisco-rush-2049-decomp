/*
 * nat_data_section.h -- the boot loader of the data sections into the native model.
 *
 * nat_load_data_section reads the bytes of one data section of a boot image (big-endian, the section's own bytes, n of them, loaded at
 * section->vram) as the byte model of the roots that lie in it: every root and untyped run of the model inside [vram, vram + n) takes its
 * first value from those bytes (a pointer word becomes the root, member or record it names; a function word the listed callback). It
 * replaces writing the section into a memory image and importing it (no live view, no attach). Implemented in nat_data_section.c, with the
 * power-on zeros of the roots, the zeros of a code section and the decoder's output place of a code image.
 */
#ifndef NAT_DATA_SECTION_H
#define NAT_DATA_SECTION_H
#include "native/types.h"
#include "core.h"

void nat_load_data_section(const GcResEntry *section, const u8 *bytes, u32 n);
void nat_roots_power_on(void);                            /* power-on: every root reads zeros (the console memory before the IPL3 copy) */
u32 nat_data_section_unplaced(void);                       /* pointer words of the last section that named no place of the model */
void nat_clear_code_section(const GcResEntry *section);    /* a code section's range reads zeros in the model (its code is not shipped) */
/* the decoder's output word of a code image at `offset` (0 .. image->size): a place the serializer writes as image->vram + offset */
void *nat_code_image_place(const GcResEntry *image, u32 offset);
/* harness: told the byte run that stands for a code image's places (nat_live_view.c maps it to the image's range); NULL in the game */
extern void (*nat_code_image_hook)(const GcResEntry *image, void *places, u32 size);
/* harness: told every section a load puts in place, the bytes of a data section (bytes = its n bytes) or a cleared code range (bytes = NULL): the
 * G-ram image (tools/playable/kernel_image.c) shows the shipped bytes no root, member or object holds, as the original's memory has them; NULL in the game */
extern void (*nat_section_hook)(u32 vram, const u8 *bytes, u32 n);

#endif
