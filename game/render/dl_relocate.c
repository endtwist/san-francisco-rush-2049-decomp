/*
 * dl_relocate — relocates the addresses inside a loaded display list.
 *
 * Walks the list (with a ten-entry return stack of its own) and adds `base` to
 * the low 24 bits of the address word of every command that carries one (vertex
 * load, the 0xDA/0xDC/0xDD/0xDE family, 0xE1 pairs and the 0xFD+ image commands).
 * With seg < 0 the existing segment nibble is kept, otherwise it is replaced by
 * seg & 15. The first vertex-load command also passes its relocated address to
 * dl_vtx_records_mark with `flag`. A 0xE0 command with sub-code 1 whose bit
 * (1 << index) is not set in `mask` is rewritten into a 0xDE01 branch to its
 * relocated address.
 *
 * ROM: 0x80096734 (716 bytes)
 */
#include "pp_rt.h"

void pp_dl_relocate(u32 dl, s32 base, s32 seg, s32 flag, u32 mask);

void pp_dl_relocate(u32 dl, s32 base, s32 seg, s32 flag, u32 mask)
{
    PP_FRAME(_fp, 144);
    {
        u32 w4new;
        u32 saved;
        u8 op;
        u8 op2;
        s32 first;
        u32 a3;
        u32 sp;
        u32 cmd;
        first = 1;
        pp_st_u32(_fp + 0 + 0 * 4u, dl);
        sp = _fp + 0 + 0 * 4u;
        do
            {
                cmd = pp_ld_u32(sp);
                op = (u8)((pp_ld_u32(cmd + 0 * 4u) & 4278190080u) >> 24);
                if ((op & 192) == 64 || (op & 192) == 128 || (op >= 9 && op < 64) || (op >= 192 && op < 214))
                    {
                        goto next;
                    }
                op2 = (u8)((pp_ld_u32(cmd + 2 * 4u) & 4278190080u) >> 24);
                if (op == 1 || op == 221 || op == 222 || op == 218 || op == 220 || (op == 225 && (op2 == 4 || op2 == 221)) || op >= 253)
                    {
                        if (seg < 0)
                            {
                                w4new = (pp_ld_u32(cmd + 1 * 4u) & 251658240) | ((pp_ld_u32(cmd + 1 * 4u) + (u32)base) & 16777215);
                            }
                        else
                            {
                                w4new = ((pp_ld_u32(cmd + 1 * 4u) + (u32)base) & 16777215) | (u32)((seg & 15) << 24);
                            }
                        pp_st_u32(cmd + 1 * 4u, w4new);
                    }
                if (op < 5)
                    {
                        if (op == 1)
                            {
                                if (first != 0)
                                    {
                                        first = 0;
                                        pp_call_v(0x800966D8u, "ii", "dl_vtx_records_mark", 2, pp_ai((u32)(s32)w4new), pp_ai((u32)flag));
                                    }
                            }
                        else
                            if (op == 4)
                                {
                                    pp_st_u32(sp, saved);
                                }
                    }
                else
                    {
                        switch ((s32)op)
                            {
                                case 219:
                                    case 220:
                                        case 221:
                                            break;
                                case 222:
                                    pp_st_u32(sp, pp_ld_u32(sp) + 8 * 1u);
                                break;
                                case 223:
                                    ({ u32 _o = sp; sp -= 4u; _o; });
                                break;
                                case 224:
                                    a3 = pp_ld_u32(cmd + 0 * 4u) & 65535;
                                if (((pp_ld_u32(cmd + 0 * 4u) & 16711680) >> 16) == 1 && !((u32)(1 << a3) & mask))
                                    {
                                        if (seg < 0)
                                            {
                                                w4new = (pp_ld_u32(cmd + 1 * 4u) & 251658240) | ((pp_ld_u32(cmd + 1 * 4u) + (u32)base) & 16777215);
                                            }
                                        else
                                            {
                                                w4new = ((pp_ld_u32(cmd + 1 * 4u) + (u32)base) & 16777215) | (u32)((seg & 15) << 24);
                                            }
                                        pp_st_u32(cmd + 0 * 4u, 3724607488u);
                                        pp_st_u32(cmd + 1 * 4u, w4new);
                                    }
                                break;
                                case 225:
                                    saved = pp_ld_u32(cmd + 1 * 4u);
                                break;
                            }
                    }
next:
                if (op != 222)
                    {
                        if (sp >= _fp + 0 + 0 * 4u)
                            {
                                pp_st_u32(sp, pp_ld_u32(sp) + 8 * 1u);
                            }
                    }
            }
        while (sp >= _fp + 0 + 0 * 4u && sp < _fp + 0 + 10 * 4u);
    }
}

PPRet pp_thunk_dl_relocate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_dl_relocate(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_dl_relocate = { "dl_relocate", 0x80096734u, "iiiii", 'v', 32, pp_thunk_dl_relocate, 'g' };
