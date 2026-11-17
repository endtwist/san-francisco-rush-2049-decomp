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

static s32 pp_rand(void);
static f32 pp_frand(f32 range);
void pp_race_slot_configs_assign(void);

static /* rand @ 0x8008B2B4 */
s32 pp_rand(void)
{
    {
        pp_st_s32(0x8011735Cu, pp_ld_s32(0x8011735Cu) * 1103515245 + 12345);
        return (pp_ld_s32(0x8011735Cu) >> 16) & 32767;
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
        if (6 - pp_ld_s16(0x8014A108u) < extra)
            {
                extra = 6 - pp_ld_s16(0x8014A108u);
            }
        switch (pp_ld_s32(0x8014A110u))
            {
                case 4:
                    case 5:
                        case 6:
                            extra = 0;
                break;
            }
        pp_st_s16(0x801543CAu, (s16)(pp_ld_s16(0x8014A108u) + extra));
        config = 0x80153E88u;
        for (slot = 0; slot < 6; slot++, ({ u32 _o = config; config += 8u; _o; }))
            {
                if (pp_ld_s32(0x8014A110u) == 3 && slot < pp_ld_s16(0x801543CAu) && pp_ld_s8(0x80154628u) > 0)
                    {
                        pp_st_u8(config + 5 /*Config.selection*/, pp_ld_u8(0x80154450u + (u32)(slot == 0 ? (s32)pp_ld_u8(0x801543D4u) : (slot == 1 ? pp_ld_u8(0x801543D4u) ^ 1 : slot)) * 76u + 1 /*Player.id*/));
                        pp_st_u8(config + 6 /*Config.flags*/, 176);
                        if (slot < pp_ld_s16(0x8014A108u))
                            {
                                pp_st_u8(config + 7 /*Config.kind*/, 6);
                            }
                        else
                            {
                                pp_st_u8(config + 7 /*Config.kind*/, 0);
                            }
                    }
                else
                    if (slot < pp_ld_s16(0x8014A108u))
                        {
                            pp_st_u8(config + 5 /*Config.selection*/, (u8)extra++);
                            pp_st_u8(config + 7 /*Config.kind*/, 6);
                            pp_st_u8(config + 6 /*Config.flags*/, 176);
                        }
                    else
                        if (slot < pp_ld_s16(0x801543CAu))
                            {
                                if (pp_ld_s32(0x8014A110u) == 3)
                                    {
                                        do
                                            {
                                                pp_st_u8(config + 5 /*Config.selection*/, pp_f2i_u8(pp_frand((f32)pp_ld_s16(0x801543CAu))));
                                                for (prior = 0; prior < slot; prior++)
                                                    {
                                                        if (pp_ld_u8(config + 5 /*Config.selection*/) == pp_ld_u8(0x80153E88u + (u32)prior * 8u + 5 /*Config.selection*/))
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
                pp_st_s8(config + 0 /*Config.type*/, pp_ld_s8(0x8014978Cu));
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
