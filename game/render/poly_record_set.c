/*
 * poly_record_set — fills in an 88-byte polygon record.
 *
 * Stores `count` (kept if zero), `flags` (kept if zero) and, when `indexed`, the
 * texture index `parameter` with flag 0x400. For a textured record it looks the
 * texture up (list 0x80151AE8, parameter >> 10 and & 1023, 36-byte entries) and
 * sets each vertex's s, t to the corners of the texture, honouring the texture's
 * flip flags; vertices 4-7 of the corner table (the mirrored order) are used when
 * 0x80140A04 is nonzero and the record has flag 0x80. `positions` copies
 * x, y, z from a float triple array, times 16 (flag 0x4000: x and y copied as
 * they are, z untouched), and `color` copies one colour word into every vertex.
 * A record holds up to four 20-byte vertices from +8.
 *
 * ROM: 0x8008C074 (1232 bytes)
 */
#include "pp_rt.h"

void pp_poly_record_set(u32 record, s32 count, u32 positions, u16 parameter, u32 color, u16 flags, s32 indexed);

void pp_poly_record_set(u32 record, s32 count, u32 positions, u16 parameter, u32 color, u16 flags, s32 indexed)
{
    {
        u32 texture;
        s32 i;
        s32 corner;
        if (!count)
            count = pp_ld_s16(record + 0 /*Record88.count*/);
        else
            pp_st_s16(record + 0 /*Record88.count*/, (s16)count);
        if (flags)
            pp_st_u16(record + 2 /*Record88.flags*/, flags);
        if (indexed)
            {
                pp_st_u16(record + 4 /*Record88.parameter*/, parameter);
                pp_st_u16(record + 2 /*Record88.flags*/, (u16)(pp_ld_u16(record + 2 /*Record88.flags*/) | 1024));
            }
        if (pp_ld_u16(record + 2 /*Record88.flags*/) & 1024)
            {
                texture = pp_ld_u32(0x80151AE8u + (u32)(pp_ld_u16(record + 4 /*Record88.parameter*/) >> 10) * 8u + 0 /*TextureList8.entries*/) + (u32)(pp_ld_u16(record + 4 /*Record88.parameter*/) & 1023) * 36u;
            }
        else
            texture = 0;
        for (i = 0; i < count; i++)
            {
                if (texture)
                    {
                        corner = i;
                        if (pp_ld_s8(0x80140A04u) && (pp_ld_u16(record + 2 /*Record88.flags*/) & 128))
                            corner = i + 4;
                        switch (corner)
                            {
                                case 0:
                                    if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 65536)
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, (s16)(pp_ld_u16(texture + 16 /*Texture36.width*/) << 5));
                                    else
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, (s16)((pp_ld_u16(texture + 16 /*Texture36.width*/) << 6) - 16));
                                if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 131072)
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, (s16)(pp_ld_u16(texture + 18 /*Texture36.height*/) << 5));
                                else
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, (s16)((pp_ld_u16(texture + 18 /*Texture36.height*/) << 6) - 16));
                                break;
                                case 1:
                                    if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 65536)
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, 0);
                                    else
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, (s16)((pp_ld_u16(texture + 16 /*Texture36.width*/) << 5) - 16));
                                if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 131072)
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, (s16)(pp_ld_u16(texture + 18 /*Texture36.height*/) << 5));
                                else
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, (s16)((pp_ld_u16(texture + 18 /*Texture36.height*/) << 6) - 16));
                                break;
                                case 2:
                                    if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 65536)
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, 0);
                                    else
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, (s16)((pp_ld_u16(texture + 16 /*Texture36.width*/) << 5) - 16));
                                if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 131072)
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, 0);
                                else
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, (s16)((pp_ld_u16(texture + 18 /*Texture36.height*/) << 5) - 16));
                                break;
                                case 3:
                                    if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 65536)
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, (s16)(pp_ld_u16(texture + 16 /*Texture36.width*/) << 5));
                                    else
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, (s16)((pp_ld_u16(texture + 16 /*Texture36.width*/) << 6) - 16));
                                if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 131072)
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, 0);
                                else
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, (s16)((pp_ld_u16(texture + 18 /*Texture36.height*/) << 5) - 16));
                                break;
                                case 4:
                                    if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 65536)
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, 0);
                                    else
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, (s16)((pp_ld_u16(texture + 16 /*Texture36.width*/) << 5) - 16));
                                if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 131072)
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, (s16)(pp_ld_u16(texture + 18 /*Texture36.height*/) << 5));
                                else
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, (s16)((pp_ld_u16(texture + 18 /*Texture36.height*/) << 6) - 16));
                                break;
                                case 5:
                                    if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 65536)
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, (s16)(pp_ld_u16(texture + 16 /*Texture36.width*/) << 5));
                                    else
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, (s16)((pp_ld_u16(texture + 16 /*Texture36.width*/) << 6) - 16));
                                if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 131072)
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, (s16)(pp_ld_u16(texture + 18 /*Texture36.height*/) << 5));
                                else
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, (s16)((pp_ld_u16(texture + 18 /*Texture36.height*/) << 6) - 16));
                                break;
                                case 6:
                                    if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 65536)
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, (s16)(pp_ld_u16(texture + 16 /*Texture36.width*/) << 5));
                                    else
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, (s16)((pp_ld_u16(texture + 16 /*Texture36.width*/) << 6) - 16));
                                if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 131072)
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, 0);
                                else
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, (s16)((pp_ld_u16(texture + 18 /*Texture36.height*/) << 5) - 16));
                                break;
                                case 7:
                                    if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 65536)
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, 0);
                                    else
                                        pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 12 /*Vertex20.s*/, (s16)((pp_ld_u16(texture + 16 /*Texture36.width*/) << 5) - 16));
                                if (pp_ld_u32(texture + 28 /*Texture36.flags*/) & 131072)
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, 0);
                                else
                                    pp_st_s16(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 14 /*Vertex20.t*/, (s16)((pp_ld_u16(texture + 18 /*Texture36.height*/) << 5) - 16));
                                break;
                            }
                    }
                if (positions)
                    {
                        if (pp_ld_u16(record + 2 /*Record88.flags*/) & 16384)
                            {
                                pp_st_f32(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 0 /*Vertex20.x*/, pp_ld_f32(positions + (u32)i * 12u + 0 /*Vec3.x*/));
                                pp_st_f32(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 4 /*Vertex20.y*/, pp_ld_f32(positions + (u32)i * 12u + 4 /*Vec3.y*/));
                            }
                        else
                            {
                                pp_st_f32(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 0 /*Vertex20.x*/, pp_ld_f32(positions + (u32)i * 12u + 0 /*Vec3.x*/) * 16.0f);
                                pp_st_f32(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 4 /*Vertex20.y*/, pp_ld_f32(positions + (u32)i * 12u + 4 /*Vec3.y*/) * 16.0f);
                                pp_st_f32(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 8 /*Vertex20.z*/, pp_ld_f32(positions + (u32)i * 12u + 8 /*Vec3.z*/) * 16.0f);
                            }
                    }
                if (color)
                    pp_st_u32(record + 8 /*Record88.vertices*/ + (u32)i * 20u + 16 /*Vertex20.color*/, pp_ld_u32(color));
            }
    }
}

PPRet pp_thunk_poly_record_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_poly_record_set(a[0].v.i, (s32)a[1].v.i, a[2].v.i, (u16)a[3].v.i, a[4].v.i, (u16)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_poly_record_set = { "poly_record_set", 0x8008C074u, "iiiiiii", 'v', 32, pp_thunk_poly_record_set, 'g' };
