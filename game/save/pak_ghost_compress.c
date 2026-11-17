/*
 * pak_ghost_compress — packs a ghost record into a pak save block.
 *
 * arg0 is the ghost record (data buffer at +76, length n at +84, 88-byte
 * header). The three n-byte arrays in the buffer are compacted from a
 * wider stride (computed from the table at 0x80111754, indexed by the
 * byte at 0x8014978C) to stride n, giving 3n bytes, which are
 * checksummed and deflated into a temporary block. The original buffer
 * is freed, and a new pak entry (pak_entry_alloc) receives a block made
 * of the 88-byte header (format byte 0x11, lengths at +60/+64, checksums
 * at +0/+68/+72) followed by the compressed data. The entry's summary
 * fields are copied from the header, the temporary block is freed, the
 * block's size in 256-byte pages is stored through arg1 and the entry is
 * returned. Heap frees run under the 0x80152770 lock.
 *
 * ROM: 0x800CC50C (760 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

u32 pp_pak_ghost_compress(u32 arg0, u32 arg1);

u32 pp_pak_ghost_compress(u32 arg0, u32 arg1)
{
    {
        u32 sp60;
        s32 sp5C;
        u32 sp58;
        u32 sp54;
        s32 sp50;
        s32 sp44;
        u32 temp_a0;
        u32 temp_a3;
        u32 temp_v0_3;
        u32 temp_s2;
        u32 temp_s2_2;
        u32 temp_s2_3;
        u32 temp_v0_2;
        u32 temp_v1;
        s32 temp_a1;
        s32 temp_a2;
        s32 temp_a2_2;
        s32 temp_f10;
        u32 temp_v0;
        u32 temp_s2_4;
        temp_s2 = pp_ld_u32(arg0 + 76 * 1u);
        temp_f10 = pp_f2i_s32((f32)(pp_ld_f32(0x80111754u + (u32)(pp_ld_s8(0x8014978Cu) * 4) * 1u) + 1.0e1) * pp_ld_f32(0x8002AFB4u));
        sp58 = temp_s2;
        temp_a2 = pp_ld_s32(arg0 + 84 * 1u);
        sp5C = temp_f10;
        pp_call_v(0x800A47C0u, "iii", "memmove", 3, pp_ai(temp_s2 + (u32)temp_a2 * 1u), pp_ai(temp_s2 + (u32)temp_f10 * 1u), pp_ai((u32)temp_a2));
        temp_a2_2 = pp_ld_s32(arg0 + 84 * 1u);
        temp_s2_2 = pp_ld_u32(arg0 + 76 * 1u);
        pp_call_v(0x800A47C0u, "iii", "memmove", 3, pp_ai(temp_s2_2 + (u32)(temp_a2_2 * 2) * 1u), pp_ai(temp_s2_2 + (u32)(temp_f10 * 2) * 1u), pp_ai((u32)temp_a2_2));
        temp_a1 = pp_ld_s32(arg0 + 84 * 1u) * 3;
        sp44 = pak_block_checksum(sp58, temp_a1);
        pp_st_s16(arg0 + 36 * 1u, 0);
        temp_v0_2 = (u32)heap_alloc_top(0, temp_a1);
        sp54 = temp_v0_2;
        sp50 = deflate_mem(sp58, temp_a1, temp_v0_2, temp_a1, 9, 10, 4);
        temp_s2_3 = pp_ld_u32(arg0 + 76 * 1u);
        rom_osRecvMesg(0x80152770u, 0, 1);
        heap_free(temp_s2_3, 0);   /* ROM 0x800CC62C: a1 = block, a2 = 0 */
        rom_osSendMesg(0x80152770u, 0, 0);
        pp_st_u32(arg0 + 76 * 1u, 0);
        temp_v0 = pak_entry_alloc();
        sp60 = temp_v0;
        temp_s2_4 = pp_ld_u32(temp_v0);
        rom_memset(temp_s2_4, 0, 44);
        temp_v0_3 = (u32)heap_handle_alloc(0, sp50 + 88);
        pp_st_u32(temp_s2_4 + 40 * 1u, temp_v0_3);
        rom_memcpy(pp_ld_u32(temp_v0_3), arg0, 88);
        pp_st_s8(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 4 * 1u, 17);
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 76 * 1u, 0);
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 80 * 1u, 0);
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 84 * 1u, 0);
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 60 * 1u, sp50);
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 64 * 1u, temp_a1);
        temp_v1 = pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u));
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)), pak_block_checksum(temp_v1 + 1 * 4u, (s32)temp_v1 * 0 + 64));
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 68 * 1u, pak_block_checksum(sp54, sp50));
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 72 * 1u, sp44);
        rom_memcpy(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 22 * 4u, sp54, sp50);
        rom_osRecvMesg(0x80152770u, 0, 1);
        heap_free(sp54, 0);   /* ROM 0x800CC758 */
        rom_osSendMesg(0x80152770u, 0, 0);
        temp_a3 = pp_ld_u32(temp_s2_4 + 40 * 1u);
        pp_st_s8(temp_s2_4 + 8 * 1u, pp_ld_s8(pp_ld_u32(temp_a3) + 6 * 1u));
        pp_st_u8(temp_s2_4 + 9 * 1u, pp_ld_u8(pp_ld_u32(temp_a3) + 7 * 1u));
        (s32)pp_call_i(0x80007C68u, "iiii", "func_80007c68", 4, pp_ai(temp_s2_4 + 10 * 1u), pp_ai(pp_ld_u32(temp_a3) + 22 * 1u), pp_ai(13), pp_ai(temp_a3));
        temp_a0 = pp_ld_u32(temp_s2_4 + 40 * 1u);
        pp_st_s32(temp_s2_4 + 24 * 1u, pp_ld_s32(pp_ld_u32(temp_a0) + 40 * 1u));
        pp_st_s32(temp_s2_4 + 28 * 1u, pp_ld_s32(pp_ld_u32(temp_a0) + 44 * 1u));
        pp_st_f32(temp_s2_4 + 32 * 1u, pp_ld_f32(pp_ld_u32(temp_a0) + 56 * 1u));
        pp_st_s8(arg1, (s8)((heap_block_size(temp_a0) + 255) >> 8));
        return temp_v0;
    }
}

PPRet pp_thunk_pak_ghost_compress(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_pak_ghost_compress(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_ghost_compress = { "pak_ghost_compress", 0x800CC50Cu, "ii", 'i', 32, pp_thunk_pak_ghost_compress, 'g' };
