/*
 * effect_entity_pool_init -- initialises the 100-entry effect entity pool and looks up six textures.
 *
 * Sets up entity_pool (an EntityPool over the 100 EffectEntity records effect_entities[], 88 bytes each) as a linked free list with an empty active
 * list, clears the six carflags[].flags words and, when an expansion pak is present or the track index is at least 6, looks up the six texture
 * names of fire_texture_names in the resource banks and stores the ids in crash_explosion_textures[].
 *
 * ROM: 0x800B9194
 */
#include "native/types.h"
#include "native/array_bounds.h"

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
        ARRAY_AT(effect_entities, i).next = &effect_entities[i + 1];
    effect_entities[EFFECT_ENTITY_COUNT - 1].next = NULL;
    for (i = 0; i < TEXTURE_NAME_COUNT; i++) {
        ARRAY_AT(carflags, i).flags = 0;
    }
    if (expansion_pak || track_index >= 6) {
        for (i = 0; i < TEXTURE_NAME_COUNT; i++) {
            s16 id;

            (void)pp_MBOX_FindTexture_Err(ARRAY_AT(fire_texture_names, i), &id, 0, (s8)(lang.language - 1), 1);
            ARRAY_AT(crash_explosion_textures, i) = (u16)id;
        }
    }
}
