/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : object_type7_create_alt
 *   ROM addr : 0x800DB7B4   size: 104 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/object_type7_create_alt.c (byte-matched; lock src/blob/object_type7_create_alt.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/object_type7_create_alt.c (see docs/058). */
#include "pp_rt.h"

void pp_object_type7_create_alt(void);

/* object_type7_create_alt @ 0x800DB7B4: mechanically ported by port.py */
void pp_object_type7_create_alt(void)
{
    {
        u32 sp1C;
        u32 temp_v0;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        temp_v0 = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
        sp1C = temp_v0;
        pp_st_s8(temp_v0 + 2 * 1u, 7);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(sp1C), pp_ai(0));
    }
}

PPRet pp_thunk_object_type7_create_alt(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_object_type7_create_alt();
    return r;
}
const PPPortInfo pp_info_object_type7_create_alt = { "object_type7_create_alt", 0x800DB7B4u, "", 'v', 32, pp_thunk_object_type7_create_alt, 'g' };
