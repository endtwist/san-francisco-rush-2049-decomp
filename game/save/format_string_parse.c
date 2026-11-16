/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : format_string_parse
 *   ROM addr : 0x800B466C   size: 180 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/codex_hash_a80/group.c (byte-matched; lock src/blob/groups/codex_hash_a80/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/format_string_parse.c (see docs/058). */
#include "pp_rt.h"

u32 pp_format_string_parse(u32 data, u32 size);

/* format_string_parse @ 0x800B466C: mechanically ported by port.py */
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

PPRet pp_thunk_format_string_parse(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_format_string_parse((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_format_string_parse = { "format_string_parse", 0x800B466Cu, "ii", 'i', 32, pp_thunk_format_string_parse, 'g' };
