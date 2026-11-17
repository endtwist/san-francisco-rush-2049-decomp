/*
 * display_list_traverse — walks an N64 display list, recursing into sub-lists.
 *
 * Reads 32-bit words from dl until the end-display-list command (0xDF). A
 * branch/call command (0xDE) has its address resolved (segment nibble cleared,
 * or 0x80000000 added when the top byte is zero); with flags & 8 an address equal
 * to `match` is overwritten with `replace`. A call recurses unless flags & 4;
 * a branch (word0 bit 16 set) continues at the target. A 0xE1 command whose
 * second word is an address, followed by an opcode 0x04 command, is followed
 * when flags & 2 (continue there) or flags & 1 (recurse) and skipped otherwise.
 * Any other command goes to the callback `cb` (if nonzero), which returns its
 * length in words, else it is skipped as two words.
 *
 * ROM: 0x800963E8 (468 bytes)
 */
#include "pp_rt.h"

void pp_display_list_traverse(u32 dl, u32 match, u32 replace, s32 flags, u32 cb);

void pp_display_list_traverse(u32 dl, u32 match, u32 replace, s32 flags, u32 cb)
{
    {
        u32 w0;
        u32 addr;
        while (pp_ld_u32(dl) != 3741319168u)
            {
                if ((pp_ld_u32(dl) & 4278190080u) == 3724541952u)
                    {
                        w0 = pp_ld_u32(({ u32 _o = dl; dl += 4u; _o; }));
                        addr = pp_ld_u32(dl);
                        if (addr & 251658240)
                            {
                                addr = addr & 4043309055u;
                            }
                        else
                            if (!(addr & 4278190080u))
                                {
                                    addr = addr + 2147483648u;
                                }
                        if ((flags & 8) && addr == match)
                            {
                                pp_st_u32(dl, replace);
                            }
                        ({ u32 _o = dl; dl += 4u; _o; });
                        if (!(w0 & 16711680))
                            {
                                if (!(flags & 4))
                                    {
                                        pp_display_list_traverse(addr, match, replace, flags, cb);
                                    }
                            }
                        else
                            {
                                dl = addr;
                            }
                    }
                else
                    if ((pp_ld_u32(dl) & 4278190080u) == 3774873600u)
                        {
                            addr = pp_ld_u32(dl + 1 * 4u);
                            dl += 2 * 4u;
                            if (addr & 251658240)
                                {
                                    addr = addr & 4043309055u;
                                }
                            else
                                if (!(addr & 4278190080u))
                                    {
                                        addr = addr + 2147483648u;
                                    }
                            if ((pp_ld_u32(dl) & 4278190080u) == 67108864)
                                {
                                    dl += 2 * 4u;
                                    if (flags & 2)
                                        {
                                            dl = addr;
                                        }
                                    else
                                        if (flags & 1)
                                            {
                                                pp_display_list_traverse(addr, match, replace, flags, cb);
                                            }
                                }
                            else
                                {
                                    dl += 2 * 4u;
                                }
                        }
                    else
                        if (cb != 0)
                            {
                                dl += (u32)(s32)pp_call_i(cb, "i", "indirect", 1, pp_ai(dl)) * 4u;
                            }
                        else
                            {
                                dl += 2 * 4u;
                            }
            }
    }
}

PPRet pp_thunk_display_list_traverse(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_display_list_traverse(a[0].v.i, a[1].v.i, a[2].v.i, (s32)a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_display_list_traverse = { "display_list_traverse", 0x800963E8u, "iiiii", 'v', 32, pp_thunk_display_list_traverse, 'g' };
