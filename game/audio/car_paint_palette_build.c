/*
 * car_paint_palette_build — builds the 256-colour palette of a car part.
 *
 * For car slot `index` it sets the slot's ready flag, fetches the 256-colour palette named "C<palette + 1>PALETTE" and copies it into a
 * temporary buffer. If `first` is 0 colours 1..31 are replaced by grey ramps from the red channel brightened by 25%; likewise colours 33..63
 * when `second` is 0. Colours 32, 64 and 96 are set to the entries `first`, `second` and `third` of paint_colors_rgba5551, and the 31, 31 and 30
 * colours after them to ramps from that colour toward black (rgba5551_lerp, steps of 8 out of 255). The result is copied over the palette data
 * of the slot's record in car_model_slots and the record (a palette record: its colors are the slot's data) is stored in the palette member of the
 * slot's two scene nodes. The heap block of the
 * buffer is freed under the heap lock.
 *
 * The palette is edited in a local array; the heap block the original allocates for it is still taken and freed, because the allocator's state
 * decides the addresses of later blocks.
 *
 * ROM: 0x800B10D4 (1248 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "native/nat_host.h"
#include "native/nat_thunk.h"
#include "native/loaders/nl_objs.h"

_Static_assert(sizeof(CarModelBuf) == 512, "CarModelBuf is the 256-colour palette");

u32 pp_heap_alloc(Heap *heap, u32 size);                               /* memory/heap_alloc.c */
void pp_heap_free_locked(void *payload);                                 /* memory/heap_free_locked.c */
void *pp_res_palette_find(const char *name, u16 *out, s8 lo, s8 hi);   /* audio/res_palette_find.c */

/* the name of a car palette: "C<n>PALETTE" */
static const char palette_name_format[] = "C%dPALETTE";

/* a palette as the 256 u16 colours of its record, in the order of the file (the record's members follow each other without padding) */
static u16 *colors_of(CarModelBuf *b)
{
    return (u16 *)b;
}

/* Blends two RGBA5551 colours by ratio / 255 per channel; the result has the alpha bit set. Ratio 0 returns left and 255 or more returns right. */
static u32 pp_rgba5551_lerp(s32 ratio, u32 left, u32 right)
{
    u32 inverse;
    u32 red;
    u32 green;
    u32 blue;
    if (ratio == 0)
        return left;
    if (ratio >= 255)
        return right;
    inverse = 255u - (u32)ratio;
    red = (u32)(((s32)((left & 63488) * inverse + (right & 63488) * (u32)ratio) >> 8) & 63488);
    green = (u32)(((s32)((left & 1984) * inverse + (right & 1984) * (u32)ratio) >> 8) & 1984);
    blue = (u32)(((s32)((left & 62) * inverse + (right & 62) * (u32)ratio) >> 8) & 62);
    return red | green | blue | 1;
}

/* the grey ramp of a colour: the red channel (as the game reads it, 7 bits) brightened by 25% and clamped, set in all three channels */
static u16 grey_of(u16 color)
{
    s32 value = pp_f2i_s32((f32)(((color >> 11) & 127) << 3) * 1.25f);
    if (value > 255)
        value = 255;
    return (u16)(((value << 8) & 63488) | ((value << 3) & 1984) | ((value >> 2) & 62) | 1);
}

/* Sets the ready flag of slot `index`. The flags are one run of bytes: car_model_slot_ready holds the first eight and the run goes on through the records
 * of car_model_slots (24 bytes each, the flag members first, then bytes no member holds, then the palette handle), so an index of 8 or more is a byte of
 * those records, written where the run puts it (a slot of the cars of a race, up to 28, reaches the second record's palette handle). A byte the model
 * does not map has no member to write: it is written through the state's residue (nt_wr8). An index outside the records is a fault. */
#define READY_RECORD_N64 24
#define READY_RECORD_COUNT (s32)(sizeof car_model_lead_slots / sizeof car_model_lead_slots[0] + 1 + sizeof car_model_slots / sizeof car_model_slots[0])   /* the two lead records, the record before car 0 (language, pad words), the 52 car slots */
static void ready_flag_set(s32 index)
{
    if (index >= 0 && index < 8) {
        car_model_slot_ready[index] = 1;
        return;
    }
    if (index < 0 || index >= 8 + READY_RECORD_N64 * READY_RECORD_COUNT)
        pp_fault("car_paint_palette_build: slot index outside the flag run", (u32)index);
    nt_wr8(nat_map_n64(car_model_slot_ready) + (u32)index, 1);
}

/* The palette the file holds (NlPalette.colors, big-endian halfwords) is read into a local array, the colours are changed there, and the
 * result is copied into the slot's palette record. */
void pp_car_paint_palette_build(s16 index, s16 palette, u8 first, u8 second, u8 third)
{
    u32 buffer;
    u16 colors[256];
    CarModelSlot *slot;
    const NlPalette *entry;
    char name[32];
    u16 id;
    u32 cursor;
    s32 i;
    s32 ratio;
    u32 first_color;
    u32 second_color;
    u32 third_color;
    ready_flag_set(index);
    buffer = pp_heap_alloc(NULL, 512);
    memset(name, 0, sizeof name);
    nat_sprintf(name, palette_name_format, palette + 1);
    entry = (const NlPalette *)pp_res_palette_find(name, &id, 0, (s8)(lang.language - 1));
    if (entry == NULL)
        pp_fault("car_paint_palette_build: palette not found", (u32)palette);
    for (i = 0; i < 256; i++)
        colors[i] = nat_be16(entry->colors, 2u * (u32)i);
    if (first == 0) {
        for (i = 1; i < 32; i++)
            colors[i] = grey_of(colors[i]);
    } else if (second == 0) {
        for (i = 33; i < 64; i++)
            colors[i] = grey_of(colors[i]);
    }
    first_color = NAT_AT(paint_colors_rgba5551, first);
    second_color = NAT_AT(paint_colors_rgba5551, second);
    third_color = NAT_AT(paint_colors_rgba5551, third);
    colors[32] = (u16)first_color;
    for (ratio = 0, cursor = 33; ratio < 248; ratio = ratio + 8)
        colors[cursor++] = (u16)pp_rgba5551_lerp(ratio, first_color, 1);
    colors[64] = (u16)second_color;
    for (ratio = 0, cursor = 65; ratio < 248; ratio = ratio + 8)
        colors[cursor++] = (u16)pp_rgba5551_lerp(ratio, second_color, 1);
    colors[96] = (u16)third_color;
    for (ratio = 0, cursor = 97; ratio < 240; ratio = ratio + 8)
        colors[cursor++] = (u16)pp_rgba5551_lerp(ratio, third_color, 1);
    slot = &NAT_AT(car_model_slots, index);
    memcpy(colors_of(slot->data), colors, 512);
    pp_heap_free_locked(nat_map_host(buffer));
    NAT_AT(models, (s16)NAT_AT(car_part_slots, index).model_nodes[0]).pal = &slot->palette;
    NAT_AT(models, (s16)NAT_AT(car_part_slots, index).companion_node_a).pal = &slot->palette;
}
