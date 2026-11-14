/* stat_race_start @ 0x800FE080 (1068 B) — hand decompilation checked line by line against
 * the ROM disassembly (batch 15 lane G); shape after the near_miss_B73 attempt
 * (cloud/work/near_miss_B73/stat_race_start_dest.c, not byte-matched).
 * Decodes a session code string: 0x800DC628(86, 14) sets the bit buffer up (86 data bits,
 * 14 check bits), championship_standings(code) fills it from the code characters and checks
 * the 14-bit check value; then the fields are read LSB-first with 0x800DC57C: mode 3 bits,
 * option 1, length 5, seed 20, level 3, six 9-bit values. Rejected (return 0) when the code
 * does not decode, length is 0 or >= 4 * table[mode] (0x80111784), the largest value exceeds
 * weight[0] * length, or the value sum differs from (sum of the six weights at 0x8011176C)
 * * length (all comparisons unsigned). Accepted: 0x800FDF88(mode), the session record of the
 * local player's object (input_rec0[sel] +0x48 -> object +0x2C -> resource -> data + 0x6F4)
 * gets enabled / option / length / seed / level, the per-player length and value tables
 * (0x80155140, 0x80155148 + 12 * player) the decoded values, net_session_update(); return 1. */
#include "types.h"

extern u8 D_801543D4;
extern u8 input_rec0[];
extern u8 D_80155140[];
extern u8 D_80155148[];
extern u32 D_8011176C[];
extern u32 D_80111784[];
extern s32 func_800DC628(s32 nbits, s32 ncheck);
extern s32 championship_standings(u8 *code);
extern s32 func_800DC57C(u32 *out, u32 nbits);
extern void func_800FDF88(u32 mode);
extern void net_session_update(void);

s32 stat_race_start(u8 *code)
{
    u8 *obj;
    u8 *session;
    u32 mode;
    u32 option;
    u32 length;
    u32 seed;
    u32 level;
    u32 values[6];
    s32 ranks[6];
    s32 i;
    s32 j;
    s32 t;
    u32 wsum;
    u32 vsum;
    s16 *dst;

    obj = **(u8 ***)(input_rec0 + D_801543D4 * 76 + 0x48);
    session = **(u8 ***)(obj + 0x2C) + 0x6F4;
    func_800DC628(0x56, 0xE);
    if (championship_standings(code) == 0) {
        return 0;
    }
    func_800DC57C(&mode, 3);
    func_800DC57C(&option, 1);
    func_800DC57C(&length, 5);
    func_800DC57C(&seed, 20);
    func_800DC57C(&level, 3);
    for (i = 0; i < 6; i++) {
        func_800DC57C(&values[i], 9);
    }
    if (length == 0 || length >= D_80111784[mode] * 4) {
        return 0;
    }
    for (i = 0; i < 6; i++) {
        ranks[i] = i;
    }
    for (i = 0; i < 5; i++) {
        for (j = i + 1; j < 6; j++) {
            if (values[ranks[i]] < values[ranks[j]]) {
                t = ranks[i] ^ ranks[j];
                ranks[i] = t;
                ranks[j] = ranks[j] ^ t;
                ranks[i] = ranks[i] ^ ranks[j];
            }
        }
    }
    if (D_8011176C[0] * length < values[ranks[0]]) {
        return 0;
    }
    wsum = 0;
    for (i = 0; i < 6; i++) {
        wsum += D_8011176C[i];
    }
    vsum = 0;
    for (i = 0; i < 6; i++) {
        vsum += values[ranks[i]];
    }
    if (vsum != wsum * length) {
        return 0;
    }
    func_800FDF88(mode);
    session[6] = 1;
    session[5] = option;
    session[9] = length;
    D_80155140[input_rec0[D_801543D4 * 76 + 1]] = length;
    *(u32 *)(session + 0xC) = seed;
    session[7] = level;
    dst = (s16 *)(D_80155148 + input_rec0[D_801543D4 * 76 + 1] * 12);
    for (i = 0; i < 6; i++) {
        dst[i] = values[i];
    }
    net_session_update();
    return 1;
}
