/*
 * pak_note_scan — scans each port's pak notes for the game's own saves.
 *
 * Calls pak_poll(a0, a1), then waits out a frame counter (0x8011742C).
 * For each port that has a usable pak and has not been scanned (flags at
 * 0x80117434), it walks the port's note list, keeping notes whose name
 * at +18 matches the game's note name (string at 0x801211BC). A note
 * whose suffix at +53 matches 0x801211C8 goes to pak_ghost_entry_add.
 * Any other note not yet in the list at 0x80152028 has its 88-byte
 * header loaded, gets a pak entry (pak_entry_alloc) and is checked with
 * pak_block_verify; on success the entry's summary fields are copied
 * from the header, the image is freed, and the entry is inserted into the
 * list at 0x80152020 in ascending order of the float at entry +32.
 *
 * ROM: 0x800C813C (900 bytes)
 */
#include "pp_rt.h"

void pp_pak_note_scan(u32 a0, u32 a1);

void pp_pak_note_scan(u32 a0, u32 a1)
{
    {
        s32 sp9C;
        u32 sp94;
        u32 sp54;
        u32 sp50;
        s32 temp_t9;
        s8 var_v1;
        u32 temp_s6;
        u32 temp_t9_2;
        u32 temp_v0_3;
        u32 var_a2;
        u32 var_s0;
        u32 var_s2;
        u32 temp_s1;
        u32 temp_s3;
        u32 temp_s8;
        u32 temp_v0;
        u32 temp_v0_2;
        u32 temp_v0_4;
        u32 var_s8;
        pp_call_v(0x800A377Cu, "ii", "pak_poll", 2, pp_ai(a0), pp_ai(a1));   /* ROM 0x800C816C: a0/a1 passed through untouched */
        if (pp_ld_s8(0x8011742Cu) >= 2)
            {
                pp_st_s8(0x8011742Cu, (s8)(pp_ld_s8(0x8011742Cu) - 1));
                return;
            }
        var_v1 = pp_ld_s8(0x80117430u);
        sp9C = 0;
        sp54 = 0x80117434u;
        do
            {
                if (pp_ld_s8(0x8011742Cu) != 0 || pp_ld_s8(sp54) != 0 || ((temp_s8 = (u32)(sp9C * 772) * 1u + 0x80144030u, pp_ld_s8(temp_s8 + 0 * 1u) != 0) && pp_ld_s8(temp_s8 + 1 * 1u) != 0 && pp_ld_s8(temp_s8 + 6 * 1u) == 0))
                    {
                        pp_st_s8(sp54, 1);
                        if (var_v1 != sp9C)
                            {
                                var_s2 = pp_ld_u32(0x80144D68u + (u32)(sp9C * 16) * 1u);
                                if (var_s2 != 0)
                                    {
                                        var_s8 = (u32)(sp9C * 772) * 1u + 0x80144030u;
                                        pp_st_s8(0x80117430u, (s8)sp9C);
loop_11:
                                        if (pp_ld_s8(var_s8 + 1 * 1u) != 0)
                                            {
                                                temp_v0 = pp_ld_u32(var_s2);
                                                temp_s6 = pp_ld_u32(temp_v0 + 0 * 1u);
                                                if ((s32)pp_call_i(0x800950ACu, "iii", "strncmp", 3, pp_ai(0x801211BCu), pp_ai(temp_v0 + 18 * 1u), pp_ai(8)) == 0)
                                                    {
                                                        if ((s32)pp_call_i(0x800950ACu, "iii", "strncmp", 3, pp_ai(0x801211C8u), pp_ai(pp_ld_u32(var_s2) + 53 * 1u), pp_ai(1)) == 0)
                                                            {
                                                                sp94 = temp_s6;
                                                                sp50 = var_s8;
                                                                pp_call_i(0x800C7EC8u, "i", "pak_ghost_entry_add", 1, pp_ai(var_s2));
                                                            }
                                                        else
                                                            {
                                                                var_s0 = pp_ld_u32(0x80152028u);
                                                                if (var_s0 != 0)
                                                                    {
loop_16:
                                                                        temp_v0_2 = pp_ld_u32(var_s0);
                                                                        if (var_s2 == (u32)pp_ld_s32(temp_v0_2 + 4 * 1u))
                                                                            {
                                                                            }
                                                                        else
                                                                            {
                                                                                var_s0 = pp_ld_u32(temp_v0_2 + 0 * 1u);
                                                                                if (var_s0 == 0)
                                                                                    {
                                                                                        goto block_19;
                                                                                    }
                                                                                goto loop_16;
                                                                            }
                                                                    }
                                                                else
                                                                    {
block_19:
                                                                        pp_call_v(0x800A2990u, "iii", "pak_note_load", 3, pp_ai(var_s2), pp_ai(0), pp_ai(88));
                                                                        if (pp_ld_u32(pp_ld_u32(var_s2) + 72 * 1u) == 0)
                                                                            {
                                                                            }
                                                                        else
                                                                            {
                                                                                temp_v0_3 = pp_call_i(0x800C7200u, "", "pak_entry_alloc", 0);
                                                                                temp_s1 = pp_ld_u32(temp_v0_3);
                                                                                (s32)pp_call_i(0x80002790u, "iii", "func_80002790", 3, pp_ai(temp_s1), pp_ai(0), pp_ai(44));
                                                                                pp_st_u32(temp_s1 + 4 * 1u, var_s2);
                                                                                pp_st_s32(pp_ld_u32(var_s2) + 8 * 1u, (s32)2148092968u);
                                                                                pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s1 + 4 * 1u)) + 12 * 1u, (s32)2148092372u);
                                                                                pp_st_s32(temp_s1 + 36 * 1u, 0);
                                                                                temp_t9_2 = pp_ld_u32(pp_ld_u32(var_s2) + 72 * 1u);
                                                                                pp_st_u32(temp_s1 + 40 * 1u, temp_t9_2);
                                                                                temp_s3 = pp_ld_u32(temp_t9_2);
                                                                                pp_st_s32(temp_s3 + 76 * 1u, 0);
                                                                                if ((s32)pp_call_i(0x800C7110u, "iii", "pak_block_verify", 3, pp_ai(temp_v0_3), pp_ai(0), pp_ai(0)) != 0 && (s32)pp_call_i(0x800C7110u, "iii", "pak_block_verify", 3, pp_ai(temp_v0_3), pp_ai(1), pp_ai(0)) == 0)
                                                                                    {
                                                                                        pp_st_u32(temp_v0_3, 0);
                                                                                    }
                                                                                else
                                                                                    {
                                                                                        pp_st_s8(temp_s1 + 8 * 1u, pp_ld_s8(temp_s3 + 6 * 1u));
                                                                                        pp_st_u8(temp_s1 + 9 * 1u, pp_ld_u8(temp_s3 + 7 * 1u));
                                                                                        (s32)pp_call_i(0x80007C68u, "iii", "func_80007c68", 3, pp_ai(temp_s1 + 10 * 1u), pp_ai(temp_s3 + 22 * 1u), pp_ai(13));
                                                                                        pp_st_s32(temp_s1 + 24 * 1u, pp_ld_s32(temp_s3 + 40 * 1u));
                                                                                        pp_st_s32(temp_s1 + 28 * 1u, pp_ld_s32(temp_s3 + 44 * 1u));
                                                                                        pp_st_f32(temp_s1 + 32 * 1u, pp_ld_f32(temp_s3 + 56 * 1u));
                                                                                        pp_call_v(0x800A25C0u, "i", "pak_note_image_free", 1, pp_ai(var_s2));
                                                                                        pp_st_u32(temp_s1 + 40 * 1u, 0);
                                                                                        var_a2 = pp_ld_u32(0x80152028u);
                                                                                        if (var_a2 != 0)
                                                                                            {
loop_26:
                                                                                                temp_v0_4 = pp_ld_u32(var_a2);
                                                                                                if (!(pp_ld_f32(temp_s1 + 32 * 1u) < pp_ld_f32(temp_v0_4 + 32 * 1u)))
                                                                                                    {
                                                                                                        var_a2 = pp_ld_u32(temp_v0_4 + 0 * 1u);
                                                                                                        if (var_a2 != 0)
                                                                                                            {
                                                                                                                goto loop_26;
                                                                                                            }
                                                                                                    }
                                                                                            }
                                                                                        pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80152020u), pp_ai(temp_v0_3), pp_ai(var_a2));
                                                                                    }
                                                                            }
                                                                    }
                                                            }
                                                    }
                                                var_s2 = temp_s6;
                                                if (temp_s6 != 0)
                                                    {
                                                        goto loop_11;
                                                    }
                                            }
                                    }
                                var_v1 = -1;
                                pp_st_s8(sp54, 0);
                            }
                    }
                temp_t9 = sp9C + 1;
                sp54 += 1 * 1u;
                sp9C = temp_t9;
            }
        while (temp_t9 != 4);
        pp_st_s8(0x80117430u, var_v1);
        pp_st_s8(0x8011742Cu, 0);
    }
}

PPRet pp_thunk_pak_note_scan(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_pak_note_scan(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_scan = { "pak_note_scan", 0x800C813Cu, "ii", 'v', 32, pp_thunk_pak_note_scan, 'o' };
