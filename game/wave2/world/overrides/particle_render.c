/* wave-2 hand port (gamecore/wave2/world/overrides).
 *   function : particle_render   ROM addr : 0x800B8650   size: 448 bytes
 *   source   : hand-decompiled from the ROM disassembly (tools/port2/world/wdis.py);
 *              the only C candidate (work/game/audio/particle_render/base.c) is an empty stub.
 * -O3 IPA body: clobbers s0-s7/fp without saving (ROM callers expect that; C callers
 * do not care). slot_state_setup takes its argument in s2 (callee map 800B4200 s2).
 * Lays out four player-name columns: widest name (s6), widest label (s3), count (s7). */
#include "pp_rt.h"

#define OBJ_MGR_UPDATE(p) ((u32)pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai(p), pp_ai((u32)-1)))

void pp_particle_render(void)
{
    PP_FRAME(fp, 0x38);                   /* char buf[0x38] at ROM sp+0x48 */
    u32 buf = fp;
    u32 n = 0, wname = 0, wlabel = 0;
    s32 i;
    pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_v(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(11));
    pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    for (i = 0; i < 4; i++) {
        u32 base = 0x8017A4E0u, v;
        if (pp_ld_s8(0x8011AD40u + (u32)i) != 1)
            continue;
        n++;
        u32 name = pp_ld_u32(pp_ld_u32(base + 0x10) + (u32)pp_ld_u16(pp_ld_u32(base + 0xC) + 0x52) * 4u + (u32)i * 4u);
        v = OBJ_MGR_UPDATE(name);
        if (wname < v) {
            name = pp_ld_u32(pp_ld_u32(base + 0x10) + (u32)pp_ld_u16(pp_ld_u32(base + 0xC) + 0x52) * 4u + (u32)i * 4u);
            wname = OBJ_MGR_UPDATE(name);
        }
        if (i == 2) {
            u32 e = pp_ld_u32(base + 0x10) + (u32)pp_ld_u16(pp_ld_u32(base + 0xC) + 0x54) * 4u;
            pp_call_v(0x800B4360u, "iiii", "fcvt_wrapper", 4, pp_ai(buf), pp_ai(0x8012267Cu),
                      pp_ai(pp_ld_u32(e)), pp_ai(pp_ld_u32(e + 4)));
            v = OBJ_MGR_UPDATE(buf);
            if (wlabel < v) wlabel = OBJ_MGR_UPDATE(buf);
        } else {
            v = OBJ_MGR_UPDATE(0x80122684u);
            if (wlabel < v) wlabel = OBJ_MGR_UPDATE(0x80122688u);
        }
    }
    {
        u32 s0 = 0x8011AD70u;
        pp_st_u32(s0 + 4, wname + wlabel + 10);
        u32 v = (u32)(s16)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0);
        pp_st_u32(s0 + 8, v * n);
        s32 w = (s32)pp_ld_u32(s0 + 4);
        s32 x = 160 - w / 2;
        pp_st_u32(s0 + 0, (u32)x);
        pp_st_u32(s0 + 0xC, (u32)x + wname + 5);
    }
}

PPRet pp_thunk_particle_render(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_particle_render();
    return r;
}
const PPPortInfo pp_info_particle_render = { "particle_render", 0x800B8650u, "", 'v', 32, pp_thunk_particle_render, 'o' };
