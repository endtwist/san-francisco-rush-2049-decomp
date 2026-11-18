/*
 * race_slot_configs_assign — assigns the cars to the six race slots.
 *
 * Works out the number of extra cars (the s16 at 0x80142724 limited to 6 minus
 * the player count, 0 in modes 4, 5 and 6) and stores the total in 0x801543CA.
 * For each of the six 8-byte slot configs at 0x80153E88 it sets the car
 * selection (+5), flags (+6, 176 for filled slots) and kind (+7: 6 for a human
 * player, 0 for a computer car, 7 for an empty slot) and the track type (+0).
 * In mode 3 with an existing selection list it reuses the order, otherwise
 * computer cars take sequential or random unused selections. rand is the game's
 * linear congruential generator (0x8011735C) and frand scales it by a range.
 *
 * ROM: 0x800FAF6C (712 bytes)
 */
#include "pp_rt.h"
#include "state.h"

static s32 pp_rand(void);
static f32 pp_frand(f32 range);
void pp_race_slot_configs_assign(void);

static /* rand @ 0x8008B2B4 */
s32 pp_rand(void)
{
    {
        ST(g_seed, LD(g_seed) * 1103515245 + 12345);
        return (LD(g_seed) >> 16) & 32767;
    }
}

static /* frand @ 0x00000000 */
f32 pp_frand(f32 range)
{
    {
        return ((f32)pp_rand() * range) / 32768.0f;
    }
}

/* race_slot_configs_assign @ 0x800FAF6C */
void pp_race_slot_configs_assign(void)
{
    {
        s32 extra;
        s32 slot;
        s32 selected;
        s32 prior;
        u8 next = 0;
        u32 config;
        extra = pp_ld_s16(0x80142724u);
        if (6 - LD(g_num_humans) < extra)
            {
                extra = 6 - LD(g_num_humans);
            }
        switch (LD(g_game_mode))
            {
                case 4:
                    case 5:
                        case 6:
                            extra = 0;
                break;
            }
        pp_st_s16(0x801543CAu, (s16)(LD(g_num_humans) + extra));
        config = 0x80153E88u;
        for (slot = 0; slot < 6; slot++, ({ u32 _o = config; config += 8u; _o; }))
            {
                if (LD(g_game_mode) == 3 && slot < pp_ld_s16(0x801543CAu) && LD(g_circuit.race_index) > 0)
                    {
                        pp_st_u8(config + 5 /*Config.selection*/, LD(gShadowTextureId, slot == 0 ? (s32)pp_ld_u8(0x801543D4u) : (slot == 1 ? pp_ld_u8(0x801543D4u) ^ 1 : slot), place));
                        pp_st_u8(config + 6 /*Config.flags*/, 176);
                        if (slot < LD(g_num_humans))
                            {
                                pp_st_u8(config + 7 /*Config.kind*/, 6);
                            }
                        else
                            {
                                pp_st_u8(config + 7 /*Config.kind*/, 0);
                            }
                    }
                else
                    if (slot < LD(g_num_humans))
                        {
                            pp_st_u8(config + 5 /*Config.selection*/, (u8)extra++);
                            pp_st_u8(config + 7 /*Config.kind*/, 6);
                            pp_st_u8(config + 6 /*Config.flags*/, 176);
                        }
                    else
                        if (slot < pp_ld_s16(0x801543CAu))
                            {
                                if (LD(g_game_mode) == 3)
                                    {
                                        do
                                            {
                                                pp_st_u8(config + 5 /*Config.selection*/, pp_f2i_u8(pp_frand((f32)pp_ld_s16(0x801543CAu))));
                                                for (prior = 0; prior < slot; prior++)
                                                    {
                                                        if (pp_ld_u8(config + 5 /*Config.selection*/) == LD(slots, prior, selection))
                                                            {
                                                                break;
                                                            }
                                                    }
                                            }
                                        while (prior != slot);
                                    }
                                else
                                    {
                                        pp_st_u8(config + 5 /*Config.selection*/, next++);
                                    }
                                pp_st_u8(config + 7 /*Config.kind*/, 0);
                                pp_st_u8(config + 6 /*Config.flags*/, 176);
                            }
                        else
                            {
                                pp_st_u8(config + 7 /*Config.kind*/, 7);
                                pp_st_u8(config + 6 /*Config.flags*/, 0);
                            }
                pp_st_s8(config + 0 /*Config.type*/, LD(g_track_index));
            }
    }
}

PPRet pp_thunk_race_slot_configs_assign(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_slot_configs_assign();
    return r;
}
const PPPortInfo pp_info_race_slot_configs_assign = { "race_slot_configs_assign", 0x800FAF6Cu, "", 'v', 32, pp_thunk_race_slot_configs_assign, 'g' };
