/*
 * nat_data_section.h -- the boot loader of the data sections into the native model.
 *
 * nat_load_data_section reads the bytes of one data section of a boot image (big-endian, the section's own bytes, n of them, loaded at
 * section->vram) as the byte model of the roots that lie in it: every root and untyped run of the model inside [vram, vram + n) takes its
 * first value from those bytes (a pointer word becomes the root, member or record it names; a function word the listed callback). It
 * replaces writing the section into a memory image and importing it (no live view, no attach). Implemented in nat_data_section.c.
 */
#ifndef NAT_DATA_SECTION_H
#define NAT_DATA_SECTION_H
#include "native/types.h"
#include "core.h"

void nat_load_data_section(const GcResEntry *section, const u8 *bytes, u32 n);

#endif
