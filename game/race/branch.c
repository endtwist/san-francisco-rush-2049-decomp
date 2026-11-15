/* gamecore/race/branch.c — hand decompilation of the road-branch remap
 * (docs/066 sec. 3):
 *   0x800D3430 race_branch_remap (92 bytes)  — entry used by
 *              race_distance_update 0x800ECC18 when a car is on a branch;
 *   0x800D2FA8 race_branch_map   (1160 bytes) — maps (node, pos) on a branch
 *              road to the equivalent (node, pos) further along, following
 *              the node graph recursively until the main road (node < 0) or
 *              a typed node.
 *
 * Runs on the RDRAM mirror (ported/rt/pp_rt.h). Callees through pp_call:
 *   0x800D2DCC  node/pos -> main-road position (5 args, a4 = 0)
 *   0x800D2E94  find the branch's merge (7 args)
 *   0x800D2CDC  final interpolation, writes *out_node / *out_pos (5 args)
 * No ROM data is compiled in: the road graph (0x801407F0), the checkpoint
 * header (0x80151CE8) and the visited-node scratch list (0x80124F88) are read
 * and written in the mirror at the ROM's own addresses.
 *
 * Road graph header 0x801407F0: +0x0 u16 main-road point count, +0xC u32
 * pointer to the 16-byte node records:
 *   +0x0 u8 type   +0x1 s8 next   +0x2 u16 next_pos
 *   +0x4 s8 prev   +0x6 u16 prev_pos   +0xA u16 points
 * Checkpoint header 0x80151CE8: +0x2 s16 last checkpoint; entry i at
 * 0x80151CE8 + i*0x50 has +0x2E s16 start point.
 *
 * ROM details reproduced: pos * span uses multu (low word = signed product);
 * the division is signed (div), a zero divisor traps in the ROM (break 7) —
 * here the oracle sees the ROM fault and the case is INVALID, never reached
 * with the shipped road data (every node has points > 0). */
#include "ported/rt/pp_rt.h"
#include "race/race.h"

#define G_ROAD        0x801407F0u   /* road graph header */
#define G_VISITED     0x80124F88u   /* s32[] nodes visited by the recursion */
#define G_CPH         0x80151CE8u   /* checkpoint header / entries (0x50) */

static u32 node_rec(s32 n) { return pp_ld_u32(G_ROAD + 0xC) + (u32)n * 16u; }
static s32 main_len(void) { return (s32)pp_ld_u16(G_ROAD); }
/* start point of the last checkpoint segment */
static s32 last_cp_start(void)
{
    return (s32)pp_ld_s16(G_CPH + (u32)(pp_ld_s16(G_CPH + 2) * 0x50) + 0x2E);
}

s32 race_branch_map(s32 node, s32 pos, u32 out_node, u32 out_pos, s32 stop_typed, s32 depth)
{
    if (depth == 0) {
        pp_st_s32(out_node, node);
        pp_st_s32(out_pos, pos);
    }
    pp_st_s32(G_VISITED + (u32)depth * 4u, node);
    for (s32 i = 0; i < depth; i++)
        if (pp_ld_s32(G_VISITED + (u32)i * 4u) == node) return 0;   /* loop in the graph */

    u32 r = node_rec(node);
    s32 next = pp_ld_s8(r + 1);
    if (next == pp_ld_s8(r + 4)) {
        /* branch that leaves and rejoins the same node: linear remap */
        s32 a = (s32)pp_ld_u16(r + 2), b = (s32)pp_ld_u16(r + 6);
        if (a < b) {
            s32 span = b - a + 1;
            pp_st_s32(out_pos, a + pp_div_s32(pos * span, (s32)pp_ld_u16(r + 0xA)));
        } else {
            if (next != -1) return 0;
            /* rejoins the main road across the start line: wrap */
            s32 span = b - last_cp_start() + main_len() - a + 1;
            s32 np = a + pp_div_s32(pos * span, (s32)pp_ld_u16(r + 0xA));
            pp_st_s32(out_pos, np);
            if (np >= main_len()) pp_st_s32(out_pos, np + last_cp_start() - main_len());
        }
        s32 on = pp_ld_s8(node_rec(node) + 1);
        pp_st_s32(out_node, on);
        if (on < 0 || (stop_typed && pp_ld_u8(node_rec(on)) != 0)) return 1;
        return race_branch_map(on, pp_ld_s32(out_pos), out_node, out_pos, stop_typed, depth + 1);
    }

    /* general branch: both ends located on the main road by the ROM helpers */
    PP_FRAME(fp, 0x20);                                                   /* frame */
    const u32 a_len = fp + 0x00, a_tot = fp + 0x04, b_len = fp + 0x08, a_pos = fp + 0x0C, /* frame */
              m_node = fp + 0x10, m_pos = fp + 0x14, b_pos = fp + 0x18;               /* frame */
    if (!pp_call_i(0x800D2DCCu, "iiiii", "func_800D2DCC", 5, pp_ai((u32)node), pp_ai((u32)pos), pp_ai(a_pos),
                   pp_ai(a_len), pp_ai(0)))
        return 0;
    if (!pp_call_i(0x800D2E94u, "iiiiiii", "func_800D2E94", 7, pp_ai((u32)node), pp_ai((u32)pos), pp_ai(m_node),
                   pp_ai(m_pos), pp_ai(a_tot), pp_ai((u32)stop_typed), pp_ai(0)))
        return 0;
    if (!pp_call_i(0x800D2DCCu, "iiiii", "func_800D2DCC", 5, pp_ai(pp_ld_u32(m_node)), pp_ai(pp_ld_u32(m_pos)),
                   pp_ai(b_pos), pp_ai(b_len), pp_ai(0)))
        return 0;
    s32 pa = pp_ld_s32(a_pos), pb = pp_ld_s32(b_pos);
    if (pb < pa) {
        s32 wrap = pb + main_len() - pa - last_cp_start();
        if (pa - pb < wrap) {
            pp_st_s32(a_len, pp_ld_s32(a_len) + pa - pb);
            pp_st_s32(a_pos, pb);
        } else {
            pp_st_s32(b_len, pp_ld_s32(b_len) + wrap);
        }
    } else if (pb - pa > pa + main_len() - pb) {
        pp_st_s32(a_len, pp_ld_s32(a_len) + pa + main_len() - pb);
        pp_st_s32(a_pos, pb);
    } else {
        pp_st_s32(b_len, pp_ld_s32(b_len) + pb - pa);
    }
    s32 al = pp_ld_s32(a_len), bl = pp_ld_s32(b_len);
    s32 tot = pp_ld_s32(a_tot) + al;
    pp_st_s32(a_tot, tot);
    pp_call_v(0x800D2CDCu, "iiiii", "func_800D2CDC", 5, pp_ai(pp_ld_u32(m_node)), pp_ai(pp_ld_u32(m_pos)),
              pp_ai((u32)(bl - pp_div_s32(al * bl, tot))), pp_ai(out_node), pp_ai(out_pos));
    return 1;
}

s32 race_branch_remap(s32 node, s32 pos, u32 out_node, u32 out_pos, s32 stop_typed)
{
    if (stop_typed && pp_ld_u8(pp_ld_u32(G_ROAD + 0xC) + (u32)node * 16u) != 0) {
        pp_st_s32(out_node, node);
        pp_st_s32(out_pos, pos);
        return 1;
    }
    return race_branch_map(node, pos, out_node, out_pos, stop_typed, 0);
}
