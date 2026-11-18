/*
 * movcoll_rotate — rotates the moving-collision items of one object.
 *
 * Takes a tag, an origin vector and two 3x3 matrices. For every item in the
 * moving-collision table (word at 0x801525EC, 32-byte items, count at 0x8015267C)
 * with that tag: the item's rest-pose face matrix (nine s16 at 2^-14) is
 * multiplied by both matrices and stored in the output record (0x801497F8, 24 bytes
 * per record) as nine s16 scaled by 16384; the item's rest vertex (position s16 with
 * 5-bit fractions, 1/32 units) is moved relative to the origin through both
 * matrices and stored back into the vertex table (word at 0x8015201C, 8 bytes per
 * vertex).
 *
 * ROM: 0x800BF838 (944 bytes)  movcoll_rotate
 * ROM: 0x800AD650 (228 bytes)  trk_poly_mat
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

void pp_movcoll_rotate(s32 tag, u32 origin, u32 m1, u32 m2);
static void pp_trk_poly_mat(u32 p, u32 o);

void pp_movcoll_rotate(s32 tag, u32 origin, u32 m1, u32 m2)
{
    PP_FRAME(_fp, 112);
    {
        s32 unused0;
        s32 unused1;
        s32 unused2;
        u32 item;
        u32 out;
        u32 pt;
        u32 i;
        s32 count;
        count = 0;
        item = LD(movcoll_items);
        for (i = 0; i < LD(movcoll_item_count); i++, ({ u32 _o = item; item += 32u; _o; }))
            {
                if (tag == LDR(heap_80097798_160512, item, tag))
                    {
                        count++;
                        pp_trk_poly_mat(item + 4 /*Item.rot*/, _fp + 36);
                        mat3_mul(m1, _fp + 36, _fp + 72);
                        mat3_mul(m2, _fp + 72, _fp + 36);
                        out = LD(g_g_polys) + LDR(heap_80097798_160512, item, matrix) * 24u + 4 /*OutMatrix.rot*/;
                        pp_st_s16(out + 0 * 2u, pp_f2i_s16(pp_ld_f32(_fp + 36 + 0 * 12u + 0 * 4u) * 16384.0f));
                        pp_st_s16(out + 1 * 2u, pp_f2i_s16(pp_ld_f32(_fp + 36 + 0 * 12u + 1 * 4u) * 16384.0f));
                        pp_st_s16(out + 2 * 2u, pp_f2i_s16(pp_ld_f32(_fp + 36 + 0 * 12u + 2 * 4u) * 16384.0f));
                        pp_st_s16(out + 3 * 2u, pp_f2i_s16(pp_ld_f32(_fp + 36 + 1 * 12u + 0 * 4u) * 16384.0f));
                        pp_st_s16(out + 4 * 2u, pp_f2i_s16(pp_ld_f32(_fp + 36 + 1 * 12u + 1 * 4u) * 16384.0f));
                        pp_st_s16(out + 5 * 2u, pp_f2i_s16(pp_ld_f32(_fp + 36 + 1 * 12u + 2 * 4u) * 16384.0f));
                        pp_st_s16(out + 6 * 2u, pp_f2i_s16(pp_ld_f32(_fp + 36 + 2 * 12u + 0 * 4u) * 16384.0f));
                        pp_st_s16(out + 7 * 2u, pp_f2i_s16(pp_ld_f32(_fp + 36 + 2 * 12u + 1 * 4u) * 16384.0f));
                        pp_st_s16(out + 8 * 2u, pp_f2i_s16(pp_ld_f32(_fp + 36 + 2 * 12u + 2 * 4u) * 16384.0f));
                        pp_st_f32(_fp + 12 + 0 * 4u, (f32)((pp_ld_s16(item + 24 /*Item.pos*/ + 0 * 2u) << 5) + ((LDR(heap_80097798_160512, item, frac) & 31744) >> 10)) * 0.03125f);
                        pp_st_f32(_fp + 12 + 1 * 4u, (f32)((pp_ld_s16(item + 24 /*Item.pos*/ + 1 * 2u) << 5) + ((LDR(heap_80097798_160512, item, frac) & 992) >> 5)) * 0.03125f);
                        pp_st_f32(_fp + 12 + 2 * 4u, (f32)((pp_ld_s16(item + 24 /*Item.pos*/ + 2 * 2u) << 5) + (LDR(heap_80097798_160512, item, frac) & 31)) * 0.03125f);
                        pp_st_f32(_fp + 24 + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u) - pp_ld_f32(origin + 0 * 4u));
                        pp_st_f32(_fp + 24 + 1 * 4u, pp_ld_f32(_fp + 12 + 1 * 4u) - pp_ld_f32(origin + 1 * 4u));
                        pp_st_f32(_fp + 24 + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u) - pp_ld_f32(origin + 2 * 4u));
                        vec3_mul_mat3(_fp + 24, _fp + 12, m1);
                        vec3_mul_mat3(_fp + 12, _fp + 24, m2);
                        {
                            pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(_fp + 24 + 0 * 4u) + pp_ld_f32(origin + 0 * 4u));
                            pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(_fp + 24 + 1 * 4u) + pp_ld_f32(origin + 1 * 4u));
                            pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(_fp + 24 + 2 * 4u) + pp_ld_f32(origin + 2 * 4u));
                        }
                        ;
                        pp_st_s32(_fp + 0 + 0 * 4u, pp_f2i_s32(pp_ld_f32(_fp + 12 + 0 * 4u) * 32.0f));
                        pp_st_s32(_fp + 0 + 1 * 4u, pp_f2i_s32(pp_ld_f32(_fp + 12 + 1 * 4u) * 32.0f));
                        pp_st_s32(_fp + 0 + 2 * 4u, pp_f2i_s32(pp_ld_f32(_fp + 12 + 2 * 4u) * 32.0f));
                        pt = LD(g_g_verts) + LDR(heap_80097798_160512, item, point) * 8u;
                        pp_st_u16(pt + 6 /*OutPoint.frac*/, (u16)(((pp_ld_s32(_fp + 0 + 0 * 4u) & 31) << 10) + ((pp_ld_s32(_fp + 0 + 1 * 4u) & 31) << 5) + (pp_ld_s32(_fp + 0 + 2 * 4u) & 31)));
                        pp_st_s16(pt + 0 /*OutPoint.pos*/ + 0 * 2u, (s16)(pp_ld_s32(_fp + 0 + 0 * 4u) >> 5));
                        pp_st_s16(pt + 0 /*OutPoint.pos*/ + 1 * 2u, (s16)(pp_ld_s32(_fp + 0 + 1 * 4u) >> 5));
                        pp_st_s16(pt + 0 /*OutPoint.pos*/ + 2 * 2u, (s16)(pp_ld_s32(_fp + 0 + 2 * 4u) >> 5));
                    }
            }
        if (count == 0)
            {
            }
    }
}

PPRet pp_thunk_movcoll_rotate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_movcoll_rotate((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_movcoll_rotate = { "movcoll_rotate", 0x800BF838u, "iiii", 'v', 32, pp_thunk_movcoll_rotate, 'g' };

static
void pp_trk_poly_mat(u32 p, u32 o)
{
    {
        pp_st_f32(o + 0 * 4u, (f32)pp_ld_s16(p + 0 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 1 * 4u, (f32)pp_ld_s16(p + 1 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 2 * 4u, (f32)pp_ld_s16(p + 2 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 3 * 4u, (f32)pp_ld_s16(p + 3 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 4 * 4u, (f32)pp_ld_s16(p + 4 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 5 * 4u, (f32)pp_ld_s16(p + 5 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 6 * 4u, (f32)pp_ld_s16(p + 6 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 7 * 4u, (f32)pp_ld_s16(p + 7 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 8 * 4u, (f32)pp_ld_s16(p + 8 * 2u) * 6.1035156e-5f);
    }
}
