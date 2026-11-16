/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : object_manager_update
 *   ROM addr : 0x800B3FA4   size: 532 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/codex_sound_channel_extra/object_manager_update.c (byte-matched; lock src/blob/groups/codex_sound_channel_extra/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/object_manager_update.c (see docs/058). */
#include "pp_rt.h"

s32 pp_object_manager_update(u32 str, s16 maxlen);

/* object_manager_update @ 0x800B3FA4: mechanically ported by port.py */
s32 pp_object_manager_update(u32 str, s16 maxlen)
{
    {
        s32 width;
        s32 pos;
        s32 wide;
        s32 ch;
        s32 step;
        s32 prev;
        u32 s;
        pp_call_v(0x800B3D18u, "i", "sound_update_channel", 1, pp_ai((u32)(0)));
        (pos = (s32)(0));
        if ((((s32)(pp_ld_u8((str + (u32)(0) * 1u)))) == 255))
            {
                (s = (u32)(((u32)(str) + (u32)(1) * 1u)));
                (wide = (s32)(1));
                (step = (s32)(2));
            }
        else
            {
                (s = (u32)(str));
                (wide = (s32)(0));
                (step = (s32)(1));
            }
        (width = (s32)(0));
        (str = (u32)(((u32)(0))));
        (prev = (s32)((-1)));
        while (((((((s32)(maxlen)) < 0) || (((s32)(str)) < ((s32)(maxlen))))) && (((((s32)(pp_ld_u8((s + (u32)(pos) * 1u)))) != 0) || ((wide && (((s32)(pp_ld_u8((s + (u32)((pos + 1)) * 1u)))) != 0)))))))
            {
                if (pp_ld_u8((pp_ld_u32(0x801497F0u) + 9 /*FontHdr.monospace*/)))
                    {
                        (width = (s32)((s32)width + (s32)((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 6 /*FontHdr.fixedWidth*/)))) + ((s32)(pp_ld_s8(0x80149B70u)))))));
                        (prev = (s32)(ch));
                    }
                else
                    {
                        if (wide)
                            {
                                (ch = (s32)((((((s32)(pp_ld_u8((s + (u32)(pos) * 1u)))) << 8)) | ((s32)(pp_ld_u8((s + (u32)((pos + 1)) * 1u)))))));
                            }
                        else
                            {
                                (ch = (s32)(((s32)(pp_ld_u8((s + (u32)(pos) * 1u))))));
                            }
                        if (((ch == 32) || (ch >= 256)))
                            {
                                (width = (s32)((s32)width + (s32)(((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 7 /*FontHdr.spaceWidth*/)))))));
                                (ch = (s32)((-1)));
                                (prev = (s32)((-1)));
                            }
                        else
                            {
                                if ((ch == 10))
                                    {
                                        break;
                                    }
                                (ch = (s32)(((s32)(pp_ld_s16((0x80149878u + (u32)(ch) * 2u))))));
                                if ((ch < 0))
                                    {
                                        (width = (s32)((s32)width + (s32)(((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 7 /*FontHdr.spaceWidth*/)))))));
                                        (prev = (s32)(ch));
                                    }
                                else
                                    {
                                        (width = (s32)((s32)width + (s32)((((((s32)(pp_ld_u8(((pp_ld_u32(0x80149800u) + (u32)(ch) * 12u) + 8 /*Glyph.right*/)))) - ((s32)(pp_ld_u8(((pp_ld_u32(0x80149800u) + (u32)(ch) * 12u) + 6 /*Glyph.left*/))))) + ((s32)(pp_ld_s8(0x80149B70u)))) + 1))));
                                        if (((prev > 0) && ((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 10 /*FontHdr.kerning*/))))))
                                            {
                                                (width = (s32)((s32)width - (s32)(((s32)(pp_ld_u8((pp_ld_u32(((pp_ld_u32(0x80149800u) + (u32)(ch) * 12u) + 0 /*Glyph.kern*/)) + (u32)(prev) * 1u)))))));
                                            }
                                        (prev = (s32)(ch));
                                    }
                            }
                    }
                (pos = (s32)((s32)pos + (s32)(step)));
                (str++);
            }
        return (width - ((s32)(pp_ld_s8(0x80149B70u))));
    }
}

PPRet pp_thunk_object_manager_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_object_manager_update((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_object_manager_update = { "object_manager_update", 0x800B3FA4u, "ii", 'i', 32, pp_thunk_object_manager_update, 'g' };
