/*
 * blit_slot.h -- the draw slot a blit's render_slot names, for UpdateBlit and the four slot setters (blit_slot_crop_set, blit_slot_data_set,
 * blit_slot_flip_flag_set, blit_slot_callback_flag_set).
 *
 * The draw slots are the 200 entries of 32 bytes at the original's 0x80140BF0, two views of the same bytes in the model: input_buffer (image,
 * texture or draw function, model, position, size, colour, mode, crop) and ui_sprites (the flag byte +0x15 and the hidden byte +0x16). The original
 * forms the address slot * 32 + base with no bound: ZOID_AddBlit returns -1 when all 200 slots are in use, NewBlit stores it as render_slot 0xFFFF,
 * and UpdateBlit and the setters then read and write the 32 bytes at the original's 0x80340BD0, which lie in the default heap's arena. A slot of the table is its
 * entry; a slot past it is the record of that type over the heap bytes its address names (nat_heap_view: the bytes the original reads and writes
 * there); an address past the table that lies in no heap names a global the model keeps as another record, which no render_slot reaches
 * (NewBlit's ZOID_AddBlit result is 0..199 or 0xFFFF), a fault.
 *
 * A view over heap bytes is taken again for each access: input_buffer and ui_sprites share the bytes, and asking for one makes the other dormant.
 *
 * ROM: none (helpers)
 */
#ifndef BLIT_SLOT_H
#define BLIT_SLOT_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_heap.h"
#include "pp_rt.h"

#define BLIT_SLOTS 200u
#define BLIT_SLOT_BYTES 32u   /* the original's stride of the draw slot table */

/* the heap place of draw slot `slot` past the table (the original's slot * 32 + base, 32-bit arithmetic as the MIPS addu) */
static inline void *blit_slot_heap_place(s32 slot)
{
    u32 base, word;
    const Heap *h;
    unsigned i;

    if (!nat_root_origin(input_buffer, &base))
        pp_fault("blit slot: the draw slot table has no origin", (u32)slot);
    word = base + (u32)slot * BLIT_SLOT_BYTES;
    for (i = 0; (h = nat_heap_nth(i)) != NULL; i++)
        if (word >= h->origin && word - h->origin + BLIT_SLOT_BYTES <= nat_heap_end_pos(h))
            return nat_heap_place((Heap *)h, word - h->origin);
    pp_fault("blit slot: a slot past the table names no heap bytes", word);
    return NULL;
}

/* the image / texture / position / colour / crop view of draw slot `slot` */
static inline input_buffer_t *blit_slot_buffer(s32 slot)
{
    if ((u32)slot < BLIT_SLOTS)
        return &input_buffer[slot];
    return (input_buffer_t *)nat_heap_view(NAT_SID_input_buffer_t, blit_slot_heap_place(slot), 0);
}

/* the flag / hidden view of draw slot `slot` */
static inline ui_sprites_t *blit_slot_sprite(s32 slot)
{
    if ((u32)slot < BLIT_SLOTS)
        return &ui_sprites[slot];
    return (ui_sprites_t *)nat_heap_view(NAT_SID_ui_sprites_t, blit_slot_heap_place(slot), 0);
}

#endif
