/* OVERRIDE (hand-fixed) — forked from the tools/port2/loop/gen.py output below.
 * Fix: camera_update_a callback is 0x800951E0 (ROM 800991A0/A4: lui a3,0x8009;
 * addiu a3,a3,0x51e0); the draft passed 0x800952E0 (ROM callee faulted).
 *   function : func_80098FB8
 *   ROM addr : 0x80098FB8   size: 756 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/ipa-groups/codex_effect_lists_b132/group.c:func_80098FB8 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_80098FB8.c. */
#include "pp_rt.h"

void pp_func_80098FB8(void);

/* func_80098FB8 @ 0x80098FB8: mechanically ported by port.py */
void pp_func_80098FB8(void)
{
    PP_FRAME(_fp, 8);
    {
        u32 effect;
        u32 next;
        u32 node;
        s32 i;
        if (pp_ld_s8(0x8011023Cu))
            {
                pp_call_v(0x80098AE4u, "", "engine_sound_sync", 0);
                pp_call_v(0x800988D8u, "", "func_800988D8", 0);
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
                pp_st_u32((0x80143F58u + 8 /*Tree.root*/), ((u32)(0)));
                pp_st_s32((0x80143F58u + 4 /*Tree.count*/), 0);
                pp_st_s32(0x80110250u, 0);
                pp_st_s32(0x8011024Cu, 0);
                (effect = (u32)(((u32)(pp_ld_u32((0x80144020u + 8 /*List.head*/))))));
                while (effect)
                    {
                        (next = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(effect))) + (u32)((0)) * 1u)))))));
                        if ((!((s32)pp_call_i(0x800987E8u, "i", "entity_state_check", 1, pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(effect))) + (u32)((60)) * 1u)))))))))))
                            {
                                if (pp_ld_s8(((u32)((((u32)(((u32)(effect))) + (u32)((25)) * 1u))))))
                                    pp_call_v(0x800959DCu, "i", "audio_pitch_adjust", 1, pp_ai((u32)(effect)));
                                else
                                    pp_call_v(0x80095800u, "i", "audio_effect_setup", 1, pp_ai((u32)(effect)));
                            }
                        else
                            {
                                pp_st_s32(((u32)((((u32)(((u32)(effect))) + (u32)((28)) * 1u)))), ((s32)pp_call_i(0x80098710u, "i", "func_80098710", 1, pp_ai((u32)(effect)))));
                                (node = (u32)((pp_ld_u32(0x80110248u) + (u32)(pp_ld_s32((0x80143F58u + 4 /*Tree.count*/))) * 12u)));
                                pp_st_u32((node + 8 /*TreeNode.object*/), effect);
                                pp_call_v(0x80098620u, "iii", "camera_update_b", 3, pp_ai((u32)(0x80143F58u)), pp_ai((u32)((0x80143F58u + 8 /*Tree.root*/))), pp_ai((u32)(node)));
                            }
                        (effect = (u32)(next));
                    }
                pp_st_s32(0x80110278u, ((s32)(pp_ld_u32((0x80144020u + 4 /*List.count*/)))));
                pp_st_s32(0x80110280u, 0);
                pp_st_s32(0x8011027Cu, 0);
                (effect = (u32)(pp_ld_u32(0x80144C58u)));
                while (effect)
                    {
                        (next = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(effect))) + (u32)((0)) * 1u)))))));
                        if ((!pp_ld_s8(((u32)((((u32)(((u32)(effect))) + (u32)((25)) * 1u)))))))
                            {
                                ({ u32 _t1 = ((u32)((((u32)(((u32)(effect))) + (u32)((32)) * 1u)))); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) - (f32)(0x1.0000000000000p+0f))); });
                                if ((pp_ld_f32(((u32)((((u32)(((u32)(effect))) + (u32)((32)) * 1u))))) < (-0x1.4000000000000p+3f)))
                                    {
                                        pp_call_v(0x80095800u, "i", "audio_effect_setup", 1, pp_ai((u32)(effect)));
                                        (effect = (u32)(next));
                                        continue;
                                    }
                            }
                        if ((pp_ld_s32(((u32)((((u32)(((u32)(effect))) + (u32)((16)) * 1u))))) == 1))
                            ({ u32 _t2 = 0x8011027Cu; s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _o; });
                        else
                            ({ u32 _t3 = 0x80110280u; s32 _o = pp_ld_s32(_t3); s32 _n = (s32)(_o + 1); pp_st_s32(_t3, _n); _o; });
                        pp_st_s32(((u32)((((u32)(((u32)(effect))) + (u32)((28)) * 1u)))), ((s32)pp_call_i(0x80098710u, "i", "func_80098710", 1, pp_ai((u32)(effect)))));
                        (node = (u32)((pp_ld_u32(0x80110248u) + (u32)(pp_ld_s32((0x80143F58u + 4 /*Tree.count*/))) * 12u)));
                        pp_st_u32((node + 8 /*TreeNode.object*/), effect);
                        pp_call_v(0x80098620u, "iii", "camera_update_b", 3, pp_ai((u32)(0x80143F58u)), pp_ai((u32)((0x80143F58u + 8 /*Tree.root*/))), pp_ai((u32)(node)));
                        (effect = (u32)(next));
                    }
                pp_st_s32((_fp + 0), 0);
                pp_call_v(0x80098574u, "iiii", "camera_update_a", 4, pp_ai((u32)(0x80143F58u)), pp_ai((u32)(pp_ld_u32((0x80143F58u + 8 /*Tree.root*/)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(0x800951E0u)));   /* w2 fix: was 0x800952E0 */
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                for ((i = (s32)(0)); (i < pp_ld_s32(0x80110250u)); (i++))
                    ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801427A8u)))), pp_ai((u32)(pp_ld_u32((0x80143CF0u + (u32)(i) * 4u)))), pp_ai((u32)(0))));
                for ((i = (s32)(0)); (i < pp_ld_s32(0x8011024Cu)); (i++))
                    ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801427A8u)))), pp_ai((u32)(pp_ld_u32((0x80143AE8u + (u32)(i) * 4u)))), pp_ai((u32)(0))));
            }
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        pp_call_v(0x80097CA0u, "", "camera_transform", 0);
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_func_80098FB8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80098FB8();
    return r;
}
const PPPortInfo pp_info_func_80098FB8 = { "func_80098FB8", 0x80098FB8u, "", 'v', 32, pp_thunk_func_80098FB8, 'o' };
