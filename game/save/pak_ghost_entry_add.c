/*
 * pak_ghost_entry_add (hand port, moved out of fe10_ptu.c).
 *
 * ROM: 0x800C7EC8 (628 bytes)
 */
#include "runtime/pp_rt.h"
#include <string.h>
#include "rom_calls.h"
#include "state.h"

/* ---- 0x800C7EC8 ------------------------------------------------------------------------------ */
u32 pak_ghost_entry_add(u32 entry)
{
    PP_FRAME_ROM(fp, 0x20);
    const u32 L = 0x8012E6D8u;
    for (u32 n = LD(arr_8012E690, 6, z); n != 0;) {
        u32 r = pp_ld_u32(n);
        if (entry == pp_ld_u32(r + 8)) return 0;
        n = pp_ld_u32(r);
    }
    pak_note_load(entry, 0, pp_ld_u32(pp_ld_u32(entry) + 0x40));
    u32 e = pp_ld_u32(entry);
    if (pp_ld_u32(e + 0x48) == 0) return 0;
    u32 c = pp_ld_u8(e + 0x10), f = pp_ld_u8(e + 0x11);
    u32 S = 64u * c + 4u * f + 0x8013C128u;
    u32 R = 0x300u * c + 0x30u * f + 0x8013E5D8u;
    pp_st_u32(S, R);
    pp_st_u32(R + 8, entry);
    pp_st_u32(pp_ld_u32(entry) + 8, 0x80094C28u);
    pp_st_u32(pp_ld_u32(pp_ld_u32(R + 8)) + 0xC, 0x800949D4u);
    pp_st_u32(R + 0x2C, pp_ld_u32(pp_ld_u32(pp_ld_u32(R + 8)) + 0x48));
    pp_st_u32(fp + 0x1C, S);
    pp_st_u32(fp + 0x18, R);
    pp_st_u32(fp + 4, 0);
    /* 0x800C7818: handle in fp, repair flag in this frame's outgoing word sp+4 (IPA map `800C7818 fp,sp+4`); passed as
     * the callee's second argument so a C port gets it too */
    u32 v = pak_note_check_repair(S, pp_ld_u32(fp + 4));
    R = pp_ld_u32(fp + 0x18);
    S = pp_ld_u32(fp + 0x1C);
    if (v != 0) {
        pp_st_u32(fp + 4, 1);
        pp_st_u32(fp + 0x18, R);
        pp_st_u32(fp + 0x1C, S);
        v = pak_note_check_repair(S, pp_ld_u32(fp + 4));
        R = pp_ld_u32(fp + 0x18);
        S = pp_ld_u32(fp + 0x1C);
        if (v == 0) return 0;
    }
    u32 name = R + 0x14;
    rom_memcpy(name, pp_ld_u32(pp_ld_u32(R + 0x2C)) + 0xD, 0xD);
    rom_memcpy(R + 0xC, pp_ld_u32(pp_ld_u32(R + 0x2C)) + 4, 8);
    rom_memcpy(R + 0x21, pp_ld_u32(pp_ld_u32(R + 0x2C)) + 0x3C, 0xB);
    u32 node;
    if (LD(g_options.synced) == 0 && LD(arr_8012E690, 6, z) == 0) {
        for (u32 i = 0; i != 0x15; i++)
            pp_st_u8(0x80146108u + i, (u8)profile_option_get(S, i & 0xFF));
        pp_st_u8(0x80146119u, 1);
        u32 o = profile_option_get(S, 0x10);
        pp_st_u8(0x80146118u, (u8)o);
        pp_st_u16(0x8013FEC8u, (u16)o);
        lang_update();
        update_viewport((s32)LD(g_options.screen_x_offset), (s32)LD(g_options.screen_y_offset));
    }
    node = LD(arr_8012E690, 6, z);
    while (node != 0) {
        if (rom_strcmp(pp_ld_u32(node) + 0x14, name) > 0) break;
        node = pp_ld_u32(pp_ld_u32(node));
    }
    list_insert_before(L, S, node);
    records_merge_player(S);
    pak_note_image_release(S);
    return S;
}

static PPRet t_pakadd(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.i = pak_ghost_entry_add(a[0].v.i); return r; }
const PPPortInfo pp_info_pak_ghost_entry_add = { "pak_ghost_entry_add", 0x800C7EC8u, "i", 'i', 32, t_pakadd, 'h' };
