/* OVERRIDE (address fix) — wave2/loop.
 *   function : world_trigger_activate   ROM addr 0x800EE5DC   size 464 bytes
 *   forked from: gen/world_trigger_activate.c (near_miss_B101 attempt, NOT byte-matched)
 *   reason   : the case-2 message (type 2) toggles the word at 0x801161CC: ROM 0x800EE774
 *              lui t7,0x8011 / lw t7,0x61CC(t7) / xori t8,t7,1 / sw t8,0x61CC(at). The attempt
 *              source toggled 0x80115BCC instead. Evidence: harvest misc (docs/080 sec. 6)
 *              real entry captures (battle2p, race1p, pakcreate, misc_race3p, misc_pakload,
 *              misc_pakpoke): REF 0x801161CC 1->0 and 0x80115BCC untouched, CAND 0x80115BCC
 *              6->7 and 0x801161CC untouched (dumps/harvest10/misc/findings.txt). The 48 old
 *              direct cases never delivered a type-2 message. Only change: that address.
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

void pp_world_trigger_activate(void);

/* world_trigger_activate @ 0x800EE5DC: mechanically ported by port.py */
void pp_world_trigger_activate(void)
{
    PP_FRAME(_fp, 8);
    {
        pp_st_u32(_fp + 0, 0);
        u32 framebuffer;
        u32 pending = 0x80035471u;
        u32 current = 0x80035470u;
        u32 render = 0x80035472u;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x8002ECF8u), pp_ai(_fp + 0), pp_ai(1));
        switch ((s32)pp_ld_s16(pp_ld_u32(_fp + 0) + 0 /*EventMessage.type*/))
            {
                case 4:
                    pp_call_v(0x800205E4u, "", "func_800205E4", 0);
                pp_call_v(0x80001E58u, "", "apply_display_mode", 0);
                pp_call_i(0x80006DA0u, "i", "osSetIntMask", 1, pp_ai(1));
                pp_st_s16(0x801525F0u, 0);
                pp_call_v(0x800A13E8u, "", "check_mpath_save", 0);
                pp_st_s8(0x8011EAE0u, 0);
                for (; ; )
                    {
                    }
                case 1:
                    framebuffer = pp_call_i(0x80007790u, "", "osViGetCurrentFramebuffer", 0);
                if (pp_call_i(0x800077D0u, "", "osViGetFramebuffer", 0) == framebuffer && !pp_ld_s8(pending) && !pp_ld_s8(current) && !pp_ld_s8(render) && pp_ld_u32(0x8002E8E8u + 636 /*FrameOwnerView.framebuffer*/) != pp_ld_u32(0x8002EB98u) && pp_ld_u32(0x80114730u) < 2)
                    {
                        pp_st_s32(0x80151AE0u, 0);
                        pp_call_v(0x800EDDC0u, "", "attract_or_transition", 0);
                        pp_st_s8(current, 1);
                        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x8002ECC0u), pp_ai(0x80142D90u), pp_ai(1));
                    }
                pp_st_s32(0x80151AE0u, pp_ld_s32(0x80151AE0u) + 1);
                break;
                case 2750:
                    pp_st_s8(render, 0);
                pp_call_v(0x800EDACCu, "", "world_collision_response", 0);
                pp_st_s8(0x8015F72Du, (s8)(pp_ld_s8(0x8015F72Du) ^ 1));
                pp_st_u32(0x80114730u, pp_ld_u32(0x80114730u) + 1);
                break;
                case 2:
                    pp_st_s32(0x801161CCu, pp_ld_s32(0x801161CCu) ^ 1);
                pp_st_u32(0x80114730u, pp_ld_u32(0x80114730u) - 1);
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
