/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : func_800CD104
 *   ROM addr : 0x800CD104   size: 1088 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/menu_save_options/group.c : func_800CD104 (draft_c, whole)
 *   oracle   : UNTESTED 0/0 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

static void pp_draw_number(u32 p, s32 idx);
static void pp_func_800CCCCC(u32 h);
u32 pp_func_800CD104(s32 id, u32 name);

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

/* func_800CD104 @ 0x800CD104: mechanically ported by port.py */
u32 pp_func_800CD104(s32 id, u32 name)
{
    PP_FRAME(_fp, 32);
    {
        u32 entry;
        u32 data;
        u32 created;
        u32 node;
        u32 rec;
        u32 list;
        s32 attempt;
        s32 i;
        s32 power;
        s32 k;
        u32 src;
        u32 dig;
        u32 num;
        s32 c;
        (list = (u32)((0x80144D60u + (u32)(id) * 16u)));
        (num = (u32)(((_fp + 8) + (u32)(9) * 1u)));
        (attempt = (s32)(0));
        do
            {
                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)((_fp + 8))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(17)))));
                pp_copy(((u32)((_fp + 8))), ((u32)(0x801211F8u)), 9u);
                for ((i = (s32)(0)); (i < 6); (i++))
                    {
                        (c = (s32)(((s32)(pp_ld_u8((name + (u32)(i) * 1u))))));
                        if ((c == 0))
                            {
                                break;
                            }
                        if ((((((((((((((c >= 65) && (c <= 90))) || (((c >= 48) && (c <= 57)))) || (c == 46)) || (c == 58)) || (c == 33)) || (c == 64)) || (c == 42)) || (c == 45)) || (c == 61)) || (c == 39)) || (c == 32)))
                            {
                                pp_st_u8(((_fp + 8) + (u32)((8 + i)) * 1u), pp_ld_u8((name + (u32)(i) * 1u)));
                            }
                        else
                            {
                                pp_st_u8(((_fp + 8) + (u32)((8 + i)) * 1u), ((u8)(42)));
                            }
                    }
                if ((attempt > 0))
                    {
                        ((s32)pp_call_i(0x80004990u, "iiii", "sprintf", 4, pp_ai((u32)((_fp + 0))), pp_ai((u32)(((u32)(0x80121204u)))), pp_ai((u32)(5)), pp_ai((u32)(attempt))));
                        (dig = (u32)(((_fp + 0) + (u32)(4) * 1u)));
                        for ((i = (s32)(4)); (i >= 0); (i--))
                            {
                                (power = (s32)(1));
                                (k = (s32)((4 - i)));
                                while ((k--))
                                    {
                                        (power = (s32)((s32)power * (s32)(10)));
                                    }
                                if ((((attempt >= power) || (((s32)(pp_ld_u8(src))) != 48)) || (((s32)(pp_ld_u8(((_fp + 8) + (u32)((9 + i)) * 1u)))) == 0)))
                                    {
                                        pp_st_u8(((_fp + 8) + (u32)((9 + i)) * 1u), pp_ld_u8(src));
                                    }
                                (src--);
                            }
                    }
                for ((node = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(list))) + (u32)((8)) * 1u))))))); (node != ((u32)((((u32)(0)))))); (node = (u32)(pp_ld_u32(((u32)(pp_ld_u32(node)))))))
                    {
                        if (((((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai((u32)(((u32)(((u32)(((u32)(pp_ld_u32(node)))) + (u32)(18) * 1u))))), pp_ai((u32)(((u32)((_fp + 8))))))) == 0) && (((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai((u32)(((u32)(((u32)(((u32)(pp_ld_u32(node)))) + (u32)(53) * 1u))))), pp_ai((u32)(((u32)(0x801211DCu)))))) == 0)))
                            {
                                break;
                            }
                    }
                (attempt++);
            }
        while ((node != ((u32)((((u32)(0)))))));
        (created = (u32)(pp_call_i(0x800A2D4Cu, "iiiiii", "track_process_main", 6, pp_ai((u32)(id)), pp_ai((u32)((_fp + 8))), pp_ai((u32)(0x801211E0u)), pp_ai((u32)(((u32)(2064)))), pp_ai((u32)(13636)), pp_ai((u32)(1314018629)))));
        if ((created == ((u32)((((u32)(0)))))))
            {
                return ((u32)((((u32)(0)))));
            }
        (entry = (u32)(((u32)(((0x8013C128u + (u32)(pp_ld_u8(((((u32)(pp_ld_u32(created)))) + (u32)(16) * 1u))) * 64u) + (u32)(pp_ld_u8(((((u32)(pp_ld_u32(created)))) + (u32)(17) * 1u))) * 4u)))));
        (rec = (u32)(((0x8013E5D8u + (u32)(pp_ld_u8(((((u32)(pp_ld_u32(created)))) + (u32)(16) * 1u))) * 768u) + (u32)(pp_ld_u8(((((u32)(pp_ld_u32(created)))) + (u32)(17) * 1u))) * 48u)));
        pp_st_u32(entry, ((u32)(rec)));
        pp_st_u32(((u32)((((u32)(((u32)(rec))) + (u32)((44)) * 1u)))), pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(created)))) + (u32)((72)) * 1u))))));
        (data = (u32)(((u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(created)))) + (u32)((72)) * 1u))))))))));
        pp_func_800CCCCC(entry);
        pp_st_u32(((u32)((((u32)(((u32)(rec))) + (u32)((8)) * 1u)))), created);
        pp_st_u32(((u32)((((u32)(((u32)(pp_ld_u32(created)))) + (u32)((8)) * 1u)))), ((u32)(0x80094C28u)));
        pp_st_u32(((u32)((((u32)(((u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(rec))) + (u32)((8)) * 1u))))))))) + (u32)((12)) * 1u)))), ((u32)(0x800949D4u)));
        pp_st_s32(((u32)((((u32)(((u32)(data))) + (u32)((4)) * 1u)))), pp_ld_s32((0x8002E8E8u + (u32)(159) * 4u)));
        pp_st_s32(((u32)((((u32)(((u32)(data))) + (u32)((8)) * 1u)))), (((((s32)(entry)) << 3)) | id));
        pp_call_v(0x800A473Cu, "ii", "func_800A473C", 2, pp_ai((u32)(((u32)(((u32)(data) + (u32)(13) * 1u))))), pp_ai((u32)(name)));
        pp_st_s32(((u32)((((u32)(((u32)(data))) + (u32)((0)) * 1u)))), ((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(data) + (u32)(4) * 1u))))), pp_ai((u32)(((s32)((u32)((((u32)(data) + (u32)(28) * 1u))) - (u32)((((u32)(data) + (u32)(4) * 1u)))) / 1))))));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((u32)(rec) + (u32)(20) * 1u))))), pp_ai((u32)(((u32)(((u32)(data) + (u32)(13) * 1u))))), pp_ai((u32)(((u32)(13)))));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((u32)(rec) + (u32)(12) * 1u))))), pp_ai((u32)(((u32)(((u32)(data) + (u32)(4) * 1u))))), pp_ai((u32)(((u32)(8)))));
        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(rec))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(data)))), pp_ai((u32)(((u32)(2064)))));
        ((s32)pp_call_i(0x800A2378u, "ii", "MaxPathZeroControls", 2, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(rec))) + (u32)((8)) * 1u))))))), pp_ai((u32)(0))));
        ((s32)pp_call_i(0x800A21A4u, "ii", "track_collision_setup", 2, pp_ai((u32)(((s32)(pp_ld_u8(((((u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(rec))) + (u32)((8)) * 1u))))))))) + (u32)(16) * 1u)))))), pp_ai((u32)(1))));
        for ((node = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(0x8012E6D8u))) + (u32)((8)) * 1u))))))); (node != ((u32)((((u32)(0)))))); (node = (u32)(pp_ld_u32(((u32)(pp_ld_u32(node)))))))
            {
                if ((((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai((u32)(((u32)(((u32)(((u32)(pp_ld_u32(node)))) + (u32)(20) * 1u))))), pp_ai((u32)(((u32)(((u32)(rec) + (u32)(20) * 1u))))))) > 0))
                    {
                        break;
                    }
            }
        pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(((u32)(0x8012E6D8u)))), pp_ai((u32)(entry)), pp_ai((u32)(node)));
        return entry;
    }
}

PPRet pp_thunk_func_800CD104(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800CD104((s32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CD104 = { "func_800CD104", 0x800CD104u, "ii", 'i', 32, pp_thunk_func_800CD104, 'g' };
