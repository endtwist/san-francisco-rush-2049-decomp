/*
 * blit_slot.h -- the draw slot a blit's render_slot names, for UpdateBlit and the four slot setters (blit_slot_crop_set, blit_slot_data_set,
 * blit_slot_flip_flag_set, blit_slot_callback_flag_set).
 *
 * The draw slots are the 200 entries of 32 bytes at the original's 0x80140BF0, two views of the same bytes in the model: input_buffer (image,
 * texture or draw function, model, position, size, colour, mode, crop) and ui_sprites (the flag byte +0x15 and the hidden byte +0x16). The original
 * forms the address slot * 32 + base with no bound: ZOID_AddBlit returns -1 when all 200 slots are in use, NewBlit stores it as render_slot 0xFFFF,
 * and UpdateBlit and the setters then read and write the 32 bytes at the original's 0x80340BD0, which lie in the default heap's arena. A slot past the table is
 * the element of that type its address names (ARRAY_AT: the heap view over those bytes), taken again for each access: input_buffer and ui_sprites
 * share the bytes.
 *
 * ROM: none (helpers)
 */
#ifndef BLIT_SLOT_H
#define BLIT_SLOT_H
#include "native/types.h"
#include "native/layout.h"
#include "native/array_bounds.h"

/* the image / texture / position / colour / crop view of draw slot `slot` */
static inline input_buffer_t *blit_slot_buffer(s32 slot) { return &ARRAY_AT(input_buffer, slot); }

/* the flag / hidden view of draw slot `slot` */
static inline ui_sprites_t *blit_slot_sprite(s32 slot) { return &ARRAY_AT(ui_sprites, slot); }

#endif
