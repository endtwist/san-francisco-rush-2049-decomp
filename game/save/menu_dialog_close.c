/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_dialog_close
 *   ROM addr : 0x800CD6E0   size: 104 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/codex_menu_records_a88/group.c (byte-matched; lock src/blob/groups/codex_menu_records_a88/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/menu_dialog_close.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_format_string_parse(u32 data, u32 size);
void pp_menu_dialog_close(u32 handle, u8 kind);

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

/* menu_dialog_close @ 0x800CD6E0: mechanically ported by port.py */
void pp_menu_dialog_close(u32 handle, u8 kind)
{
    {
        u32 record = (u32)(((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)((((s32)(kind)) * 28)) * 1u)) + (u32)(1668) * 1u));
        pp_st_u32(((u32)(record)), pp_format_string_parse(((u32)(record) + (u32)(4) * 1u), ((u32)(24))));
        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)(record)))), pp_ai((u32)(28)));
    }
}

PPRet pp_thunk_menu_dialog_close(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_dialog_close((u32)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_menu_dialog_close = { "menu_dialog_close", 0x800CD6E0u, "ii", 'v', 32, pp_thunk_menu_dialog_close, 'g' };
