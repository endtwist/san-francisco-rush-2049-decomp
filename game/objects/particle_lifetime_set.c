/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : particle_lifetime_set   ROM addr : 0x800B8374   size: 732 bytes
 *   source   : cloud/work/frontier/w10b/particle_lifetime_set/base.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/particle_lifetime_set.c. */
#include "pp_rt.h"

void pp_particle_lifetime_set(void);

/* particle_lifetime_set @ 0x800B8374: mechanically ported by port.py */
void pp_particle_lifetime_set(void)
{
    PP_FRAME(_fp, 56);
    {
        s32 i;
        s32 k;
        f32 scale;
        f32 left;
        f32 top;
        f32 right;
        f32 bottom;
        u32 list;
        pp_st_s32(0x801391E4u, 1025);
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                pp_copy((_fp + 52), 0x8011464Cu, 4u);
                pp_st_u32(0x80114638u, pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)(0x801202E8u)), pp_ai((u32)((_fp + 48))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(1))));
                (scale = (f32)(((f32)(pp_ld_s32(0x801391E4u)))));
                (right = (f32)((pp_ld_f32((((((0x80114264u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 224u) + 0 /*.slot*/) + (u32)(i) * 56u) + 0 /*.rect*/) + (u32)(1) * 4u)) * scale)));
                (bottom = (f32)((pp_ld_f32((((((0x80114264u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 224u) + 0 /*.slot*/) + (u32)(i) * 56u) + 0 /*.rect*/) + (u32)(3) * 4u)) * scale)));
                (left = (f32)((pp_ld_f32((((((0x80114264u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 224u) + 0 /*.slot*/) + (u32)(i) * 56u) + 0 /*.rect*/) + (u32)(0) * 4u)) * scale)));
                (top = (f32)((pp_ld_f32((((((0x80114264u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 224u) + 0 /*.slot*/) + (u32)(i) * 56u) + 0 /*.rect*/) + (u32)(2) * 4u)) * scale)));
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), right);
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), bottom);
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), scale);
                pp_st_f32(((_fp + 0) + (u32)(3) * 4u), left);
                pp_st_f32(((_fp + 0) + (u32)(4) * 4u), bottom);
                pp_st_f32(((_fp + 0) + (u32)(5) * 4u), scale);
                pp_st_f32(((_fp + 0) + (u32)(6) * 4u), left);
                pp_st_f32(((_fp + 0) + (u32)(7) * 4u), top);
                pp_st_f32(((_fp + 0) + (u32)(8) * 4u), scale);
                pp_st_f32(((_fp + 0) + (u32)(9) * 4u), right);
                pp_st_f32(((_fp + 0) + (u32)(10) * 4u), top);
                pp_st_f32(((_fp + 0) + (u32)(11) * 4u), scale);
                pp_st_u32((0x80114628u + (u32)(i) * 4u), pp_call_i(0x800A78BCu, "iiiiii", "func_800A78BC", 6, pp_ai((u32)(4)), pp_ai((u32)((_fp + 0))), pp_ai((u32)(pp_ld_u16((_fp + 48)))), pp_ai((u32)((_fp + 52))), pp_ai((u32)((pp_ld_u32(((0x801145D4u + (u32)(pp_ld_s16(0x80151AD0u)) * 16u) + (u32)(i) * 4u)) | ((u32)(4624))))), pp_ai((u32)(1))));
                ({ u32 _t1 = (pp_ld_u32((0x80114628u + (u32)(i) * 4u)) + 2 /*.flags*/); pp_st_u16(_t1, (u16)((s32)pp_ld_u16(_t1) & (s32)(32767))); });
                if ((pp_ld_s32((0x8011463Cu + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 4u)) == 1))
                    {
                        (list = (u32)(pp_ld_u32((0x80114628u + (u32)(i) * 4u))));
                        for ((k = (s32)(0)); (k < ((s32)(pp_ld_s16((list + 0 /*.count*/))))); (k++))
                            {
                                pp_st_s16((((list + 20 /*.pts*/) + (u32)(k) * 20u) + 0 /*.x*/), pp_f2i_s16(pp_ld_f32((((((0x80114264u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 224u) + 0 /*.slot*/) + (u32)(i) * 56u) + 24 /*.xs*/) + (u32)(k) * 4u))));
                                pp_st_s16((((list + 20 /*.pts*/) + (u32)(k) * 20u) + 2 /*.y*/), pp_f2i_s16(pp_ld_f32((((((0x80114264u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 224u) + 0 /*.slot*/) + (u32)(i) * 56u) + 40 /*.ys*/) + (u32)(k) * 4u))));
                            }
                    }
            }
        if ((pp_ld_u32(0x801174B4u) & ((u32)(128))))
            {
                pp_st_u32(0x80114624u, pp_call_i(0x800B37E8u, "iiii", "sound_control", 4, pp_ai((u32)(((s16)(0)))), pp_ai((u32)(((s16)(0)))), pp_ai((u32)(0x8011421Cu)), pp_ai((u32)(((s16)(2))))));
            }
        else
            {
                pp_st_u32(0x80114624u, pp_call_i(0x800B37E8u, "iiii", "sound_control", 4, pp_ai((u32)(((s16)(0)))), pp_ai((u32)(((s16)(0)))), pp_ai((u32)(0x801141D4u)), pp_ai((u32)(((s16)(2))))));
            }
    }
}

PPRet pp_thunk_particle_lifetime_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_particle_lifetime_set();
    return r;
}
const PPPortInfo pp_info_particle_lifetime_set = { "particle_lifetime_set", 0x800B8374u, "", 'v', 32, pp_thunk_particle_lifetime_set, 'g' };
