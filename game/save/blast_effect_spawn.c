/*
 * blast_effect_spawn — spawns an effect at a car or a point, optionally with a sound.
 *
 * Arguments are a source pointer, an attach flag, a level (intensity) and a cue
 * flag. With attach set, the source's first s16 is a car index and the effect
 * follows that car; otherwise the source holds an x, y, z position. If byte
 * 0x80156994 is 0 and the track index (0x8014978C) is 0-5 it only calls
 * car_explosion_spawn with the car index. Otherwise: with attach set and the s16
 * at 0x8014A108 below 4 it builds a follow node (effect_node_alloc, a scene node
 * under the car's entry at 0x80154FD8 + car * 60); it then allocates an effect
 * record, positions a node in the ring of 50 slots (index at 0x8013C094) at the
 * car or point, scales it by level and links the record into the list at
 * 0x801391F0. With the cue flag set and the sound byte at 0x8010FFC0 nonzero it
 * plays a 3D sound: cue 0x2D for level 1.0 or more, 0x45 for 0.5 or more,
 * otherwise 0x2F.
 *
 * Native: the source is an s16 car index (attach set) or three floats (a position); in the first branch the original reads the s16 at the source
 * whatever `attach` is, which for a position is the high half of x (nat_f32_bits >> 16). The effect records are EffectNode (effect_node_pool, linked through
 * freelist), the car's follow node CarEffectRec, the 50 ring slots Xform elements of xform_pool (blast_effect_nodes[].node) and the cars CarData. The nodes
 * (effect_node_alloc), the scene nodes (they take the record's matrix by pointer), car_explosion_spawn, mat3_copy and voice_play_3d are direct calls. A car index
 * outside the six cars, or a ring slot with no transform, is a fault.
 *
 * ROM: 0x800AF06C (1200 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bits.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode);
s32 scene_node_create(s32 id, void *object, s16 parent, s32 flags);
#undef scene_node_free
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);
EffectNode * effect_node_alloc(void);
#undef mat3_copy
void mat3_copy(const f32 *src, f32 *dst);
void pp_car_explosion_spawn(s16 car);

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the 3x3 identity the ROM keeps at 0x8011418C */
void pp_blast_effect_spawn(const void *src, s32 attach, f32 level, s32 cue);

/* the early exit of the original: with the flag byte clear and a track index of 0-5 only the car explosion is spawned, and then only the first halfword of the source is read */
static s32 blast_explosion_only(void)
{
    return expansion_pak == 0 && track_index >= 0 && track_index < 6;
}

void pp_blast_effect_spawn(const void *src, s32 attach, f32 level, s32 cue)
{
    s16 car;
    EffectNode *rec;
    Xform *slot;
    s32 handle;

    if (attach != 0)
        car = *(const s16 *)src;
    else
        car = (s16)(nat_f32_bits(((const f32 *)src)[0]) >> 16);
    if (blast_explosion_only()) {
        pp_car_explosion_spawn((s32)car);
        return;
    }
    if (attach != 0 && num_humans < 4) {
        u32 saved = blast_follow_color;
        EffectNode *follow = effect_node_alloc();

        if (follow != NULL) {
            CarEffectRec *ring = &NAT_AT(car_effect_recs, car);
            const CarData *vehicle = &NAT_AT(game_car, car);
            s32 old;

            follow->callback = 0x80090B68u;          /* callback: the follow node's update */
            follow->state = car;
            follow->value = race_clock;
            mat3_copy(identity, &ring->mat[0]);
            old = ring->handle;
            ring->position[0] = vehicle->pos[0];
            ring->position[1] = vehicle->pos[1];
            ring->position[2] = vehicle->pos[2];
            if (old != -1)
                scene_node_free((s32)(s16)old, 0, 0);
            handle = scene_node_create(NAT_AT(texframes, 163).res_id, &ring->mat[0], (u32)-1, 0x42000u);
            ring->handle = handle;
            ring->alpha = 0xF0;
            ring->phase = 0;
            NAT_AT(models, handle).v3C = saved;
            ring->delay = blast_follow_delay_init;
            follow->next = freelist;
            freelist = follow;
        }
    }
    rec = effect_node_alloc();
    if (rec == NULL)
        return;
    slot = NAT_AT(blast_effect_nodes, blast_effects.next_slot).node;
    if (slot == NULL)
        pp_fault("blast_effect_spawn: ring slot without a transform", 0);
    mat3_copy(identity, &slot->m[0]);
    rec->callback = 0x800908A0u;                     /* callback: the effect's update */
    rec->value = blast_effect_value_init;
    if (attach != 0) {
        const CarData *vehicle;

        rec->state = *(const s16 *)src;
        vehicle = &NAT_AT(game_car, rec->state);
        slot->pos_x = vehicle->pos[0];
        slot->pos_y = vehicle->pos[1];
        slot->pos_z = vehicle->pos[2];
    } else {
        rec->state = -1;
        slot->pos_x = ((const f32 *)src)[0];
        slot->pos_y = ((const f32 *)src)[1];
        slot->pos_z = ((const f32 *)src)[2];
    }
    rec->count = 0;
    handle = scene_node_create(NAT_AT(texframes, 164).res_id, slot, (u32)-1, 0x50000u);
    rec->handle = (s16)handle;
    rec->next = freelist;
    freelist = rec;
    NAT_AT(models, rec->handle).scaleA = level;
    blast_effects.next_slot = (s16)(blast_effects.next_slot + 1);
    if (blast_effects.next_slot >= 50)
        blast_effects.next_slot = 0;
    if (cue == 0)
        return;
    {
        s32 kind;

        if (1.0f <= level)
            kind = 0x2D;
        else
            kind = 0.5f <= level ? 0x45 : 0x2F;
        if (sfx_enable.enabled == 0)
            return;
        pp_voice_play_3d((const f32 *)(&slot->pos_x), 0x801141B0u, 400.0f, 0.0f, 1.0f, 0.0f, kind, (s32)rec->handle, 0, 0x80);
    }
}

PPRet pp_thunk_blast_effect_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    if (a[1].v.i != 0) {
        s16 car = (s16)nt_rd16(a[0].v.i);

        pp_blast_effect_spawn(&car, (s32)a[1].v.i, a[2].v.f, (s32)a[3].v.i);
    } else {
        f32 pos[3];

        /* the original reads the y and z words only after the explosion-only exit: a recorded case of that exit holds the first word alone */
        pos[0] = nt_rdf(a[0].v.i);
        pos[1] = pos[2] = 0.0f;
        if (!blast_explosion_only()) {
            pos[1] = nt_rdf(a[0].v.i + 4);
            pos[2] = nt_rdf(a[0].v.i + 8);
        }
        pp_blast_effect_spawn(pos, (s32)a[1].v.i, a[2].v.f, (s32)a[3].v.i);
    }
    return r;
}
const PPPortInfo pp_info_blast_effect_spawn = { "blast_effect_spawn", 0x800AF06Cu, "iifi", 'v', 32, pp_thunk_blast_effect_spawn, 'o' };
