/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_80100B8C   ROM addr : 0x80100B8C   size: 408 bytes
 *   source   : cloud/work/s20261004/E/oc2.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_80100B8C.c. */
#include "pp_rt.h"

s32 pp_func_80100B8C(s32 arg0);

/* func_80100B8C @ 0x80100B8C: mechanically ported by port.py */
s32 pp_func_80100B8C(s32 arg0)
{
    {
        s32 old;
        pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0x0.0p+0f));
        pp_st_s32(0x80118E20u, 1);
        pp_st_s32(0x80118E24u, 1);
        if ((((s32)(pp_ld_s8(0x801613E8u))) == 1))
            {
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(((u32)(((u32)(0)))))), pp_ai((u32)(1))));
                (old = (s32)(((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(13))))));
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(22)));
                pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai((u32)(160)), pp_ai((u32)(10)), pp_ai((u32)(320)), pp_ai((u32)(110)), pp_ai((u32)((-1))), pp_ai((u32)(0)), pp_ai((u32)(0x8012029Cu)));
                pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai((u32)(160)), pp_ai((u32)(190)), pp_ai((u32)(320)), pp_ai((u32)(110)), pp_ai((u32)((-1))), pp_ai((u32)(0)), pp_ai((u32)(pp_ld_u32((pp_ld_u32(0x8017A4E4u) + (u32)(33) * 4u)))));
            }
        else
            {
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(((u32)(((u32)(0)))))), pp_ai((u32)(1))));
                (old = (s32)(((s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(11))))));
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(22)));
                pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai((u32)(160)), pp_ai((u32)(185)), pp_ai((u32)(320)), pp_ai((u32)(110)), pp_ai((u32)((-1))), pp_ai((u32)(0)), pp_ai((u32)(pp_ld_u32((pp_ld_u32(0x8017A4E4u) + (u32)(32) * 4u)))));
            }
        pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(1)));
        pp_st_s32(0x80118E24u, 3);
        pp_st_s32(0x80118E20u, 0);
        pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af((-0x1.0000000000000p+0f)));
        return 1;
    }
}

PPRet pp_thunk_func_80100B8C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80100B8C((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80100B8C = { "func_80100B8C", 0x80100B8Cu, "i", 'i', 32, pp_thunk_func_80100B8C, 'g' };
