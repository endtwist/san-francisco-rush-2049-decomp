/* game/boot/boot_gfx.c — graphics / audio-list start-up, hand-ported 1:1
 * from the ROM disassembly (docs/072).
 *
 *   0x800C8B8C gfx_init(a0, a1, a2, a3, s4, f5, f6, s7)   ["hud_setup" in the
 *              registry stubs list: it is the start-up of the display-list
 *              machinery: the command-queue lock 0x80142728, the audio
 *              start-up 0x800A5D34, the graphics thread (id 10, entry
 *              0x800992AC, pri 10), the task / command pools.]
 *
 * Arguments as every caller passes them (game_late_init, playgame_state_change):
 * (32, 16, 16, 5, 64, 1.0f, 200.0f, 0) or (8, 8, 0, 0, 0, 1.0f, 200.0f, 0);
 * a0..a2 are used as u8, the last four go on to 0x800C84FC unchanged. */
#include "boot.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

static void list_head_init(u32 h)
{
    pp_st_u8(h + 1, 1);
    pp_st_u8(h + 0, 0);
    pp_st_u32(h + 8, 0);
    pp_st_u32(h + 0xC, 0);
    pp_st_u32(h + 4, 0);
}

void bg_gfx_init(u32 a0, u32 a1, u32 a2, u32 a3, u32 s4, f32 f5, f32 f6, u32 s7)
{
    PP_FRAME_ROM(fp, 0x40);
    u32 n1 = a1 & 0xFF, n2 = a2 & 0xFF;
    pp_st_u32(fp + 0x38, 0);
    if (pp_ld_s8(0x8011023Cu) != 0) {
        pp_st_u32(fp + 0x38, 1);
        if (pp_ld_u32(0x80146200u) == n1 && pp_ld_u32(0x80149410u) == n2) return;
        CV(0x800C8918u, "", "voice_manager_shutdown", 0);
    }
    pp_st_u32(0x80146200u, n1);
    pp_st_u32(0x80149410u, n2);
    for (u32 v = 0x80142DD8u + 0x18u;; v += 0x18u) {
        pp_st_u8(v - 0x15u, 0);
        if (!(v < 0x801439D8u)) break;
    }
    if (pp_ld_s8(0x80110274u) == 0) {
        pp_st_u8(0x80110274u, 1);
        CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x80142728u), A(0x80142768u), A(1));
        CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x80142728u), A(0), A(0));
    }
    CV(0x800A5D34u, "iii", "audio_init", 3, A(a0 & 0xFF), A(n1), A(n2));
    if (pp_ld_u32(fp + 0x38) == 0) {
        CV(0x80006F30u, "iiiiii", "osCreateThread", 6, A(0x80034F00u), A(10), A(0x800992ACu), A(0),
           A(0x800339F0u), A(10));
        CV(0x80007080u, "i", "osStartThread", 1, A(0x80034F00u));
    }
    const u32 cnt = 0x80110264u;
    s32 v1 = pp_ld_s32(0x80146200u);
    s32 v0 = v1 << 1;
    pp_st_s32(cnt, v0 < 0x40 ? v0 : 0x40);
    {
        s32 c = pp_ld_s32(cnt), s = v1 + (s32)s4;
        pp_st_s32(cnt, s < c ? c : s);
    }
    u32 pool = CI(0x80097470u, "ii", "heap_alloc", 2, A(0), A((u32)(pp_ld_s32(cnt) * 0x44)));
    pp_st_u32(0x80110244u, pool);
    CV(0x800962D4u, "ii", "heap_clear", 2, A(pool), A(0));
    s32 n = pp_ld_s32(cnt);
    const u32 l1 = 0x80143FF8u;
    list_head_init(l1);
    list_head_init(0x80144020u);
    list_head_init(0x80144C50u);
    u32 pool2 = CI(0x80097470u, "ii", "heap_alloc", 2, A(0), A((u32)(n * 3 * 4)));
    pp_st_u32(0x80110248u, pool2);
    CV(0x800962D4u, "ii", "heap_clear", 2, A(pool2), A(0));
    pp_st_u32(0x80143F58u, 0x8009539Cu);
    pp_st_u32(0x80143F58u + 8, 0);
    pp_st_u32(0x80143F58u + 4, 0);
    pp_st_u32(0x80110250u, 0);
    pp_st_u32(0x8011024Cu, 0);
    s32 i = 0;
    u32 off = 0;
    s32 vcount = pp_ld_s32(cnt);
    if (vcount > 0) {
        do {
            pp_st_s32(pp_ld_u32(0x80110244u) + off + 0xC, i);
            CV(0x80091FBCu, "iii", "list_insert_before", 3, A(l1), A(off + pp_ld_u32(0x80110244u)), A(pp_ld_u32(l1 + 8)));
            i++;
            pp_st_u32(pp_ld_u32(0x80110244u) + off + 8, l1);
            vcount = pp_ld_s32(cnt);
            off += 0x44;
        } while (i < vcount);
        i = 0;
    }
    s32 sh = (s32)CI(0x800C8738u, "i", "highest_set_bit", 1, A((u32)vcount));
    s32 lim = 1 << sh;
    pp_st_s32(0x801460F8u, sh);
    if (lim < pp_ld_s32(cnt)) {
        sh = sh + 1;
        lim = 1 << sh;
        pp_st_s32(0x801460F8u, sh);
    }
    pp_st_s32(0x80146104u, lim - 1);
    u32 pool3 = CI(0x80097470u, "ii", "heap_alloc", 2, A(0), A(0x168));
    pp_st_u32(0x80110270u, pool3);
    CV(0x800962D4u, "ii", "heap_clear", 2, A(pool3), A(0));
    const u32 l3 = 0x80149808u;
    list_head_init(l3);
    list_head_init(0x80149860u);
    off = 0;
    for (; i != 6; i++, off += 0x3C) {
        pp_st_s32(pp_ld_u32(0x80110270u) + off + 8, i);
        pp_st_u8(pp_ld_u32(0x80110270u) + off + 0xC, 1);
        pp_st_u8(pp_ld_u32(0x80110270u) + off + 0xD, 0);
        CV(0x80091FBCu, "iii", "list_insert_before", 3, A(l3), A(off + pp_ld_u32(0x80110270u)), A(pp_ld_u32(l3 + 8)));
    }
    CV(0x800C84FCu, "iiffi", "gfx_view_init", 5, A(a3), A(s4), pp_af(f5), pp_af(f6), A(s7));
    pp_st_u8(0x8011023Cu, 1);
}
