/*
 * pak_ghost_save (hand port, moved out of fe10_ptpak.c).
 *
 * ROM: 0x800CC040 (896 bytes)
 */
#include "runtime/pp_rt.h"
#include <string.h>
#include "rom_calls.h"
#include "state.h"
#include "records.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

/* ---- 0x800CC040 ghost record save  ----------------------------------------------
 * o32 (a0 controller, a1 the name record handle, a2 the ghost list node handle, a3 discard), frame 0xB8, returns
 * 1 / 0. The ghost g = *(*(*a2) + 0x28). a3 != 0: release g's buffer (0x800CB748 (g, g + 0x58)) and its replay
 * (0x80095FD8 under the lock queue 0x80152770), *a2 = 0, 1. Else an older ghost on the pak of the same track /
 * car / name / mode (list 0x80152028: record +0xA name, +0x18 / +0x1C, +8 / +9 against g +0x16, +0x28 / +0x2C, +6 /
 * +7, its note on controller a0) is removed first (table 0x80152698[4] slot cleared; 0x800CBF2C (s1 = node, s0 = s3 =
 * 0); its buffer released and its note deleted by AdjustSpeed 0x800A2680). Then the note "<name> <track+1><ext>"
 * (sprintf 0x80004990 (sp+0x90, 0x801211E4, name, track + 1, 0x801211EC / 0x801211F0)) is created by
 * track_process_main 0x800A2D4C (0 -> return 0) with the ghost's size (0x8009731C), the ghost copied into the note
 * image, the replay freed under the lock, written (0x800A2504, MaxPathZeroControls, 0x800A21A4), 0x800A25C0, and the
 * record (+0x24 / +0x28 cleared) inserted into the time-sorted list 0x80152020 (0x80091FBC) before the first slower
 * entry (+0x20). */
u32 ghost_record_save_port(u32 a0, u32 a1, u32 a2, u32 a3)
{
    PP_FRAME_ROM(fp, 0xB8);
    pp_st_u32(fp + 0xB8, a0);
    pp_st_u32(fp + 0xBC, a1);
    pp_st_u32(fp + 0xC0, a2);
    u32 v0 = pp_ld_u32(a2);
    u32 s5 = pp_ld_u32(pp_ld_u32(v0 + 0x28));
    u32 s4;
    if (a3 != 0) {
        ghost_record_insert(s5, s5 + 0x58);
        s4 = pp_ld_u32(pp_ld_u32(pp_ld_u32(fp + 0xC0)) + 0x28);
        rom_osRecvMesg(0x80152770u, 0, 1);
        heap_free(s4, 0);
        rom_osSendMesg(0x80152770u, 0, 0);
        pp_st_u32(pp_ld_u32(fp + 0xC0), 0);
        return 1;
    }
    u32 n = LD(head_152028);
    if (n == 0) {
        s4 = v0;
    } else {
        int done = 0;
        do {
            s4 = pp_ld_u32(n);
            if (pp_ld_u32(fp + 0xB8) == pp_ld_u8(pp_ld_u32(pp_ld_u32(s4 + 4)) + 0x10)) {
                pp_st_u32(fp + 0xB0, n);
                if (rom_strcmp(s4 + 0xA, s5 + 0x16) == 0 &&
                    pp_ld_u32(s4 + 0x18) == pp_ld_u32(s5 + 0x28) && pp_ld_u32(s4 + 0x1C) == pp_ld_u32(s5 + 0x2C) &&
                    pp_ld_s8(s5 + 6) == pp_ld_s8(s4 + 8) && pp_ld_u8(s5 + 7) == pp_ld_u8(s4 + 9)) {
                    n = pp_ld_u32(fp + 0xB0);
                    for (u32 p = 0x80152698u; p != 0x801526A8u; p += 4)
                        if (n == pp_ld_u32(p)) { pp_st_u32(p, 0); break; }
                    pp_st_u32(fp + 0xB0, n);
                    if (ghost_slot_bind(n, 0, 0) != 0) {
                        u32 g = pp_ld_u32(pp_ld_u32(s4 + 0x28));
                        pp_st_u32(fp + 0xB0, pp_ld_u32(fp + 0xB0));
                        ghost_record_insert(g, g + 0x58);
                        u32 h = pp_ld_u32(pp_ld_u32(pp_ld_u32(fp + 0xB0)) + 4);
                        if (h != 0) pak_note_delete(h);
                    }
                    s4 = pp_ld_u32(pp_ld_u32(fp + 0xC0));
                    done = 1;
                    break;
                }
                n = pp_ld_u32(fp + 0xB0);
            }
            n = pp_ld_u32(s4);
        } while (n != 0);
        if (!done) s4 = pp_ld_u32(pp_ld_u32(fp + 0xC0));
    }
    pp_st_u32(fp + 0x84, heap_block_size(pp_ld_u32(s4 + 0x28)));
    u32 ext = pp_ld_u8(s5 + 7) != 0 ? 0x801211ECu : 0x801211F0u;
    CI(0x80004990u, "iiiii", "sprintf", 5, A(fp + 0x90), A(0x801211E4u),
       A(pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(fp + 0xBC)) + 8)) + 0x12), A((u32)(pp_ld_s8(s5 + 6) + 1)), A(ext));
    s5 = pak_note_open(pp_ld_u32(fp + 0xB8), fp + 0x90, 0x801211F4u, pp_ld_u32(fp + 0x84), 0x3544, 0x4E525545u);
    if (s5 == 0) return 0;
    pp_st_u32(s4 + 4, s5);
    pp_st_u32(pp_ld_u32(s5) + 8, 0x80094C28u);
    pp_st_u32(pp_ld_u32(pp_ld_u32(s4 + 4)) + 0xC, 0x800949D4u);
    rom_memcpy(pp_ld_u32(pp_ld_u32(pp_ld_u32(s5) + 0x48)), pp_ld_u32(pp_ld_u32(s4 + 0x28)), pp_ld_u32(fp + 0x84));
    pp_st_u32(fp + 0x50, pp_ld_u32(s4 + 0x28));
    rom_osRecvMesg(0x80152770u, 0, 1);
    heap_free(pp_ld_u32(fp + 0x50), 0);
    rom_osSendMesg(0x80152770u, 0, 0);
    u32 img = pp_ld_u32(pp_ld_u32(s5) + 0x48);
    pp_st_u32(s4 + 0x28, img);
    pak_note_mark_dirty(s5, pp_ld_u32(img), pp_ld_u32(fp + 0x84));
    pak_note_flush_locked(s5, 0);
    pak_port_flush(pp_ld_u32(fp + 0xB8), 1);
    pak_note_image_free(s5);
    pp_st_u32(s4 + 0x28, 0);
    pp_st_u32(s4 + 0x24, 0);
    n = LD(head_152028);
    if (n != 0) {
        f32 t = pp_ld_f32(s4 + 0x20);
        do {
            u32 r = pp_ld_u32(n);
            if (t < pp_ld_f32(r + 0x20)) break;
            n = pp_ld_u32(r);
        } while (n != 0);
    }
    list_insert_before(0x80152020u, pp_ld_u32(fp + 0xC0), n);
    return 1;
}


static PPRet t_gsave(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.i = ghost_record_save_port(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i); return r; }
const PPPortInfo pp_info_pak_ghost_save = { "pak_ghost_save", 0x800CC040u, "iiii", 'i', 32, t_gsave, 'h' };
