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
 * Native: the pool is entity_pool (EntityPool) over the 100 EffectEntity records effect_entities[]; the six cleared words are carflags[].flags and the six
 * texture ids arr_8013F380[] (the lookup writes them through the address the call is given); the six name words are ROM string addresses (arr_80117480[]).
 * pool_linked_list_init and MBOX_FindTexture_Err are registry calls on addresses until they are called directly; the free list and the links are
 * their result.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void pp_effect_entity_pool_init(void);

void pp_effect_entity_pool_init(void)
{
    s32 i;

    entity_pool.mem = effect_entities;
    entity_pool.count = 100;
    entity_pool.size = 88;
    entity_pool.doubly = 0;
    pool_linked_list_init(nat_map_n64(&entity_pool));
    for (i = 0; i < 6; i++) {
        NAT_AT(carflags, i).flags = 0;
    }
    if (unk_80156994 || track_index >= 6) {
        for (i = 0; i < 6; i++) {
            MBOX_FindTexture_Err(NAT_AT(arr_80117480, i), nat_map_n64(&NAT_AT(arr_8013F380, i)), 0, (s32)(s8)(lang.unk_0_0 - 1), 1);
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
