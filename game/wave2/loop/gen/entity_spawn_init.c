/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : entity_spawn_init
 *   ROM addr : 0x8008EA10   size: 5544 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/src/game/game.c:entity_spawn_init (draft_c candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/entity_spawn_init.c. */
#include "pp_rt.h"

void pp_entity_spawn_init(u32 params, s32 type);

/* entity_spawn_init @ 0x8008EA10: mechanically ported by port.py */
void pp_entity_spawn_init(u32 params, s32 type)
{
    {
        u32 entity;
        u32 entityPool;
        u32 poolIndex;
        s32 i;
        u32 pos;
        u32 vel;
        u32 spawnPos;
        s32 maxEntities;
        (entityPool = (u32)(((u32)(2148888576u))));
        (poolIndex = (u32)(((u32)(2148889600u))));
        (maxEntities = (s32)(256));
        (entity = (u32)((((u32)(0)))));
        for ((i = (s32)(0)); (i < maxEntities); (i++))
            {
                u32 slot = (u32)(((u32)(pp_ld_s32((entityPool + (u32)(i) * 4u)))));
                if (((slot == ((u32)((((u32)(0)))))) || (((pp_ld_s32(slot) & 1)) == 0)))
                    {
                        (entity = (u32)(((u32)(((2148925440u + ((u32)((i * 256)))))))));
                        pp_st_s32((entityPool + (u32)(i) * 4u), ((s32)(entity)));
                        break;
                    }
            }
        if ((entity == (((u32)(0)))))
            {
                return;
            }
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(entity)), pp_ai((u32)(0)), pp_ai((u32)(((u32)(256)))));
        pp_st_s32((((u32)((((u32)(((u32)(entity))) + (u32)(8) * 1u))))), type);
        pp_st_s32((((u32)((((u32)(((u32)(entity))) + (u32)(16) * 1u))))), 1);
        (pos = (u32)(((u32)((((u32)(((u32)(entity))) + (u32)(36) * 1u))))));
        (vel = (u32)(((u32)((((u32)(((u32)(entity))) + (u32)(52) * 1u))))));
        if ((params != (((u32)(0)))))
            {
                (spawnPos = (u32)(((u32)(params))));
                pp_st_f32((pos + (u32)(0) * 4u), pp_ld_f32((spawnPos + (u32)(0) * 4u)));
                pp_st_f32((pos + (u32)(1) * 4u), pp_ld_f32((spawnPos + (u32)(1) * 4u)));
                pp_st_f32((pos + (u32)(2) * 4u), pp_ld_f32((spawnPos + (u32)(2) * 4u)));
            }
        else
            {
                pp_st_f32((pos + (u32)(0) * 4u), 0x0.0p+0f);
                pp_st_f32((pos + (u32)(1) * 4u), 0x0.0p+0f);
                pp_st_f32((pos + (u32)(2) * 4u), 0x0.0p+0f);
            }
        pp_st_f32((vel + (u32)(0) * 4u), 0x0.0p+0f);
        pp_st_f32((vel + (u32)(1) * 4u), 0x0.0p+0f);
        pp_st_f32((vel + (u32)(2) * 4u), 0x0.0p+0f);
        switch (type)
            {
                case 1:
                    pp_st_f32((((u32)((((u32)(((u32)(entity))) + (u32)(92) * 1u))))), 0x1.0000000000000p+1f);
                break;
                case 2:
                    pp_st_f32((((u32)((((u32)(((u32)(entity))) + (u32)(92) * 1u))))), 0x1.0000000000000p+0f);
                break;
                case 3:
                    pp_st_f32((((u32)((((u32)(((u32)(entity))) + (u32)(92) * 1u))))), 0x1.8000000000000p+0f);
                break;
                case 4:
                    pp_st_f32((((u32)((((u32)(((u32)(entity))) + (u32)(92) * 1u))))), 0x1.0000000000000p-1f);
                break;
                default:
                    pp_st_f32((((u32)((((u32)(((u32)(entity))) + (u32)(92) * 1u))))), 0x1.0000000000000p+0f);
                break;
            }
        pp_st_s32((((u32)((((u32)(((u32)(entity))) + (u32)(192) * 1u))))), 0);
        pp_st_s32((((u32)((((u32)(((u32)(entity))) + (u32)(196) * 1u))))), 0);
        pp_st_s32((((u32)((((u32)(((u32)(entity))) + (u32)(200) * 1u))))), 1);
        ({ u32 _t1 = poolIndex; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; });
    }
}

PPRet pp_thunk_entity_spawn_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_spawn_init((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_entity_spawn_init = { "entity_spawn_init", 0x8008EA10u, "ii", 'v', 32, pp_thunk_entity_spawn_init, 'g' };
