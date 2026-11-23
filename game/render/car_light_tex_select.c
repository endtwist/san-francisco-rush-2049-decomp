/*
 * car_light_tex_select — chooses the eight 16-bit values of a car light object.
 *
 * in+8 is the car index; the light object comes from the table at 0x8013FEF4
 * (24 bytes each). The eight u16 values at object+320 are copied from one of
 * three tables: 0x8011B57C or 0x8011B58C when the light is off (flag 0 or the
 * car's flags lack bit 0x1000 or have bit 0x10), 0x8011B58C or 0x8011B59C when
 * on. The second of each pair is used when the byte at 0x8014978C is 3 or 5.
 *
 * ROM: 0x8008BEA4 (464 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "car_native.h"

void car_light_tex_select(const CarSlot *slot, s16 flag);

/* Copies one of the three light texture tables into the light object of the car `slot` belongs to (slot->index): the off tables when `flag` is
 * 0 or the car's light bit (0x1000) is clear or its 0x10 bit is set, the on tables otherwise; tracks 3 and 5 take the second table of the pair. */
void car_light_tex_select(const CarSlot *slot, s16 flag)
{
    static const u16 *const tables[3] = { car_light_vals_unlit_std, car_light_tex_mid, car_light_vals_lit_track35 };
    s32 car = slot->index;
    u32 car_flags = NAT_AT(game_car, car).flags;
    int lit = (car_flags & 4096) != 0 && (car_flags & 16) == 0;
    CarModelBuf *light = NAT_AT(car_model_slots, car + 3).data;
    int night = track_index == 3 || track_index == 5;
    const u16 *table = tables[(flag == 0 || !lit ? 0 : 1) + (night ? 1 : 0)];
    /* the ROM does not test for a car whose light entry has no object: it stores through address 0 + 320, which is low memory (car_light_null_vals) */
    u16 *v = light != NULL ? light->v : car_light_null_vals;
    s32 k;

    for (k = 0; k < 8; k++)
        v[k] = table[k];
}
