/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CC8C8
 *   ROM addr : 0x800CC8C8   size: 316 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/codex_menu_a104/group.c (byte-matched; lock src/blob/groups/codex_menu_a104/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CC8C8.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_format_string_parse(u32 data, u32 size);
void pp_func_800CC8C8(u32 handle, u8 value);

static /* format_string_parse @ 0x800B466C: mechanically ported by port.py */
u32 pp_format_string_parse(u32 data, u32 size)
{
    {
        u32 cursor = (u32)(data);
        u32 result = (u32)(((u32)(0)));
        u32 value;
        while ((size != ((u32)(0))))
            {
                (value = (u32)(((u32)(pp_ld_u8(cursor)))));
                switch ((value & ((u32)(7))))
                    {
                        case ((u32)(0)):
                            (result = (u32)((u32)result - (u32)(value)));
                        (cursor++);
                        break;
                        case ((u32)(1)):
                            (result = (u32)((u32)result | (u32)(value)));
                        (cursor++);
                        break;
                        case ((u32)(2)):
                            (result = (u32)((u32)result & (u32)(value)));
                        (cursor++);
                        break;
                        case ((u32)(3)):
                            (result = (u32)((u32)result ^ (u32)(value)));
                        (cursor++);
                        break;
                        case ((u32)(4)):
                            (result = (u32)((u32)result * (u32)(value)));
                        (cursor++);
                        break;
                        case ((u32)(5)):
                            (result = (u32)pp_div_u32((u32)result, (u32)(value)));
                        (cursor++);
                        break;
                        default:
                            (result = (u32)((u32)result + (u32)(value)));
                        (cursor++);
                        break;
                    }
                (size--);
            }
        return result;
    }
}

/* func_800CC8C8 @ 0x800CC8C8: mechanically ported by port.py */
void pp_func_800CC8C8(u32 handle, u8 value)
{
    {
        u32 data = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/)));
        switch (((s32)(pp_ld_u8((data + (u32)(71) * 1u)))))
            {
                case 0:
                    case 1:
                        case 2:
                            case 3:
                                if ((((s32)(value)) == ((s32)(pp_ld_u8((data + (u32)(79) * 1u))))))
                                    return;
                pp_st_u8((data + (u32)(79) * 1u), value);
                pp_st_u32(((u32)((((u32)(data) + (u32)(72) * 1u)))), pp_format_string_parse(((u32)(data) + (u32)(76) * 1u), ((u32)(16))));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(data) + (u32)(72) * 1u)))))), pp_ai((u32)(20)));
                break;
                case 6:
                    if ((((s32)(value)) == ((s32)(pp_ld_u8((data + (u32)(99) * 1u))))))
                        return;
                pp_st_u8((data + (u32)(99) * 1u), value);
                pp_st_u32(((u32)((((u32)(data) + (u32)(92) * 1u)))), pp_format_string_parse(((u32)(data) + (u32)(96) * 1u), ((u32)(12))));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(data) + (u32)(92) * 1u)))))), pp_ai((u32)(16)));
                break;
                case 4:
                    if ((((s32)(value)) == ((s32)(pp_ld_u8((data + (u32)(115) * 1u))))))
                        return;
                pp_st_u8((data + (u32)(115) * 1u), value);
                pp_st_u32(((u32)((((u32)(data) + (u32)(108) * 1u)))), pp_format_string_parse(((u32)(data) + (u32)(112) * 1u), ((u32)(16))));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(data) + (u32)(108) * 1u)))))), pp_ai((u32)(20)));
                break;
                case 5:
                    if ((((s32)(value)) == ((s32)(pp_ld_u8((data + (u32)(135) * 1u))))))
                        return;
                pp_st_u8((data + (u32)(135) * 1u), value);
                pp_st_u32(((u32)((((u32)(data) + (u32)(128) * 1u)))), pp_format_string_parse(((u32)(data) + (u32)(132) * 1u), ((u32)(8))));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(data) + (u32)(128) * 1u)))))), pp_ai((u32)(12)));
                break;
            }
    }
}

PPRet pp_thunk_func_800CC8C8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800CC8C8((u32)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CC8C8 = { "func_800CC8C8", 0x800CC8C8u, "ii", 'v', 32, pp_thunk_func_800CC8C8, 'g' };
