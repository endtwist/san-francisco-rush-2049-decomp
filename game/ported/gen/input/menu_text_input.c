/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_text_input
 *   ROM addr : 0x800CDAE0   size: 348 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/groups/codex_menu_a87/group.c (byte-matched; lock src/blob/groups/codex_menu_a87/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/menu_text_input.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_format_string_parse(u32 data, u32 size);
void pp_menu_text_input(u32 handle, s32 selector, u8 value);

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

/* menu_text_input @ 0x800CDAE0: mechanically ported by port.py */
void pp_menu_text_input(u32 handle, s32 selector, u8 value)
{
    {
        u32 data = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/)));
        switch (selector)
            {
                case 0:
                    case 1:
                        case 2:
                            if ((((s32)(value)) == ((s32)(pp_ld_u8((data + (u32)(76) * 1u))))))
                                break;
                pp_st_u8((data + (u32)(76) * 1u), value);
                pp_st_u32(((u32)((((u32)(data) + (u32)(72) * 1u)))), pp_format_string_parse(((u32)(data) + (u32)(76) * 1u), ((u32)(16))));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(data) + (u32)(72) * 1u)))))), pp_ai((u32)(20)));
                break;
                case 6:
                    if ((((s32)(value)) == ((s32)(pp_ld_u8((data + (u32)(96) * 1u))))))
                        break;
                pp_st_u8((data + (u32)(96) * 1u), value);
                pp_st_u32(((u32)((((u32)(data) + (u32)(92) * 1u)))), pp_format_string_parse(((u32)(data) + (u32)(96) * 1u), ((u32)(12))));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(data) + (u32)(92) * 1u)))))), pp_ai((u32)(16)));
                break;
                case 4:
                    if ((((s32)(value)) == ((s32)(pp_ld_u8((data + (u32)(112) * 1u))))))
                        break;
                pp_st_u8((data + (u32)(112) * 1u), value);
                pp_st_u32(((u32)((((u32)(data) + (u32)(108) * 1u)))), pp_format_string_parse(((u32)(data) + (u32)(112) * 1u), ((u32)(16))));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(data) + (u32)(108) * 1u)))))), pp_ai((u32)(20)));
                break;
                case 5:
                    if ((((s32)(value)) == ((s32)(pp_ld_u8((data + (u32)(132) * 1u))))))
                        break;
                pp_st_u8((data + (u32)(132) * 1u), value);
                pp_st_u32(((u32)((((u32)(data) + (u32)(128) * 1u)))), pp_format_string_parse(((u32)(data) + (u32)(132) * 1u), ((u32)(8))));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(data) + (u32)(128) * 1u)))))), pp_ai((u32)(12)));
                break;
                default:
                    return;
            }
        pp_call_v(0x800CDA90u, "ii", "object_byte71_set_sync", 2, pp_ai((u32)(handle)), pp_ai((u32)(selector)));
    }
}

PPRet pp_thunk_menu_text_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_text_input((u32)a[0].v.i, (s32)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_menu_text_input = { "menu_text_input", 0x800CDAE0u, "iii", 'v', 32, pp_thunk_menu_text_input, 'g' };
