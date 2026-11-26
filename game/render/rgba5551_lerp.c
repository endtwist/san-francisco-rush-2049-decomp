/*
 * rgba5551_lerp — blends two RGBA5551 colours by a ratio of 0..255.
 *
 * Ratio 0 returns the left colour unchanged and 255 or more returns the right
 * one. In between, each of red, green and blue is computed in place as
 * (left * (255 - ratio) + right * ratio) >> 8 and masked back to its field;
 * the result always has the alpha bit set. Because the weights add up to 255
 * and the shift is 8, blended colours come out very slightly darker.
 *
 * ROM: 0x800B0EA0 (192 bytes)
 */
#include "pp_rt.h"

#define RGBA5551_RED 0xF800u
#define RGBA5551_GREEN 0x07C0u
#define RGBA5551_BLUE 0x003Eu
#define RGBA5551_ALPHA 0x0001u
#define RATIO_FULL 255

/* one colour field of the blend, still at its place in the 16-bit word (the ROM shifts the signed sum) */
static u32 blend_field(u32 left, u32 right, u32 mask, u32 left_weight, u32 right_weight)
{
    return (u32)((s32)((left & mask) * left_weight + (right & mask) * right_weight) >> 8) & mask;
}

u32 pp_rgba5551_lerp(s32 ratio, u32 left, u32 right)
{
    u32 inverse;

    if (ratio == 0)
        return left;
    if (ratio >= RATIO_FULL)
        return right;
    inverse = (u32)(RATIO_FULL - ratio);
    return blend_field(left, right, RGBA5551_RED, inverse, (u32)ratio)
         | blend_field(left, right, RGBA5551_GREEN, inverse, (u32)ratio)
         | blend_field(left, right, RGBA5551_BLUE, inverse, (u32)ratio)
         | RGBA5551_ALPHA;
}
