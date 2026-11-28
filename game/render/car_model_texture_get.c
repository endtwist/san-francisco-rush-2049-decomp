/*
 * car_model_texture_get — returns the texture id of a car's model.
 *
 * For kind 13 it returns the fixed entry texframes[157], otherwise the u16
 * entry of the table texframes for player * 3.
 *
 * ROM: 0x80092B80 (72 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

u16 car_model_texture_get(s16 car, u8 part)
{
    if (part == 13)
        return texframes[157].res_id;
    return ARRAY_AT(texframes, car * 3).res_id;
}
