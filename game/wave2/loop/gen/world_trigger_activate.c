/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : world_trigger_activate
 *   ROM addr : 0x800EE5DC   size: 464 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/near_miss_B101/world_trigger_activate_address_views.c:world_trigger_activate (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/world_trigger_activate.c. */
#include "pp_rt.h"

void pp_world_trigger_activate(void);

/* world_trigger_activate @ 0x800EE5DC: mechanically ported by port.py */
void pp_world_trigger_activate(void)
{
    PP_FRAME(_fp, 8);
    {
        pp_st_u32((_fp + 0), ((u32)(0)));
        u32 framebuffer;
        u32 pending = (u32)(((u32)(((u32)(0x80035471u)))));
        u32 current = (u32)(((u32)(((u32)(0x80035470u)))));
        u32 render = (u32)(((u32)(((u32)(0x80035472u)))));
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x8002ECF8u)), pp_ai((u32)((_fp + 0))), pp_ai((u32)(1))));
        switch (((s32)(pp_ld_s16(((((u32)(pp_ld_u32((_fp + 0))))) + 0 /*EventMessage.type*/)))))
            {
                case 4:
                    pp_call_v(0x800205E4u, "", "func_800205E4", 0);
                pp_call_v(0x80001E58u, "", "apply_display_mode", 0);
                pp_call_i(0x80006DA0u, "i", "osSetIntMask", 1, pp_ai((u32)(((u32)(1)))));
                pp_st_s16(((u32)(((u32)(0x801525F0u)))), ((s16)(0)));
                pp_call_v(0x800A13E8u, "", "check_mpath_save", 0);
                pp_st_s8(0x8011EAE0u, ((s8)(0)));
                for (; ; )
                    {
                    }
                case 1:
                    (framebuffer = (u32)(pp_call_i(0x80007790u, "", "osViGetCurrentFramebuffer", 0)));
                if (((((((pp_call_i(0x800077D0u, "", "osViGetFramebuffer", 0) == framebuffer) && (!pp_ld_s8(pending))) && (!pp_ld_s8(current))) && (!pp_ld_s8(render))) && (pp_ld_u32(((((u32)(((u32)(0x8002E8E8u))))) + 636 /*FrameOwnerView.framebuffer*/)) != pp_ld_u32(((u32)(((u32)(0x8002EB98u))))))) && (pp_ld_u32(((u32)(((u32)(0x80114730u))))) < ((u32)(2)))))
                    {
                        pp_st_s32(0x80151AE0u, 0);
                        pp_call_v(0x800EDDC0u, "", "attract_or_transition", 0);
                        pp_st_s8(current, ((s8)(1)));
                        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x8002ECC0u)), pp_ai((u32)(((u32)(0x80142D90u)))), pp_ai((u32)(1))));
                    }
                ({ u32 _t1 = 0x80151AE0u; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; });
                break;
                case 2750:
                    pp_st_s8(render, ((s8)(0)));
                pp_call_v(0x800EDACCu, "", "world_collision_response", 0);
                ({ u32 _t2 = 0x8015F72Du; pp_st_s8(_t2, (s8)((s32)pp_ld_s8(_t2) ^ (s32)(1))); });
                ({ u32 _t3 = 0x80114730u; u32 _o = pp_ld_u32(_t3); u32 _n = (u32)(_o + 1); pp_st_u32(_t3, _n); _o; });
                break;
                case 2:
                    ({ u32 _t4 = 0x80115BCCu; pp_st_s32(_t4, (s32)((s32)pp_ld_s32(_t4) ^ (s32)(1))); });
                ({ u32 _t5 = 0x80114730u; u32 _o = pp_ld_u32(_t5); u32 _n = (u32)(_o - 1); pp_st_u32(_t5, _n); _o; });
                break;
            }
    }
}

PPRet pp_thunk_world_trigger_activate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_world_trigger_activate();
    return r;
}
const PPPortInfo pp_info_world_trigger_activate = { "world_trigger_activate", 0x800EE5DCu, "", 'v', 32, pp_thunk_world_trigger_activate, 'g' };
