/*
 * prim_alloc — allocates a polygon record and fills it.
 *
 * Finds the first inactive record in the pool at 0x8015B268 (88 bytes each, at
 * most 200; returns 0 if full), grows the pool count 0x801613B4 and its
 * high-water mark 0x8014269C when needed, stores `flags` (plus 0x400 and the
 * texture index `parameter` when `indexed`), then calls poly_record_set with the
 * vertex count `active`, positions `vertices`, and colour. Returns the record.
 *
 * ROM: 0x800A78BC (252 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/ptr_placeholders.h"
#include "poly_native.h"
#include "thunk_words.h"
#include "native/nat_stage.h"
#include "rom_calls.h"

/* the registry call of poly_record_set, taken before the macro of rom_calls.h gives way to the function of the same name */
static void replay_poly_record_set(u32 record, s32 count, u32 positions, u16 parameter, u32 color, u16 flags, s32 indexed)
{
    poly_record_set(record, count, positions, parameter, color, flags, indexed);
}
#undef prim_alloc          /* rom_calls.h names the registry calls; this file defines these functions */
#undef poly_record_set

s32 prim_alloc(s32 active, const Vec3 *vertices, u16 parameter, const u32 *color, u16 flags, s32 indexed);
void poly_record_set(s32 record, s32 count, const Vec3 *positions, u16 parameter, const u32 *color, u16 flags, s32 indexed);

/* harness glue: the two operand addresses the registry caller passed, for the replayed poly_record_set (the thunk sets them; the end state has no use for them) */
static u32 replay_vertices;
static u32 replay_color;

/* Takes the first free record of the pool (a record with a vertex count of 0 below the pool's count, else the one at the count), grows the pool
 * count and its high-water mark, stores the flags (and the texture parameter when `indexed`), and has poly_record_set fill it in. Returns the
 * record's index, or -1 when all 200 are in use. `vertices` (the positions) and `color` (the colour word) are handed on to poly_record_set. */
s32 prim_alloc(s32 active, const Vec3 *vertices, u16 parameter, const u32 *color, u16 flags, s32 indexed)
{
    s32 i;

    for (i = 0; i < prim_pool.count; i++) {
        if (POLY_RECORD(i).count == 0)
            break;
    }
    if (i >= 200)
        return -1;
    if (i >= prim_pool.count)
        prim_pool.count = i + 1;
    if (unk_8014269C < prim_pool.count)
        unk_8014269C = prim_pool.count;
    POLY_RECORD(i).flags = flags;
    if (indexed) {
        POLY_RECORD(i).flags |= 1024;
        POLY_RECORD(i).parameter = parameter;
    }
    NAT_CALL(replay_poly_record_set(nat_map_n64(&POLY_RECORD(i)), active, replay_vertices, parameter, replay_color, 0, indexed),
             poly_record_set(i, active, vertices, parameter, color, 0, indexed));
    return i;
}

PPRet pp_thunk_prim_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    ThunkWords positions, color;
    const Vec3 *positions_in = NULL;
    const u32 *color_in = NULL;
    s32 record;

    if (a[1].v.i != 0)
        positions_in = (const Vec3 *)thunk_words_load(&positions, a[1].v.i, 12);   /* a record holds at most four vertices */
    if (a[3].v.i != 0)
        color_in = (const u32 *)thunk_words_load(&color, a[3].v.i, 1);
    replay_vertices = a[1].v.i;
    replay_color = a[3].v.i;
    record = prim_alloc((s32)a[0].v.i, positions_in, (u16)a[2].v.i, color_in, (u16)a[4].v.i, (s32)a[5].v.i);

    r.i = record < 0 ? 0 : nat_map_n64(&POLY_RECORD(record));
    return r;
}
const PPPortInfo pp_info_prim_alloc = { "prim_alloc", 0x800A78BCu, "iiiiii", 'i', 32, pp_thunk_prim_alloc, 'g' };
