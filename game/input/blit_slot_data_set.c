/*
 * blit_slot_data_set — updates the state, colour and mode of a sprite slot.
 *
 * Unless the slot's hidden byte is 2: hidden = (state != 0); the colour = `color` when it is not negative; the mode = `mode` when it is
 * not 0xFFFF.
 *
 * ROM: 0x80094DB0 (80 bytes)
 */
#include "native/types.h"
#include "input/blit_slot.h"

void blit_slot_data_set(s32 slot, s32 state, s32 color, u16 mode)
{
    ui_sprites_t *s = blit_slot_sprite(slot);
    input_buffer_t *b;
    if ((s8)s->hidden != 2) {
        s->hidden = (s8)(state != 0);
        b = blit_slot_buffer(slot);   /* after the store: past the table the two views share the bytes (blit_slot.h) */
        if (color >= 0) {
            b->color = (u8)color;
        }
        if (mode != 65535) {
            b->mode = (s16)mode;
        }
    }
}
