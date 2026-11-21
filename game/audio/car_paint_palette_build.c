/*
 * car_paint_palette_build — builds the 256-colour palette of a car part (the name does
 * not match).
 *
 * Despite the name nothing is unloaded. For car slot `index` it sets the byte
 * 0x8013FE90[index], fetches the 256-colour palette named with `palette + 1`
 * (format string 0x80123498) and copies it into a temporary buffer. If `first`
 * is 0 colours 1..31 are replaced by grey ramps from the red channel brightened
 * by 25%; likewise colours 33..63 when `second` is 0. Colours 32, 64 and 96 are
 * set to the entries `first`, `second` and `third` of the colour table at
 * 0x8013F300, and the 31, 31 and 30 colours after them to ramps from that colour
 * toward black (rgba5551_lerp, steps of 8 out of 255). The result is copied over
 * the slot's palette data (descriptor 0x8013FEE0 + index * 24, data at +20) and
 * the descriptor is stored in the palette word of the slot's two scene nodes.
 * The buffer is freed under the lock 0x80152770.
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
#include "native/loaders/nl_objs.h"

_Static_assert(sizeof(CarModelBuf) == 512, "CarModelBuf is the 256-colour palette");

void pp_car_paint_palette_build(s16 index, s16 palette, u8 first, u8 second, u8 third);
u32 pp_heap_alloc(Heap *heap, u32 size);                               /* memory/heap_alloc.c */
void pp_heap_free_locked(u32 address);                                 /* memory/heap_free_locked.c */
void *pp_res_palette_find(const char *name, u16 *out, s8 lo, s8 hi);   /* audio/res_palette_find.c */

/* The format of the palette name: the game keeps it as big-endian words of arr_80123418 from word 32 on; here its bytes in order. */
static void palette_format(char *dst, u32 size)
{
    u32 i;
    for (i = 0; i + 1 < size && i / 4 + 32 < sizeof arr_80123418 / sizeof arr_80123418[0]; i++) {
        dst[i] = (char)(arr_80123418[32 + i / 4] >> (24 - 8 * (i % 4)));
        if (dst[i] == 0)
            return;
    }
    dst[i] = 0;
}

/* a palette as the 256 u16 colours of its buffer, in the order of the file (the record's members follow each other without padding) */
static u16 *colors_of(CarModelBuf *b)
{
    return (u16 *)b;
}

/* Blends two RGBA5551 colours by ratio / 255 per channel; the result has the alpha bit set. Ratio 0 returns left and 255 or more returns right (ROM 0x800B0EA0). */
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

/* The byte 0x8013FE90[index] of the original: the model holds eight of them (arr_8013FE90); the slots above run into the first slot record of
 * car_model_slots (0x8013FE98), whose first two bytes are its members flag and flag1. A byte further on has no member (nothing reads it). */
static void ready_flag_set(s32 index)
{
    if (index >= 0 && index < 8)
        arr_8013FE90[index] = 1;
    else if (index == 8)
        car_model_slots[0].flag = 1;
    else if (index == 9)
        car_model_slots[0].flag1 = 1;
    else if (index < 0)
        pp_fault("car_paint_palette_build: slot index below the table", (u32)index);
}

/* car_paint_palette_build @ 0x800B10D4. The temporary buffer is a heap block (the allocator's answer) that the model holds as a CarModelBuf
 * record; the palette the file holds (NlPalette.colors, big-endian halfwords) is read into it, the colours are changed here, and the result is
 * copied into the slot's palette record. The block is freed under the heap lock. */
void pp_car_paint_palette_build(s16 index, s16 palette, u8 first, u8 second, u8 third)
{
    u32 buffer;
    CarModelBuf *colors_buf;
    u16 *colors;
    CarModelSlot *slot;
    const NlPalette *entry;
    char format[32];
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
    colors_buf = (CarModelBuf *)nat_obj_at(NAT_SID_CarModelBuf, buffer);
    colors = colors_of(colors_buf);
    memset(name, 0, sizeof name);
    palette_format(format, sizeof format);
    nat_sprintf(name, format, palette + 1);
    nat_local_addr(name, sizeof name);
    entry = (const NlPalette *)pp_res_palette_find(name, &id, 0, (s8)(lang.unk_0_0 - 1));
    nat_local_release(name);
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
    first_color = NAT_AT(arr_8013F300, first);
    second_color = NAT_AT(arr_8013F300, second);
    third_color = NAT_AT(arr_8013F300, third);
    colors[32] = (u16)first_color;
    for (ratio = 0, cursor = 33; ratio < 248; ratio = ratio + 8)
        colors[cursor++] = (u16)pp_rgba5551_lerp(ratio, first_color, 1);
    colors[64] = (u16)second_color;
    for (ratio = 0, cursor = 65; ratio < 248; ratio = ratio + 8)
        colors[cursor++] = (u16)pp_rgba5551_lerp(ratio, second_color, 1);
    colors[96] = (u16)third_color;
    for (ratio = 0, cursor = 97; ratio < 240; ratio = ratio + 8)
        colors[cursor++] = (u16)pp_rgba5551_lerp(ratio, third_color, 1);
    slot = &NAT_AT(car_model_slots, index + 3);          /* the table starts at slot -3 */
    memcpy(colors_of(slot->data), colors, 512);
    pp_heap_free_locked(buffer);
    NAT_AT(models, (s16)NAT_AT(car_part_slots, index).id_0[0]).pal = (NlPalette *)slot;
    NAT_AT(models, (s16)NAT_AT(car_part_slots, index).body_10).pal = (NlPalette *)slot;
}

PPRet pp_thunk_car_paint_palette_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_paint_palette_build((s16)a[0].v.i, (s16)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, (u8)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_car_paint_palette_build = { "car_paint_palette_build", 0x800B10D4u, "iiiii", 'v', 32, pp_thunk_car_paint_palette_build, 'g' };
