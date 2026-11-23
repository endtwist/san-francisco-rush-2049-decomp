/*
 * effect_entity_pool_init — initialises a 100-entry pool and looks up six textures.
 *
 * Sets up the pool at 0x8013F1E0 (memory at 0x8013C378, 100 entries of 88 bytes)
 * as a linked list, clears six words at 0x801392D8, and, when the byte at
 * 0x80156994 is set or the track index (0x8014978C) is at least 6, looks up six
 * texture names (the table at 0x80117480) in the resource banks and stores the
 * indices at 0x8013F380 (u16 each). Nothing in it tests a collision.
 *
 * ROM: 0x800B9194 (240 bytes)
 * Native: the pool is entity_pool (EntityPool) over the 100 EffectEntity records effect_entities[]: the free list is the records chained through their
 * link member, the active list empty (the function pool_linked_list_init does this on a pool header, which the model holds only for the pools
 * of untyped nodes). The six cleared words are carflags[].flags and the six texture ids crash_explosion_textures[] (MBOX_FindTexture_Err, called directly,
 * returns the id); the six texture names are the static table fire_texture_names (the strings the ROM keeps behind the word table at 0x80117480).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);   /* hud/MBOX_FindTexture_Err.c */

void pp_effect_entity_pool_init(void);

#define EFFECT_ENTITY_COUNT 100
#define TEXTURE_NAME_COUNT 6

/* the resource names looked up for the fire effect (the last two are the same texture) */
static const char *const fire_texture_names[TEXTURE_NAME_COUNT] = {
    "FIREGEN05", "FIREGEN03", "FIREGEN01", "FIREGEN07", "FIREGEN10", "FIREGEN10"
};

void pp_effect_entity_pool_init(void)
{
    s32 i;

    entity_pool.mem = effect_entities;
    entity_pool.count = EFFECT_ENTITY_COUNT;
    entity_pool.size = 88;
    entity_pool.doubly = 0;
    entity_pool.active = NULL;
    entity_pool.free = &effect_entities[0];
    for (i = 0; i < EFFECT_ENTITY_COUNT - 1; i++)
        effect_entities[i].next = &effect_entities[i + 1];
    effect_entities[EFFECT_ENTITY_COUNT - 1].next = NULL;
    for (i = 0; i < TEXTURE_NAME_COUNT; i++) {
        NAT_AT(carflags, i).flags = 0;
    }
    if (expansion_pak || track_index >= 6) {
        for (i = 0; i < TEXTURE_NAME_COUNT; i++) {
            s16 id;

            (void)pp_MBOX_FindTexture_Err(fire_texture_names[i], &id, 0, (s8)(lang.language - 1), 1);
            NAT_AT(crash_explosion_textures, i) = (u16)id;
        }
    }
}

PPRet pp_thunk_effect_entity_pool_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_effect_entity_pool_init();
    return r;
}
const PPPortInfo pp_info_effect_entity_pool_init = { "effect_entity_pool_init", 0x800B9194u, "", 'v', 32, pp_thunk_effect_entity_pool_init, 'g' };
