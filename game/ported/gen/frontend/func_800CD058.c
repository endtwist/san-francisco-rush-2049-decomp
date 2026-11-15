/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CD058
 *   ROM addr : 0x800CD058   size: 156 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/menu_save_options/group.c (byte-matched; lock src/blob/groups/menu_save_options/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CD058.c (see docs/058). */
#include "pp_rt.h"

static void pp_draw_number(u32 p, s32 idx);
static void pp_func_800CCCCC(u32 h);
static s32 pp_func_800CCEFC(u32 h);
void pp_func_800CD058(u32 h);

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

static /* func_800CCCCC @ 0x800CCCCC: mechanically ported by port.py */
void pp_func_800CCCCC(u32 h)
{
    {
        u32 data;
        s32 i;
        s8 saved;
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(pp_ld_u32(h))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(44)))));
        (data = (u32)(((u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((44)) * 1u))))))))));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(data)))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(2064)))));
        pp_st_u8((data + (u32)(12) * 1u), ((u8)(16)));
        pp_call_v(0x800C77C4u, "i", "func_800C77C4", 1, pp_ai((u32)(((u32)(((u32)(data) + (u32)(60) * 1u))))));
        pp_st_u8((data + (u32)(70) * 1u), ((u8)(1)));
        pp_st_s32(((u32)((((u32)(((u32)(data))) + (u32)((56)) * 1u)))), ((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(data) + (u32)(60) * 1u))))), pp_ai((u32)(11)))));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((u32)(((u32)(pp_ld_u32(h)))) + (u32)(33) * 1u))))), pp_ai((u32)(((u32)(((u32)(data) + (u32)(60) * 1u))))), pp_ai((u32)(((u32)(11)))));
        for ((i = (s32)(0)); (i < 13); (i++))
            {
                pp_draw_number(((u32)(h)), i);
            }
        for ((i = (s32)(0)); (i < 21); (i++))
            {
                pp_call_v(0x800B4818u, "iii", "audio_bus_mix", 3, pp_ai((u32)(h)), pp_ai((u32)(((u8)(i)))), pp_ai((u32)(((s8)pp_call_i(0x800CCB40u, "i", "func_800CCB40", 1, pp_ai((u32)(i)))))));
            }
        (saved = (s8)(pp_ld_s8(0x8014978Cu)));
        for (pp_st_s8(0x8014978Cu, ((s8)(0))); (((s32)(pp_ld_s8(0x8014978Cu))) < 19); ({ u32 _t1 = 0x8014978Cu; s8 _o = pp_ld_s8(_t1); s8 _n = (s8)(_o + 1); pp_st_s8(_t1, _n); _o; }))
            {
                for ((i = (s32)(21)); (i < 41); (i++))
                    {
                        pp_call_v(0x800B4818u, "iii", "audio_bus_mix", 3, pp_ai((u32)(h)), pp_ai((u32)(((u8)(i)))), pp_ai((u32)(((s8)pp_call_i(0x800CCB40u, "i", "func_800CCB40", 1, pp_ai((u32)(i)))))));
                    }
            }
        pp_st_s8(0x8014978Cu, saved);
        for (pp_st_u8((data + (u32)(71) * 1u), ((u8)(0))); (((s32)(pp_ld_u8((data + (u32)(71) * 1u)))) < 7); ({ u32 _t2 = (data + (u32)(71) * 1u); u8 _o = pp_ld_u8(_t2); u8 _n = (u8)(_o + 1); pp_st_u8(_t2, _n); _o; }))
            {
                pp_call_v(0x800CCA04u, "ii", "func_800CCA04", 2, pp_ai((u32)(h)), pp_ai((u32)(2)));
                pp_call_v(0x800CC8C8u, "ii", "func_800CC8C8", 2, pp_ai((u32)(h)), pp_ai((u32)(2)));
            }
        pp_st_u8((data + (u32)(71) * 1u), ((u8)(0)));
    }
}

static /* func_800CCEFC @ 0x800CCEFC: mechanically ported by port.py */
s32 pp_func_800CCEFC(u32 h)
{
    {
        u32 obj;
        u32 data;
        s32 i;
        (obj = (u32)(((u32)(pp_ld_u32(h)))));
        if ((pp_ld_u32(((u32)((((u32)(((u32)(obj))) + (u32)((44)) * 1u))))) != (((u32)(0)))))
            {
                return 1;
            }
        pp_call_v(0x800A2990u, "iii", "drone_set_catchup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(obj))) + (u32)((8)) * 1u))))))), pp_ai((u32)(0)), pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(obj))) + (u32)((8)) * 1u))))))))) + (u32)((64)) * 1u))))))));
        (data = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(obj))) + (u32)((8)) * 1u))))))))) + (u32)((72)) * 1u)))))));
        if ((data == ((u32)((((u32)(0)))))))
            {
                return 0;
            }
        pp_st_u32(((u32)((((u32)(((u32)(obj))) + (u32)((44)) * 1u)))), data);
        if ((((s32)pp_call_i(0x800C7818u, "ii", "draw_speedometer", 2, pp_ai((u32)(h)), pp_ai((u32)(0)))) && (!((s32)pp_call_i(0x800C7818u, "ii", "draw_speedometer", 2, pp_ai((u32)(h)), pp_ai((u32)(1)))))))
            {
                return 0;
            }
        pp_call_v(0x800CCE5Cu, "ii", "func_800CCE5C", 2, pp_ai((u32)(h)), pp_ai((u32)(((u32)(((u32)(obj) + (u32)(33) * 1u))))));
        if ((((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai((u32)(((u32)(((u32)(obj) + (u32)(20) * 1u))))), pp_ai((u32)(((u32)(0x801211CCu)))))) == 0))
            {
                pp_st_s8(0x801164A1u, ((s8)(1)));
                for ((i = (s32)(1)); (i < 21); (i++))
                    {
                    }
                pp_st_s16((0x801164A4u + (u32)(14) * 2u), ((s16)(1)));
                pp_st_s16((0x801164A4u + (u32)(15) * 2u), ((s16)(1)));
                pp_st_s16((0x801164A4u + (u32)(16) * 2u), ((s16)(1)));
                pp_st_s8(0x801148E4u, ((s8)(1)));
            }
        return 1;
    }
}

/* func_800CD058 @ 0x800CD058: mechanically ported by port.py */
void pp_func_800CD058(u32 h)
{
    {
        if ((pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))) != 0))
            {
                if (pp_func_800CCEFC(h))
                    {
                        pp_call_v(0x800A2680u, "i", "AdjustSpeed", 1, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(h)))) + (u32)((8)) * 1u))))))));
                    }
            }
        else
            {
                pp_func_800CCCCC(h);
            }
    }
}

PPRet pp_thunk_func_800CD058(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800CD058((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CD058 = { "func_800CD058", 0x800CD058u, "i", 'v', 32, pp_thunk_func_800CD058, 'g' };
