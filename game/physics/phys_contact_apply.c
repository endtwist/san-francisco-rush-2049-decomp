/*
 * phys_contact_apply — applies one body-vs-face contact to a car.
 *
 * Takes the car and the contact record (face, face basis at +4, corner index at
 * +40, depth at +44). The car and all of its tire and body corner positions are moved out of the
 * face by depth along the face normal (matrix row 1), and bit 0x100000 is set in
 * car+2004. The velocity of the contact corner (linear plus angular x arm) is
 * brought into face space; the response there is -v times a factor k that depends on
 * the face type (types 5 and 6 and wall faces use the constants at 0x80123F58, the
 * rest 0x80123F5C), on mass (car+1472) and car+1592, and on the corner's
 * alignment with the normal for the vertical part. The result is taken back to
 * the car's frame and added to the corner's force accumulator at car+196+12*corner.
 * For faces of type 5 or 6, when that wheel's road code is 8 and the values are small
 * (under 4000), the z part goes to car+300 instead.
 *
 * ROM: 0x800C36A0 (1072 bytes)
 */
#include "pp_rt.h"

void pp_phys_contact_apply(u32 car, u32 col);

void pp_phys_contact_apply(u32 car, u32 col)
{
    PP_FRAME(_fp, 24);
    {
        s32 i;
        f32 f12;
        f32 k;
        s32 idx;
        u32 poly;
        k = pp_ld_f32(col + 44 /*CCol.k*/);
        poly = pp_ld_u32(col + 0 /*CCol.poly*/);
        idx = pp_ld_s8(0x801174C4u + (u32)pp_ld_s16(col + 40 /*CCol.idx*/) * 1u);
        pp_st_f32(_fp + 0 + 0 * 4u, k * pp_ld_f32(col + 4 /*CCol.m*/ + 3 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, k * pp_ld_f32(col + 4 /*CCol.m*/ + 4 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(col + 4 /*CCol.m*/ + 5 * 4u) * k);
        pp_st_f32(car + 556 /*CCar.f556*/ + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(car + 556 /*CCar.f556*/ + 0 * 4u));
        pp_st_f32(car + 556 /*CCar.f556*/ + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(car + 556 /*CCar.f556*/ + 1 * 4u));
        pp_st_f32(car + 556 /*CCar.f556*/ + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(car + 556 /*CCar.f556*/ + 2 * 4u));
        pp_st_f32(car + 1940 /*CCar.f1940*/ + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(car + 1940 /*CCar.f1940*/ + 0 * 4u));
        pp_st_f32(car + 1940 /*CCar.f1940*/ + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(car + 1940 /*CCar.f1940*/ + 1 * 4u));
        pp_st_f32(car + 1940 /*CCar.f1940*/ + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(car + 1940 /*CCar.f1940*/ + 2 * 4u));
        for (i = 0; i < 4; i++)
            {
                pp_st_f32(car + 628 /*CCar.B628*/ + (u32)i * 12u + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(car + 628 /*CCar.B628*/ + (u32)i * 12u + 0 * 4u));
                pp_st_f32(car + 628 /*CCar.B628*/ + (u32)i * 12u + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(car + 628 /*CCar.B628*/ + (u32)i * 12u + 1 * 4u));
                pp_st_f32(car + 628 /*CCar.B628*/ + (u32)i * 12u + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(car + 628 /*CCar.B628*/ + (u32)i * 12u + 2 * 4u));
                pp_st_f32(car + 580 /*CCar.B580*/ + (u32)i * 12u + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(car + 580 /*CCar.B580*/ + (u32)i * 12u + 0 * 4u));
                pp_st_f32(car + 580 /*CCar.B580*/ + (u32)i * 12u + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(car + 580 /*CCar.B580*/ + (u32)i * 12u + 1 * 4u));
                pp_st_f32(car + 580 /*CCar.B580*/ + (u32)i * 12u + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(car + 580 /*CCar.B580*/ + (u32)i * 12u + 2 * 4u));
            }
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(car + 244 /*CCar.A244*/ + (u32)idx * 12u + 1 * 4u) * pp_ld_f32(car + 76 /*CCar.v76*/ + 2 * 4u) - pp_ld_f32(car + 244 /*CCar.A244*/ + (u32)idx * 12u + 2 * 4u) * pp_ld_f32(car + 76 /*CCar.v76*/ + 1 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(car + 244 /*CCar.A244*/ + (u32)idx * 12u + 2 * 4u) * pp_ld_f32(car + 76 /*CCar.v76*/ + 0 * 4u) - pp_ld_f32(car + 244 /*CCar.A244*/ + (u32)idx * 12u + 0 * 4u) * pp_ld_f32(car + 76 /*CCar.v76*/ + 2 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(car + 244 /*CCar.A244*/ + (u32)idx * 12u + 0 * 4u) * pp_ld_f32(car + 76 /*CCar.v76*/ + 1 * 4u) - pp_ld_f32(car + 244 /*CCar.A244*/ + (u32)idx * 12u + 1 * 4u) * pp_ld_f32(car + 76 /*CCar.v76*/ + 0 * 4u));
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(car + 64 /*CCar.v64*/ + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(car + 64 /*CCar.v64*/ + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(car + 64 /*CCar.v64*/ + 2 * 4u));
        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(car + 748 /*CCar.mat*/));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12), pp_ai(_fp + 0), pp_ai(col + 4 /*CCol.m*/));
        pp_st_u32(car + 2004 /*CCar.flags2004*/, pp_ld_u32(car + 2004 /*CCar.flags2004*/) | 1048576);
        i = pp_ld_u16(poly + 0 /*CPoly.type*/) & 15;
        f12 = pp_ld_f32(0x80123F54u) / pp_ld_f32(car + 1472 /*CCar.f1472*/);
        if (i == 5 || (pp_ld_u16(poly + 0 /*CPoly.type*/) & 8192) || i == 6)
            {
                k = (pp_ld_f32(car + 1592 /*CCar.f1592*/) * f12) * pp_ld_f32(0x80123F58u);
            }
        else
            {
                k = (pp_ld_f32(car + 1592 /*CCar.f1592*/) * f12) * pp_ld_f32(0x80123F5Cu);
            }
        pp_st_f32(_fp + 12 + 0 * 4u, -pp_ld_f32(_fp + 0 + 0 * 4u) * k);
        pp_st_f32(_fp + 12 + 2 * 4u, -pp_ld_f32(_fp + 0 + 2 * 4u) * k);
        if (pp_ld_s8(car + 1996 /*CCar.b1996*/) == 1)
            {
                k = fabsf((pp_ld_f32(car + 748 /*CCar.mat*/ + 6 * 4u) * pp_ld_f32(col + 4 /*CCol.m*/ + 3 * 4u) + pp_ld_f32(car + 748 /*CCar.mat*/ + 7 * 4u) * pp_ld_f32(col + 4 /*CCol.m*/ + 4 * 4u)) + pp_ld_f32(car + 748 /*CCar.mat*/ + 8 * 4u) * pp_ld_f32(col + 4 /*CCol.m*/ + 5 * 4u)) * pp_ld_f32(0x80123F60u) + pp_ld_f32(0x80123F64u);
            }
        else
            {
                k = fabsf((pp_ld_f32(car + 748 /*CCar.mat*/ + 6 * 4u) * pp_ld_f32(col + 4 /*CCol.m*/ + 3 * 4u) + pp_ld_f32(car + 748 /*CCar.mat*/ + 7 * 4u) * pp_ld_f32(col + 4 /*CCol.m*/ + 4 * 4u)) + pp_ld_f32(car + 748 /*CCar.mat*/ + 8 * 4u) * pp_ld_f32(col + 4 /*CCol.m*/ + 5 * 4u)) * pp_ld_f32(0x80123F68u) + pp_ld_f32(0x80123F6Cu);
            }
        pp_st_f32(_fp + 12 + 1 * 4u, ((-pp_ld_f32(_fp + 0 + 1 * 4u) * f12) * pp_ld_f32(car + 1592 /*CCar.f1592*/)) * k);
        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(_fp + 12), pp_ai(_fp + 0), pp_ai(col + 4 /*CCol.m*/));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(car + 748 /*CCar.mat*/));
        if ((i == 5 || i == 6) && pp_ld_s32(car + 1548 /*CCar.w1548*/ + (u32)idx * 4u) == 8 && fabsf(pp_ld_f32(_fp + 12 + 2 * 4u)) < 4.0e3f && fabsf(pp_ld_f32(_fp + 12 + 1 * 4u)) < 4.0e3f)
            {
                pp_st_f32(car + 300 /*CCar.f300*/, pp_ld_f32(car + 300 /*CCar.f300*/) + pp_ld_f32(_fp + 12 + 2 * 4u));
                pp_st_f32(car + 196 /*CCar.A196*/ + (u32)idx * 12u + 0 * 4u, pp_ld_f32(car + 196 /*CCar.A196*/ + (u32)idx * 12u + 0 * 4u) + pp_ld_f32(_fp + 12 + 0 * 4u));
            }
        else
            {
                pp_st_f32(car + 196 /*CCar.A196*/ + (u32)idx * 12u + 0 * 4u, pp_ld_f32(car + 196 /*CCar.A196*/ + (u32)idx * 12u + 0 * 4u) + pp_ld_f32(_fp + 12 + 0 * 4u));
                pp_st_f32(car + 196 /*CCar.A196*/ + (u32)idx * 12u + 1 * 4u, pp_ld_f32(car + 196 /*CCar.A196*/ + (u32)idx * 12u + 1 * 4u) + pp_ld_f32(_fp + 12 + 1 * 4u));
                pp_st_f32(car + 196 /*CCar.A196*/ + (u32)idx * 12u + 2 * 4u, pp_ld_f32(car + 196 /*CCar.A196*/ + (u32)idx * 12u + 2 * 4u) + pp_ld_f32(_fp + 12 + 2 * 4u));
            }
    }
}

PPRet pp_thunk_phys_contact_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_phys_contact_apply(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_phys_contact_apply = { "phys_contact_apply", 0x800C36A0u, "ii", 'v', 32, pp_thunk_phys_contact_apply, 'g' };
