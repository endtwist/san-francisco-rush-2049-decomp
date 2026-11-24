/*
 * nl_dl.c -- display-list passes of the original resource loader, on byte command buffers (nl_dl.h).
 *
 * Each function follows the ROM function it is named for command by command: the loaders' result
 * must equal the original's byte for byte, quirks included (a branch resumes one command after its
 * target; a 0xE1 not followed by opcode 4 skips the following command in the traversal).
 */
#include "nl_dl.h"

static int in_buf(const u8 *p, const u8 *lo, const u8 *hi, size_t n)
{
    return p >= lo && p + n <= hi;
}

/* the extent of the host block holding the pointer, via the address map */
static int block_of(const NlAddrMap *m, const u8 *p, const u8 **lo, const u8 **hi)
{
    const NlMapEnt *e = nl_map_find_host(m, p);
    if (!e)
        return 0;
    *lo = (const u8 *)e->host;
    *hi = *lo + e->size;
    return 1;
}

void nl_dl_vtx_records_mark(const NlAddrMap *m, u32 vtx, int flag, NlDlStats *st)
{
    u8 *v = (u8 *)nl_map_host(m, vtx);
    const u8 *lo, *hi;
    if (!v || !block_of(m, v, &lo, &hi)) {
        st->unresolved++;
        return;
    }
    for (;;) {
        if (!in_buf(v, lo, hi, 16)) {
            st->overrun++;
            return;
        }
        u32 keep = nl_be16(v + 6);
        if (!(keep & 0x4000)) {
            nl_put16(v + 6, keep | 0x4000);
            if (flag) {
                u32 t = keep & 511;
                if (t != 0) {
                    s16 old = (s16)nl_be16(v + 8);
                    nl_put16(v + 8, (u32)(((t << 5) - (u32)(s32)old) & 0xFFFF));
                }
            }
        }
        if (!(keep & 0x8000))
            return;
        v += 16;
    }
}

void nl_dl_relocate(const NlAddrMap *m, u8 *dl, const u8 *limit, u32 base, int seg, int flag, u32 mask,
                    NlDlStats *st)
{
    const u8 *lo, *hi;
    u8 *stack[10];
    int sp = 0, first = 1;
    u32 saved = 0, w4new = 0;

    if (!block_of(m, dl, &lo, &hi)) {
        lo = dl;
        hi = limit;
    }
    (void)limit;
    stack[0] = dl;
    do {
        u8 *cmd = stack[sp];
        u8 op, op2;
        if (!in_buf(cmd, lo, hi, 8)) {
            st->overrun++;
            return;
        }
        op = cmd[0];
        if ((op & 192) == 64 || (op & 192) == 128 || (op >= 9 && op < 64) || (op >= 192 && op < 214)) {
            /* a command that is no address carrier: step past it */
            if (sp >= 0)
                stack[sp] += 8;
            continue;
        }
        op2 = in_buf(cmd + 8, lo, hi, 1) ? cmd[8] : 0;
        if (op == 1 || op == 221 || op == 222 || op == 218 || op == 220 || (op == 225 && (op2 == 4 || op2 == 221)) ||
            op >= 253) {
            u32 w1 = nl_be32(cmd + 4);
            if (seg < 0)
                w4new = (w1 & 251658240u) | ((w1 + base) & 16777215u);
            else
                w4new = ((w1 + base) & 16777215u) | (u32)((seg & 15) << 24);
            nl_put32(cmd + 4, w4new);
        }
        if (op < 5) {
            if (op == 1) {
                if (first) {
                    first = 0;
                    nl_dl_vtx_records_mark(m, w4new, flag, st);
                }
            } else if (op == 4) {
                /* the ROM stores the saved address word into the stack slot, then steps it by one command */
                u8 *t = (u8 *)nl_map_host(m, saved);
                if (!t) {
                    st->unresolved++;
                    return;
                }
                stack[sp] = t;
            }
        } else {
            switch (op) {
            case 219:
            case 220:
            case 221:
                break;
            case 222:
                stack[sp] = cmd + 8;
                break;
            case 223:
                sp--;
                break;
            case 224: {
                u32 w0 = nl_be32(cmd);
                u32 a3 = w0 & 65535u;
                if (((w0 & 16711680u) >> 16) == 1 && !((u32)(1u << (a3 & 31)) & mask)) {
                    u32 w1 = nl_be32(cmd + 4);
                    if (seg < 0)
                        w4new = (w1 & 251658240u) | ((w1 + base) & 16777215u);
                    else
                        w4new = ((w1 + base) & 16777215u) | (u32)((seg & 15) << 24);
                    nl_put32(cmd, 3724607488u);
                    nl_put32(cmd + 4, w4new);
                }
                break;
            }
            case 225:
                saved = nl_be32(cmd + 4);
                break;
            }
        }
        if (op != 222) {
            if (sp >= 0)
                stack[sp] += 8;
        }
    } while (sp >= 0 && sp < 10);
}

void nl_dl_image_addrs_rebase(u8 *start, const u8 *end, u32 base)
{
    for (u8 *g = start; g + 8 <= end; g += 8) {
        u8 cmd = g[0];
        if ((cmd & 192) != 64 && (cmd & 192) != 128 && (cmd < 9 || cmd >= 64) && (cmd < 192 || cmd >= 214)) {
            u8 next = g + 8 < end ? g[8] : 0;
            if (cmd == 253 || (cmd == 225 && next == 4)) {
                u32 w1 = nl_be32(g + 4);
                nl_put32(g + 4, (w1 & 251658240u) | ((w1 + base) & 16777215u));
            }
        }
    }
}

/* ---- mirror mode ---------------------------------------------------------------------------------- */
static u32 norm_addr(u32 addr)
{
    if (addr & 251658240u)
        return addr & 4043309055u;
    if (!(addr & 4278190080u))
        return addr + 2147483648u;
    return addr;
}

static void flip_cmd(u8 *c)
{
    u32 first = nl_be32(c);
    u32 opc = first & 4278190080u;
    if (opc == 83886080u) {
        nl_put32(c, (first & 4294901760u) | ((first & 65280u) >> 8) | ((first & 255u) << 8));
    } else if (opc == 117440512u || opc == 100663296u) {
        u32 second = nl_be32(c + 4);
        nl_put32(c, (first & 4294901760u) | ((first & 65280u) >> 8) | ((first & 255u) << 8));
        nl_put32(c + 4, (second & 4294901760u) | ((second & 65280u) >> 8) | ((second & 255u) << 8));
    }
}

static void traverse(const NlAddrMap *m, u8 *dl, NlDlStats *st, int depth)
{
    const u8 *lo, *hi;
    if (depth > 64 || !block_of(m, dl, &lo, &hi)) {
        st->unresolved++;
        return;
    }
    for (;;) {
        if (!in_buf(dl, lo, hi, 8)) {
            st->overrun++;
            return;
        }
        u32 w0 = nl_be32(dl);
        if (w0 == 3741319168u)
            return;
        if ((w0 & 4278190080u) == 3724541952u) {
            u32 addr = norm_addr(nl_be32(dl + 4));
            u8 *t = (u8 *)nl_map_host(m, addr);
            dl += 8;
            if (!t) {
                st->unresolved++;
                if (w0 & 16711680u)
                    return;
                continue;
            }
            if (!(w0 & 16711680u))
                traverse(m, t, st, depth + 1);
            else
                dl = t;
        } else if ((w0 & 4278190080u) == 3774873600u) {
            u32 addr = norm_addr(nl_be32(dl + 4));
            dl += 8;
            if (!in_buf(dl, lo, hi, 8)) {
                st->overrun++;
                return;
            }
            if ((nl_be32(dl) & 4278190080u) == 67108864u) {
                u8 *t = (u8 *)nl_map_host(m, addr);
                dl += 8;
                if (!t) {
                    st->unresolved++;
                    return;
                }
                dl = t;   /* flags & 2: continue there */
            } else {
                dl += 8;
            }
        } else {
            flip_cmd(dl);
            dl += 8;
        }
    }
}

void nl_dl_flip_winding(const NlAddrMap *m, u8 *dl, NlDlStats *st)
{
    traverse(m, dl, st, 0);
}
