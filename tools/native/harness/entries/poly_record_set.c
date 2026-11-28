/*
 * poly_record_set -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The first argument is the address of a polygon record of the pool; the native function takes its index. The positions are a run of words of the
 * caller's frame or of the image (3 floats per vertex, read through the address accessors into a local array), the colour one word. The texture banks
 * the record's parameter names are loader arrays the state import leaves as tokens: they are decoded from the words of the case first.
 */
#include "../tools/native/harness/n64_ser.h"
#include "../tools/native/harness/n64_thunk.h"
#include "dc_tex_banks.h"

void poly_record_set(s32 record, s32 count, const Vec3 *positions, u16 parameter, const u32 *color, u16 flags, s32 indexed);

static PPRet dc_thunk_poly_record_set(const PPArg *a)
{
    PPRet r;
    s32 record = poly_record_index((const PolyRecord *)n64_map_host(a[0].v.i));   /* the record at the recorded address (a root of the pool) */
    s32 count = (s32)a[1].v.i != 0 ? (s32)a[1].v.i : POLY_RECORD(record).count;
    Vec3 positions[16];
    u32 color = 0;
    const Vec3 *positions_in = NULL;
    const u32 *color_in = NULL;
    s32 i;

    s32 saved_count = 0;
    TextureBank *list = NULL;
    u16 parameter_after = (s32)a[6].v.i != 0 ? (u16)a[3].v.i : POLY_RECORD(record).parameter;
    u16 flags_after = (u16)a[5].v.i != 0 ? (u16)a[5].v.i : POLY_RECORD(record).flags;

    memset(&r, 0, sizeof r);
    if ((s32)a[6].v.i != 0)
        flags_after |= 1024;
    if (flags_after & 1024) {       /* the bank of the record's texture holds at least the entry it names (the image has no count: the call never reads it) */
        list = &ARRAY_AT(texture_tabs, parameter_after >> 10);
        saved_count = list->count;
        if (list->count < (s32)(parameter_after & 1023) + 1)
            list->count = (s32)(parameter_after & 1023) + 1;
    }
    dc_texture_banks_prepare();
    if (a[2].v.i != 0 && count > 0 && count <= 16) {
        for (i = 0; i < count; i++) {
            positions[i].x = nt_rdf(a[2].v.i + 12u * (u32)i);
            positions[i].y = nt_rdf(a[2].v.i + 12u * (u32)i + 4u);
            positions[i].z = nt_rdf(a[2].v.i + 12u * (u32)i + 8u);
        }
        positions_in = positions;
    }
    if (a[4].v.i != 0) {
        color = nt_rd32(a[4].v.i);
        color_in = &color;
    }
    poly_record_set(record, (s32)a[1].v.i, positions_in, (u16)a[3].v.i, color_in, (u16)a[5].v.i, (s32)a[6].v.i);
    if (list != NULL)
        list->count = saved_count;
    return r;
}
const PPPortInfo dc_info_poly_record_set = { "poly_record_set", 0x8008C074u, "iiiiiii", 'v', 32, dc_thunk_poly_record_set, 'g' };
