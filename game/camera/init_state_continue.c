/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : init_state_continue
 *   ROM addr : 0x800FAF6C   size: 712 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w2e/init_state_continue/best.c:init_state_continue (attempt candidate, NOT byte-matched; whole file)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/init_state_continue.c. */
#include "pp_rt.h"

static s32 pp_func_8008B2B4(void);
static f32 pp_frand(f32 range);
void pp_init_state_continue(void);

static /* func_8008B2B4 @ 0x8008B2B4: mechanically ported by port.py */
s32 pp_func_8008B2B4(void)
{
    {
        pp_st_s32(0x8011735Cu, ((pp_ld_s32(0x8011735Cu) * 1103515245) + 12345));
        return (((pp_ld_s32(0x8011735Cu) >> 16)) & 32767);
    }
}

static /* frand @ 0x00000000: mechanically ported by port.py */
f32 pp_frand(f32 range)
{
    {
        return ((((f32)(pp_func_8008B2B4())) * range) / 0x1.0000000000000p+15f);
    }
}

/* init_state_continue @ 0x800FAF6C: mechanically ported by port.py */
void pp_init_state_continue(void)
{
    {
        s32 extra;
        s32 slot;
        s32 selected;
        s32 prior;
        u8 next = (u8)(((u8)(0)));
        u32 config;
        (extra = (s32)(((s32)(pp_ld_s16(0x80142724u)))));
        if (((6 - ((s32)(pp_ld_s16(0x8014A108u)))) < extra))
            {
                (extra = (s32)((6 - ((s32)(pp_ld_s16(0x8014A108u))))));
            }
        switch (pp_ld_s32(0x8014A110u))
            {
                case 4:
                    case 5:
                        case 6:
                            (extra = (s32)(0));
                break;
            }
        pp_st_s16(0x801543CAu, ((s16)((((s32)(pp_ld_s16(0x8014A108u))) + extra))));
        (config = (u32)(0x80153E88u));
        for ((slot = (s32)(0)); (slot < 6); ((slot++), ({ u32 _o = config; config += 8u; _o; })))
            {
                if ((((pp_ld_s32(0x8014A110u) == 3) && (slot < ((s32)(pp_ld_s16(0x801543CAu))))) && (((s32)(pp_ld_s8(0x80154628u))) > 0)))
                    {
                        pp_st_u8((config + 5 /*Config.selection*/), pp_ld_u8(((0x80154450u + (u32)((((slot == 0)) ? ((s32)(pp_ld_u8(0x801543D4u))) : ((((slot == 1)) ? (((s32)(pp_ld_u8(0x801543D4u))) ^ 1) : slot)))) * 76u) + 1 /*Player.id*/)));
                        pp_st_u8((config + 6 /*Config.flags*/), ((u8)(176)));
                        if ((slot < ((s32)(pp_ld_s16(0x8014A108u)))))
                            {
                                pp_st_u8((config + 7 /*Config.kind*/), ((u8)(6)));
                            }
                        else
                            {
                                pp_st_u8((config + 7 /*Config.kind*/), ((u8)(0)));
                            }
                    }
                else
                    if ((slot < ((s32)(pp_ld_s16(0x8014A108u)))))
                        {
                            pp_st_u8((config + 5 /*Config.selection*/), ((u8)((extra++))));
                            pp_st_u8((config + 7 /*Config.kind*/), ((u8)(6)));
                            pp_st_u8((config + 6 /*Config.flags*/), ((u8)(176)));
                        }
                    else
                        if ((slot < ((s32)(pp_ld_s16(0x801543CAu)))))
                            {
                                if ((pp_ld_s32(0x8014A110u) == 3))
                                    {
                                        do
                                            {
                                                pp_st_u8((config + 5 /*Config.selection*/), pp_f2i_u8(pp_frand(((f32)(pp_ld_s16(0x801543CAu))))));
                                                for ((prior = (s32)(0)); (prior < slot); (prior++))
                                                    {
                                                        if ((((s32)(pp_ld_u8((config + 5 /*Config.selection*/)))) == ((s32)(pp_ld_u8(((0x80153E88u + (u32)(prior) * 8u) + 5 /*Config.selection*/))))))
                                                            {
                                                                break;
                                                            }
                                                    }
                                            }
                                        while ((prior != slot));
                                    }
                                else
                                    {
                                        pp_st_u8((config + 5 /*Config.selection*/), (next++));
                                    }
                                pp_st_u8((config + 7 /*Config.kind*/), ((u8)(0)));
                                pp_st_u8((config + 6 /*Config.flags*/), ((u8)(176)));
                            }
                        else
                            {
                                pp_st_u8((config + 7 /*Config.kind*/), ((u8)(7)));
                                pp_st_u8((config + 6 /*Config.flags*/), ((u8)(0)));
                            }
                pp_st_s8((config + 0 /*Config.type*/), pp_ld_s8(0x8014978Cu));
            }
    }
}

PPRet pp_thunk_init_state_continue(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_init_state_continue();
    return r;
}
const PPPortInfo pp_info_init_state_continue = { "init_state_continue", 0x800FAF6Cu, "", 'v', 32, pp_thunk_init_state_continue, 'g' };
