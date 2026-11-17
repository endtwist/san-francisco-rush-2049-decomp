/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_rank_update
 *   ROM addr : 0x800D1AB0   size: 560 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_car_checkpoints/race_rank_update.c (byte-matched; lock src/blob/groups/frontier_car_checkpoints/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_rank_update.c (see docs/058). */
#include "pp_rt.h"

void pp_race_rank_update(void);

/* NOTE: race_rank_update.dist_tab: ROM stack slot 24(sp) of the 72-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: race_rank_update.place: ROM stack slot 48(sp) of the 72-byte frame (data/romslots.txt, verified in retail code) */

/* race_rank_update @ 0x800D1AB0: mechanically ported by port.py */
void pp_race_rank_update(void)
{
    PP_FRAME(_fp, 72);
    u32 _fp_rom = _fp + 0;   /* the ROM's 72-byte frame (data/romslots.txt) */
    {
        s16 i;
        s16 j;
        s16 num_left;
        s16 num_done;
        s32 high_index;
        s16 index;
        num_done = 0;
        num_left = 0;
        for (i = 0; i < pp_ld_s8(0x80152744u); i++)
            {
                if (pp_ld_s8(0x80152818u + (u32)pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1990 /*.slot*/) * 952u + 857 /*.unk359*/) > 0 && pp_ld_s8(0x8014A250u + (u32)i * 2056u + 2024 /*.unk7E8*/) < pp_ld_s16(0x80152734u))
                    {
                        num_done++;
                    }
                else
                    if (pp_ld_s8(0x80152818u + (u32)pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1990 /*.slot*/) * 952u + 239 /*.unkEF*/) != 1)
                        {
                            pp_st_s16(_fp_rom + 48 + (u32)num_left++ * 2u, pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1990 /*.slot*/));
                        }
            }
        if (num_left != 0)
            {
                for (i = 0; i < num_left; i++)
                    {
                        pp_st_s32(_fp_rom + 24 + (u32)pp_ld_s16(_fp_rom + 48 + (u32)i * 2u) * 4u, pp_f2i_s32(pp_ld_f32(0x80152818u + (u32)pp_ld_s16(_fp_rom + 48 + (u32)i * 2u) * 952u + 256 /*.distance*/)));
                    }
                for (i = 0; i < num_left; i++)
                    {
                        high_index = i;
                        for (j = (s16)(i + 1); j < num_left; j++)
                            {
                                index = pp_ld_s16(_fp_rom + 48 + (u32)j * 2u);
                                if (pp_ld_s32(_fp_rom + 24 + (u32)index * 4u) > pp_ld_s32(_fp_rom + 24 + (u32)pp_ld_s16(_fp_rom + 48 + (u32)high_index * 2u) * 4u))
                                    {
                                        high_index = j;
                                    }
                            }
                        pp_st_s8(0x80152818u + (u32)pp_ld_s16(_fp_rom + 48 + (u32)high_index * 2u) * 952u + 238 /*.place*/, (s8)(i + pp_ld_s8(0x80152744u) - num_left - num_done));
                        ({ u32 _t1 = _fp_rom + 48 + (u32)high_index * 2u; pp_st_s16(_t1, (s16)(pp_ld_s16(_t1) ^ pp_ld_s16(_fp_rom + 48 + (u32)i * 2u))); });
                        ({ u32 _t2 = _fp_rom + 48 + (u32)i * 2u; pp_st_s16(_t2, (s16)(pp_ld_s16(_t2) ^ pp_ld_s16(_fp_rom + 48 + (u32)high_index * 2u))); });
                        ({ u32 _t3 = _fp_rom + 48 + (u32)high_index * 2u; pp_st_s16(_t3, (s16)(pp_ld_s16(_t3) ^ pp_ld_s16(_fp_rom + 48 + (u32)i * 2u))); });
                    }
            }
    }
}

PPRet pp_thunk_race_rank_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_rank_update();
    return r;
}
const PPPortInfo pp_info_race_rank_update = { "race_rank_update", 0x800D1AB0u, "", 'v', 32, pp_thunk_race_rank_update, 'g' };
