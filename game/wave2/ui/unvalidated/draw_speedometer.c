/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : draw_speedometer
 *   ROM addr : 0x800C7818   size: 1704 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/menu_save_options/group.c : draw_speedometer (draft_c, whole)
 *   oracle   : UNTESTED 0/0 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

static void pp_draw_number(u32 p, s32 idx);
s32 pp_draw_speedometer(u32 h, s32 repair);

static /* draw_number @ 0x800C760C: mechanically ported by port.py */
void pp_draw_number(u32 p, s32 idx)
{
    {
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(0)))), pp_ai((u32)(pp_ld_s8((0x8011103Cu + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(1)))), pp_ai((u32)(pp_ld_s8((0x80111080u + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(2)))), pp_ai((u32)(pp_ld_s8((0x8011119Cu + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(3)))), pp_ai((u32)(pp_ld_s8((0x80111230u + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(4)))), pp_ai((u32)(pp_ld_s8((0x8011128Cu + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(5)))), pp_ai((u32)(pp_ld_s8((0x80111604u + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(6)))), pp_ai((u32)(pp_ld_s8((0x80111648u + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(7)))), pp_ai((u32)(pp_ld_s8((0x8011168Cu + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(8)))), pp_ai((u32)(pp_ld_s8((0x8011157Cu + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(9)))), pp_ai((u32)(pp_ld_s8((0x801115C0u + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(10)))), pp_ai((u32)(pp_f2i_s8((((pp_ld_f32((0x801112DCu + (u32)(idx) * 4u)) * 0x1.9000000000000p+6f) - 0x1.2c00000000000p+6f))))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(11)))), pp_ai((u32)(pp_f2i_s8((((pp_ld_f32((0x801113E0u + (u32)(idx) * 4u)) * 0x1.9000000000000p+6f) - 0x1.2c00000000000p+6f))))));
    }
}

/* draw_speedometer @ 0x800C7818: mechanically ported by port.py */
s32 pp_draw_speedometer(u32 h, s32 repair)
{
    {
        s32 dirty;
        u32 save;
        u32 p;
        s32 i;
        s32 off;
        s8 saved;
        (dirty = (s32)(0));
        (save = (u32)(((u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((44)) * 1u))))))))));
        if ((((s32)(pp_ld_u8((save + (u32)(12) * 1u)))) != 16))
            {
                if (repair)
                    {
                        pp_call_v(0x800A2680u, "i", "AdjustSpeed", 1, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))));
                        return 0;
                    }
                (dirty = (s32)(1));
            }
        if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(save) + (u32)(4) * 1u))))), pp_ai((u32)(((s32)((u32)((((u32)(save) + (u32)(28) * 1u))) - (u32)((((u32)(save) + (u32)(4) * 1u)))) / 1))))) != pp_ld_s32(((u32)((((u32)(((u32)(save))) + (u32)((0)) * 1u)))))))
            {
                (dirty = (s32)(1));
                if (repair)
                    {
                        pp_st_s32(((u32)((((u32)(((u32)(save))) + (u32)((0)) * 1u)))), ((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(save) + (u32)(4) * 1u))))), pp_ai((u32)(((s32)((u32)((((u32)(save) + (u32)(28) * 1u))) - (u32)((((u32)(save) + (u32)(4) * 1u)))) / 1))))));
                        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(save)))), pp_ai((u32)(((u32)(4)))));
                    }
            }
        if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(save) + (u32)(32) * 1u))))), pp_ai((u32)(21)))) != pp_ld_s32(((u32)((((u32)(((u32)(save))) + (u32)((28)) * 1u)))))))
            {
                (dirty = (s32)(1));
                if (repair)
                    {
                        for ((i = (s32)(0)); (i < 21); (i++))
                            {
                                pp_call_v(0x800B4818u, "iii", "audio_bus_mix", 3, pp_ai((u32)(h)), pp_ai((u32)(((u8)(i)))), pp_ai((u32)(pp_ld_s8((0x80146108u + (u32)(i) * 1u)))));
                            }
                    }
            }
        if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(save) + (u32)(60) * 1u))))), pp_ai((u32)(11)))) != pp_ld_s32(((u32)((((u32)(((u32)(save))) + (u32)((56)) * 1u)))))))
            {
                (dirty = (s32)(1));
                if (repair)
                    {
                        pp_call_v(0x800C77C4u, "i", "func_800C77C4", 1, pp_ai((u32)(((u32)(((u32)(((u32)(pp_ld_u32(h)))) + (u32)(33) * 1u))))));
                        pp_st_u8(((((u32)(pp_ld_u32(h)))) + (u32)(43) * 1u), ((u8)(1)));
                        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((u32)(save) + (u32)(60) * 1u))))), pp_ai((u32)(((u32)(((u32)(((u32)(pp_ld_u32(h)))) + (u32)(33) * 1u))))), pp_ai((u32)(((u32)(11)))));
                        pp_st_s32(((u32)((((u32)(((u32)(save))) + (u32)((56)) * 1u)))), ((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(save) + (u32)(60) * 1u))))), pp_ai((u32)(11)))));
                        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(save) + (u32)(56) * 1u))))), pp_ai((u32)(((u32)(15)))));
                    }
            }
        if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(save) + (u32)(76) * 1u))))), pp_ai((u32)(16)))) != pp_ld_s32(((u32)((((u32)(((u32)(save))) + (u32)((72)) * 1u)))))))
            {
                (dirty = (s32)(1));
                if (repair)
                    {
                        (saved = (s8)(pp_ld_s8(0x8014978Cu)));
                        pp_st_s8(0x8014978Cu, ((s8)(0)));
                        for ((i = (s32)(21)); (i < 41); (i++))
                            {
                                pp_call_v(0x800B4818u, "iii", "audio_bus_mix", 3, pp_ai((u32)(h)), pp_ai((u32)(((u8)(i)))), pp_ai((u32)(pp_ld_s8((0x80146108u + (u32)(i) * 1u)))));
                            }
                        pp_st_s8(0x8014978Cu, saved);
                        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((u32)(save) + (u32)(72) * 1u))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(20)))));
                        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(save) + (u32)(72) * 1u))))), pp_ai((u32)(((u32)(20)))));
                    }
            }
        if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(save) + (u32)(96) * 1u))))), pp_ai((u32)(12)))) != pp_ld_s32(((u32)((((u32)(((u32)(save))) + (u32)((92)) * 1u)))))))
            {
                (dirty = (s32)(1));
                if (repair)
                    {
                        (saved = (s8)(pp_ld_s8(0x8014978Cu)));
                        pp_st_s8(0x8014978Cu, ((s8)(6)));
                        for ((i = (s32)(21)); (i < 41); (i++))
                            {
                                pp_call_v(0x800B4818u, "iii", "audio_bus_mix", 3, pp_ai((u32)(h)), pp_ai((u32)(((u8)(i)))), pp_ai((u32)(pp_ld_s8((0x80146108u + (u32)(i) * 1u)))));
                            }
                        pp_st_s8(0x8014978Cu, saved);
                        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((u32)(save) + (u32)(92) * 1u))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(16)))));
                        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(save) + (u32)(92) * 1u))))), pp_ai((u32)(((u32)(16)))));
                    }
            }
        if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(save) + (u32)(112) * 1u))))), pp_ai((u32)(16)))) != pp_ld_s32(((u32)((((u32)(((u32)(save))) + (u32)((108)) * 1u)))))))
            {
                (dirty = (s32)(1));
                if (repair)
                    {
                        (saved = (s8)(pp_ld_s8(0x8014978Cu)));
                        pp_st_s8(0x8014978Cu, ((s8)(14)));
                        for ((i = (s32)(21)); (i < 41); (i++))
                            {
                                pp_call_v(0x800B4818u, "iii", "audio_bus_mix", 3, pp_ai((u32)(h)), pp_ai((u32)(((u8)(i)))), pp_ai((u32)(pp_ld_s8((0x80146108u + (u32)(i) * 1u)))));
                            }
                        pp_st_s8(0x8014978Cu, saved);
                        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((u32)(save) + (u32)(108) * 1u))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(20)))));
                        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(save) + (u32)(108) * 1u))))), pp_ai((u32)(((u32)(20)))));
                    }
            }
        if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(save) + (u32)(132) * 1u))))), pp_ai((u32)(8)))) != pp_ld_s32(((u32)((((u32)(((u32)(save))) + (u32)((128)) * 1u)))))))
            {
                (dirty = (s32)(1));
                if (repair)
                    {
                        (saved = (s8)(pp_ld_s8(0x8014978Cu)));
                        pp_st_s8(0x8014978Cu, ((s8)(18)));
                        for ((i = (s32)(21)); (i < 41); (i++))
                            {
                                pp_call_v(0x800B4818u, "iii", "audio_bus_mix", 3, pp_ai((u32)(h)), pp_ai((u32)(((u8)(i)))), pp_ai((u32)(pp_ld_s8((0x80146108u + (u32)(i) * 1u)))));
                            }
                        pp_st_s8(0x8014978Cu, saved);
                        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((u32)(save) + (u32)(128) * 1u))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(12)))));
                        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(save) + (u32)(128) * 1u))))), pp_ai((u32)(((u32)(12)))));
                    }
            }
        for ((off = (s32)(0)); (off < 576); (off = (s32)((s32)off + (s32)(96))))
            {
                if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(144) * 1u)) + (u32)(off) * 1u))))), pp_ai((u32)(92)))) != pp_ld_s32(((u32)((((u32)(((u32)((((u32)(save) + (u32)(off) * 1u))))) + (u32)((140)) * 1u)))))))
                    {
                        (dirty = (s32)(1));
                        if (repair)
                            {
                                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(off) * 1u)) + (u32)(140) * 1u))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(96)))));
                                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(off) * 1u)) + (u32)(140) * 1u))))), pp_ai((u32)(((u32)(96)))));
                            }
                    }
            }
        for ((off = (s32)(0)); (off < 256); (off = (s32)((s32)off + (s32)(64))))
            {
                if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(1296) * 1u)) + (u32)(off) * 1u))))), pp_ai((u32)(60)))) != pp_ld_s32(((u32)((((u32)(((u32)((((u32)(save) + (u32)(off) * 1u))))) + (u32)((1292)) * 1u)))))))
                    {
                        (dirty = (s32)(1));
                        if (repair)
                            {
                                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(off) * 1u)) + (u32)(1292) * 1u))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(64)))));
                                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(off) * 1u)) + (u32)(1292) * 1u))))), pp_ai((u32)(((u32)(64)))));
                            }
                    }
            }
        for ((off = (s32)(0)); (off < 96); (off = (s32)((s32)off + (s32)(12))))
            {
                if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(1552) * 1u)) + (u32)(off) * 1u))))), pp_ai((u32)(8)))) != pp_ld_s32(((u32)((((u32)(((u32)((((u32)(save) + (u32)(off) * 1u))))) + (u32)((1548)) * 1u)))))))
                    {
                        (dirty = (s32)(1));
                        if (repair)
                            {
                                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(off) * 1u)) + (u32)(1548) * 1u))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(12)))));
                                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(off) * 1u)) + (u32)(1548) * 1u))))), pp_ai((u32)(((u32)(12)))));
                            }
                    }
            }
        for ((off = (s32)(0)); (off < 24); (off = (s32)((s32)off + (s32)(24))))
            {
                if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(1648) * 1u)) + (u32)(off) * 1u))))), pp_ai((u32)(20)))) != pp_ld_s32(((u32)((((u32)(((u32)((((u32)(save) + (u32)(off) * 1u))))) + (u32)((1644)) * 1u)))))))
                    {
                        (dirty = (s32)(1));
                        if (repair)
                            {
                                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(off) * 1u)) + (u32)(1644) * 1u))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(24)))));
                                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(off) * 1u)) + (u32)(1644) * 1u))))), pp_ai((u32)(((u32)(24)))));
                            }
                    }
            }
        for ((off = (s32)(0)); (off < 112); (off = (s32)((s32)off + (s32)(28))))
            {
                if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(1672) * 1u)) + (u32)(off) * 1u))))), pp_ai((u32)(24)))) != pp_ld_s32(((u32)((((u32)(((u32)((((u32)(save) + (u32)(off) * 1u))))) + (u32)((1668)) * 1u)))))))
                    {
                        (dirty = (s32)(1));
                        if (repair)
                            {
                                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(off) * 1u)) + (u32)(1668) * 1u))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(28)))));
                                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(((u32)(save) + (u32)(off) * 1u)) + (u32)(1668) * 1u))))), pp_ai((u32)(((u32)(28)))));
                            }
                    }
            }
        if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(save) + (u32)(1784) * 1u))))), pp_ai((u32)(72)))) != pp_ld_s32(((u32)((((u32)(((u32)(save))) + (u32)((1780)) * 1u)))))))
            {
                (dirty = (s32)(1));
                if (repair)
                    {
                        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((u32)(save) + (u32)(1780) * 1u))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(76)))));
                        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(save) + (u32)(1780) * 1u))))), pp_ai((u32)(((u32)(76)))));
                    }
            }
        for ((i = (s32)(0)); (i < 13); (i++))
            {
                (p = (u32)(((u32)(save) + (u32)((i * 16)) * 1u)));
                if ((((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(p) + (u32)(1860) * 1u))))), pp_ai((u32)(12)))) != pp_ld_s32(((u32)((((u32)(((u32)(p))) + (u32)((1856)) * 1u)))))))
                    {
                        (dirty = (s32)(1));
                        if (repair)
                            {
                                pp_draw_number(((u32)(h)), i);
                                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(p) + (u32)(1856) * 1u))))), pp_ai((u32)(((u32)(16)))));
                            }
                    }
            }
        return dirty;
    }
}

PPRet pp_thunk_draw_speedometer(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_draw_speedometer((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_draw_speedometer = { "draw_speedometer", 0x800C7818u, "ii", 'i', 32, pp_thunk_draw_speedometer, 'g' };
