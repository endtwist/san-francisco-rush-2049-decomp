/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_80100D5C   ROM addr : 0x80100D5C   size: 252 bytes
 *   source   : cloud/work/registered-heads/seeds/func_80102448/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_80100D5C.c. */
#include "pp_rt.h"

void pp_func_80100D5C(s32 ipa_t1, s32 ipa_t2, u32 arg2, s32 ipa_t3, s32 ipa_t4);

/* func_80100D5C @ 0x80100D5C: mechanically ported by port.py */
void pp_func_80100D5C(s32 ipa_t1, s32 ipa_t2, u32 arg2, s32 ipa_t3, s32 ipa_t4)
{
    {
        s32 temp_v1;
        s32 temp_v1_2;
        s32 temp_v1_3;
        s32 temp_v1_4;
        s32 temp_v1_5;
        (temp_v1 = (s32)(pp_ld_s32(0x80149438u)));
        pp_st_s32(0x80149438u, (temp_v1 + 8));
        pp_st_s32(((u32)((((u32)(((u32)(temp_v1))) + (u32)((4)) * 1u)))), 0);
        pp_st_s32(((u32)((((u32)(((u32)(temp_v1))) + (u32)((0)) * 1u)))), ((s32)(3875536896u)));
        (temp_v1_2 = (s32)(pp_ld_s32(0x80149438u)));
        pp_st_s32(0x80149438u, (temp_v1_2 + 8));
        pp_st_s32(((u32)((((u32)(((u32)(temp_v1_2))) + (u32)((4)) * 1u)))), 1048576);
        pp_st_s32(((u32)((((u32)(((u32)(temp_v1_2))) + (u32)((0)) * 1u)))), ((s32)(3992977408u)));
        (temp_v1_3 = (s32)(pp_ld_s32(0x80149438u)));
        pp_st_s32(0x80149438u, (temp_v1_3 + 8));
        pp_st_s32(((u32)((((u32)(((u32)(temp_v1_3))) + (u32)((0)) * 1u)))), ((s32)(4194304000u)));
        pp_st_s32(((u32)((((u32)(((u32)(temp_v1_3))) + (u32)((4)) * 1u)))), ((s32)(((((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(arg2))) + (u32)((3)) * 1u))))))) | ((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(arg2))) + (u32)((0)) * 1u))))))) << 24))) | ((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(arg2))) + (u32)((1)) * 1u))))))) << 16))) | ((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(arg2))) + (u32)((2)) * 1u))))))) << 8)))))));
        (temp_v1_4 = (s32)(pp_ld_s32(0x80149438u)));
        pp_st_s32(0x80149438u, (temp_v1_4 + 8));
        pp_st_s32(((u32)((((u32)(((u32)(temp_v1_4))) + (u32)((4)) * 1u)))), ((s32)(4294833915u)));
        pp_st_s32(((u32)((((u32)(((u32)(temp_v1_4))) + (u32)((0)) * 1u)))), ((s32)(4244635647u)));
        (temp_v1_5 = (s32)(pp_ld_s32(0x80149438u)));
        pp_st_s32(0x80149438u, (temp_v1_5 + 8));
        pp_st_s32(((u32)((((u32)(((u32)(temp_v1_5))) + (u32)((0)) * 1u)))), ((s32)((((((u32)(((((((ipa_t1 + ipa_t2)) & 1023)) << 14)))) | 4127195136u) | ((u32)(((((((ipa_t3 + ipa_t4)) & 1023)) * 4)))))))));
        pp_st_s32(((u32)((((u32)(((u32)(temp_v1_5))) + (u32)((4)) * 1u)))), ((s32)(((((((ipa_t1 & 1023)) << 14)) | ((((ipa_t3 & 1023)) * 4)))))));
        pp_st_s32(0x8014A248u, (-1));
    }
}

PPRet pp_thunk_func_80100D5C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80100D5C((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_func_80100D5C = { "func_80100D5C", 0x80100D5Cu, "iiiii", 'v', 32, pp_thunk_func_80100D5C, 'g' };
