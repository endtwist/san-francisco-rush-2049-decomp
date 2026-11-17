/*
 * playgame_state_change — switches the game from one state to the requested one and sets the new state up.
 *
 * When the current game state (gstate) differs from the requested one (gstate_next) it
 * runs state_change_preprocess, copies the request into gstate and sets up the
 * new state by its bit: state bit 1 resets the load slots, restarts the voice manager
 * (unless 0x80156994), enables the display, sets one human player, runs init_state_begin,
 * settles the frame timing with three frame_submit_and_poll_inputs calls, resets the records and
 * requests state 2. The other states (2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100,
 * 0x4000, 0x40000, 0x800000, 0x1000000, 0x20000000, 0x40000000 and the 0x1E00-range
 * screens) clean up the scene and player slots, restart the voice manager, set the
 * player states and modes, set the speed blend, mark pak files active for the
 * player slots in state 4, and load the image-B overlay for the race states.
 * The file keeps private copies of the helpers it calls: game_load_overlay (0x800A11E4),
 * overlay_b_load (0x800A1244), display_enable (0x800C8FA4), a font reload used by
 * text_font_set (0x800B4200), res_slot_find (0x80097694), res_request (0x80097798)
 * and snd_master_volume_queue (0x800C9210). display_enable frees the overlay region by calling the
 * heap free at 0x80095FD8 with the address 0x8038A400.
 *
 * ROM: 0x800CA3B4 (2544 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

static void pp_game_load_overlay(u32 dst, u32 dst_end, u32 clear_start, u32 clear_end, u32 loaded, u32 rom);
static void pp_overlay_b_load(void);
static void pp_display_enable(s32 arg0);
static void pp_res_debug_hook(s32 a, s32 b, s32 c);
static void pp_text_font_tables_refresh(s32 force);
static s32 pp_res_slot_find(s32 arg0, s8 arg1);
static s32 pp_res_request(s32 kind, s32 skip, s32 async, s32 flag, u32 buf);
static void pp_snd_master_volume_queue(f32 blend, f32 amount, s8 first, s8 second);
static s32 pp_text_font_set(s32 selection);
void pp_playgame_state_change(void);

static /* game_load_overlay @ 0x800A11E4 */
void pp_game_load_overlay(u32 dst, u32 dst_end, u32 clear_start, u32 clear_end, u32 loaded, u32 rom)
{
    {
        u32 reserved;
        if (pp_ld_s8(loaded) == 0)
            {
                reserved = heap_alloc_at(dst, (s32)(dst_end - dst) / 1);
                (s32)pp_call_i(0x800962D4u, "ii", "heap_block_use_count_adjust", 2, pp_ai(reserved), pp_ai(0));
                (s32)pp_call_i(0x800026C0u, "iii", "inflate_decompress", 3, pp_ai(rom), pp_ai(dst), pp_ai(1));
                rom_bzero(clear_start, (s32)(clear_end - clear_start) / 1);
                pp_st_s8(loaded, 1);
            }
    }
}

static /* overlay_b_load @ 0x800A1244 */
void pp_overlay_b_load(void)
{
    {
        pp_game_load_overlay(2151195648u, 2151396224u, 2151239536u, 2151265344u, 0x8011ED04u, (u32)pp_ld_s32(0x8002B024u));
    }
}

static /* display_enable @ 0x800C8FA4 */
void pp_display_enable(s32 arg0)
{
    {
        if (arg0)
            {
                if (pp_ld_s32(0x801174C0u) == 0)
                    {
                        if (pp_ld_s8(0x8011ED04u))
                            {
                                rom_osRecvMesg(0x80152770u, 0, 1);
                                heap_free(0x8038A400u, 0);   /* ROM: a1 = 0x8038A400, a2 = 0 */
                                rom_osSendMesg(0x80152770u, 0, 0);
                                pp_st_s8(0x8011ED04u, 0);
                            }
                        pp_game_load_overlay(2151195648u, 2151396224u, 2151389776u, 2151394848u, 0x8011ED00u, (u32)pp_ld_s32(0x8002B020u));
                        pp_st_s32(0x801174C0u, 1);
                    }
            }
        else
            if (pp_ld_s32(0x801174C0u))
                {
                    if (pp_ld_s8(0x8011ED00u))
                        {
                            rom_osRecvMesg(0x80152770u, 0, 1);
                            heap_free(0x8038A400u, 0);   /* ROM: a1 = 0x8038A400, a2 = 0 */
                            rom_osSendMesg(0x80152770u, 0, 0);
                            pp_st_s8(0x8011ED00u, 0);
                        }
                    pp_st_s32(0x801174C0u, 0);
                }
    }
}

static /* res_debug_hook @ 0x80096288 */
void pp_res_debug_hook(s32 a, s32 b, s32 c)
{
    {
        /* if (0) block dropped */
        if (c)
            {
            }
    }
}

static /* text_font_tables_refresh @ 0x800B3D18: reloads the current text font */
void pp_text_font_tables_refresh(s32 force)
{
    {
        u32 b;
        u32 p;
        s32 i;
        u32 q;
        u32 r;
        s32 v;
        pp_res_debug_hook(pp_ld_s32(0x80149780u), 0, 0);
        b = pp_ld_u32(pp_ld_u32(0x80156D44u + (u32)pp_ld_s32(0x80149780u) * 20u + 0 /*.hdr*/) + 0 /*.bank*/);
        if (force || b != pp_ld_u32(0x801497F0u))
            {
                pp_st_u32(0x801497F0u, b);
                pp_st_u32(0x80149800u, b + 16 * 1u);
                p = b + 16 * 1u + (u32)(pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/) * 12) * 1u;
                if (pp_ld_u8(pp_ld_u32(0x801497F0u) + 10 /*Bank.f10*/) != 0)
                    {
                        for (i = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/); i++)
                            {
                                pp_st_u32(pp_ld_u32(0x80149800u) + (u32)i * 12u + 0 /*.ptr*/, p);
                                p += (u32)(s32)pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/) * 1u;
                            }
                    }
                for (q = 0x80149878u; q < 0x80149878u + 256 * 2u; ({ u32 _o = q; q += 2u; _o; }))
                    {
                        pp_st_s16(q, -1);
                    }
                for (i = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/); i++)
                    {
                        pp_st_s16(0x80149878u + pp_ld_u8(pp_ld_u32(0x80149800u) + (u32)i * 12u + 4 /*.id*/) * 2u, (s16)i);
                    }
            }
        if (force)
            {
                v = pp_ld_s32(0x80151AE8u + (u32)pp_ld_s32(0x801497A4u) * 8u + 0 /*.first*/);
                r = 0x80149820u;
                for (i = 0; i < pp_ld_u8(pp_ld_u32(0x801497F0u) + 11 /*Bank.f11*/); i++)
                    {
                        pp_st_s32(({ u32 _o = r; r += 4u; _o; }), v);
                        v = v + 36;
                    }
                pp_st_s8(0x80149B60u, (s8)pp_ld_u8(pp_ld_u32(0x801497F0u) + 4 /*Bank.f4*/));
                pp_st_u8(0x80149B70u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 8 /*Bank.f8*/));
            }
        pp_st_s32(0x80149B08u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/) == 1 ? 4 : 3);
        pp_st_s32(0x80149B28u, pp_ld_u8(pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/) == 1 ? 0 : 1);
    }
}

static /* res_slot_find @ 0x80097694 */
s32 pp_res_slot_find(s32 arg0, s8 arg1)
{
    {
        s32 i;
        for (i = 0; i < 64; i++)
            {
                if (pp_ld_u32(0x80156D38u + (u32)i * 20u + 12 /*ResSlot.p0C*/) != 0 && arg0 == pp_ld_u8(0x80156D38u + (u32)i * 20u + 6 /*ResSlot.type*/) && (arg1 < 0 || arg1 == pp_ld_s8(0x80156D38u + (u32)i * 20u + 5 /*ResSlot.f5*/)))
                    {
                        return i;
                    }
            }
        return -1;
    }
}

static /* res_request @ 0x80097798 */
s32 pp_res_request(s32 kind, s32 skip, s32 async, s32 flag, u32 buf)
{
    PP_FRAME(_fp, 8);
    {
        u32 r;
        s32 i;
        s32 slot;
        s32 res;
        if (skip == 0 && (res = pp_res_slot_find(kind, (s8)flag)) >= 0)
            {
                slot = res;
                if (pp_ld_s8(0x80156D38u + (u32)slot * 20u + 3 /*ResSlot.f3*/) != 0)
                    {
                        (s32)pp_call_i(0x800965BCu, "i", "res_models_mirror_apply", 1, pp_ai((u32)slot));
                    }
                return slot;
            }
        r = 0x80156D38u;
        for (i = 0; i != 64; i++, ({ u32 _o = r; r += 20u; _o; }))
            {
                if (pp_ld_u32(r + 12 /*ResSlot.p0C*/) == 0)
                    {
                        pp_st_s8(r + 0 /*ResSlot.f0*/, 0);
                        pp_st_s8(r + 1 /*ResSlot.loaded*/, 0);
                        pp_st_s8(r + 2 /*ResSlot.f2*/, 0);
                        pp_st_s8(r + 4 /*ResSlot.f4*/, 0);
                        pp_st_u8(r + 6 /*ResSlot.type*/, (u8)kind);
                        pp_st_s8(r + 5 /*ResSlot.f5*/, (s8)flag);
                        if (flag != 0)
                            {
                                pp_st_u32(r + 12 /*ResSlot.p0C*/, (u32)heap_handle_alloc(buf, (pp_ld_s32(0x8002E580u + (u32)kind * 4u) + 31) & ~31));
                            }
                        else
                            {
                                pp_st_u32(r + 12 /*ResSlot.p0C*/, (u32)heap_alloc((s32)buf, (pp_ld_s32(0x8002E580u + (u32)kind * 4u) + 31) & ~31));
                            }
                        pp_st_s32(r + 8 * 1u, heap_block_size(pp_ld_u32(r + 12 /*ResSlot.p0C*/)));
                        (s32)pp_call_i(0x800972C4u, "i", "res_slot_type_init", 1, pp_ai((u32)i));
                        slot = i;
                        goto done;
                    }
            }
        slot = res;
done:
        if (async != 0)
            {
                rom_osRecvMesg(0x80035440u, _fp + 0, 1);
                pp_st_s32(0x801569ACu, slot);
                rom_osSendMesg(0x80156BB0u, 0, 1);
            }
        else
            {
                (s32)pp_call_i(0x80097164u, "i", "res_load", 1, pp_ai((u32)slot));
            }
        return slot;
    }
}

static /* snd_master_volume_queue @ 0x800C9210 */
void pp_snd_master_volume_queue(f32 blend, f32 amount, s8 first, s8 second)
{
    {
        f32 var_f0;
        u32 temp_v0;
        rom_osRecvMesg(0x80142728u, 0, 1);
        temp_v0 = snd_cmd_alloc();
        pp_st_s8(temp_v0 + 2 * 1u, 10);
        if (blend < 0.0f)
            {
                pp_st_f32(temp_v0 + 4 * 1u, 0.0f);
            }
        else
            {
                if (blend > 1.0f)
                    {
                        var_f0 = 1.0f;
                    }
                else
                    {
                        var_f0 = blend;
                    }
                pp_st_f32(temp_v0 + 4 * 1u, var_f0);
            }
        if (amount < 0.0f)
            {
                pp_st_f32(temp_v0 + 8 * 1u, 0.0f);
            }
        else
            {
                pp_st_f32(temp_v0 + 8 * 1u, amount);
            }
        pp_st_s8(temp_v0 + 12 * 1u, first);
        pp_st_s8(temp_v0 + 13 * 1u, second);
        rom_osSendMesg(0x80142728u, 0, 0);
        rom_osSendMesg(0x801427A8u, temp_v0, 0);
    }
}

static /* text_font_set @ 0x800B4200 */
s32 pp_text_font_set(s32 selection)
{
    {
        s32 temp_v0;
        s32 temp_v0_2;
        s32 temp_v0_3;
        s32 temp_v0_4;
        s8 temp_s3;
        temp_s3 = pp_ld_s8(0x80149DA0u);
        pp_st_s8(0x80149DA0u, (s8)selection);
        if (selection != -1)
            {
                temp_v0 = pp_res_slot_find(pp_ld_s8(0x80149DA0u) + 38, -1);
                pp_st_s32(0x80149780u, temp_v0);
                if (temp_v0 < 0)
                    {
                        temp_v0_2 = pp_res_request(pp_ld_s8(0x80149DA0u) + 38, 0, 0, 1, 0);
                        pp_st_s32(0x80149780u, temp_v0_2);
                        (s32)pp_call_i(0x8009638Cu, "i", "res_slot_activate", 1, pp_ai((u32)temp_v0_2));
                    }
                temp_v0_3 = pp_res_slot_find(pp_ld_s8(0x80149DA0u) + 22, -1);
                pp_st_s32(0x801497A4u, temp_v0_3);
                if (temp_v0_3 < 0)
                    {
                        temp_v0_4 = pp_res_request(pp_ld_s8(0x80149DA0u) + 22, 0, 0, 0, (u32)pp_ld_s32(0x80114740u));
                        pp_st_s32(0x801497A4u, temp_v0_4);
                        (s32)pp_call_i(0x8009638Cu, "i", "res_slot_activate", 1, pp_ai((u32)temp_v0_4));
                    }
                pp_text_font_tables_refresh(temp_s3 != selection);
            }
        if (selection == 0)
            {
                text_spacing_set(1);
            }
        return temp_s3;
    }
}

/* playgame_state_change @ 0x800CA3B4 */
void pp_playgame_state_change(void)
{
    {
        s32 spDC;
        s32 sp84;
        s32 sp6C;
        s32 sp54;
        u32 var_s0;
        s32 var_a2;
        s32 var_s0_2;
        s32 var_s0_3;
        s32 var_v1;
        s8 temp_v1;
        if (pp_ld_s32(0x801174B4u) != pp_ld_s32(0x801174B8u))
            {
                state_change_preprocess();
                var_v1 = pp_ld_s32(0x801174B8u);
                pp_st_s32(0x801174B4u, var_v1);
                if (var_v1 & 1)
                    {
                        pp_st_u8(0x801461F8u, 0);
                        pp_st_u8(0x80146205u, 0);
                        pp_st_u8(0x80149414u, 0);
                        pp_st_u8(0x80149774u, 0);
                        pp_st_u8(0x80149794u, 0);
                        pp_st_u8(0x801497C4u, 0);
                        rom_race_load_slots_reset();
                        if ((s8)pp_ld_u8(0x80156994u) == 0)
                            {
                                voice_manager_start(32, 16, 16, 5, 64, 1.0f, 2.0e2f, 0);
                                voice_buffers_free();
                            }
                        pp_display_enable(1);
                        pp_st_s16(0x8014A108u, 1);
                        pp_st_u16(0x80151AD0u, 1);
                        init_state_begin();
                        viScheduleTick(3.0e1f);
                        frame_submit_and_poll_inputs();
                        frame_submit_and_poll_inputs();
                        frame_submit_and_poll_inputs();
                        records_reset();
                        var_v1 = pp_ld_s32(0x801174B4u);
                        pp_st_s32(0x801174B8u, 2);
                    }
                else
                    {
                        if (var_v1 & 2)
                            {
                                player_cleanup_slots();
                                rom_race_load_slots_reset();
                                if ((s8)pp_ld_u8(0x80156994u) == 0)
                                    {
                                        voice_manager_start(32, 16, 16, 5, 64, 1.0f, 2.0e2f, 0);
                                        voice_buffers_free();
                                    }
                                pp_snd_master_volume_queue((f32)pp_ld_s8(0x80146115u) / 1.0e1f, pp_ld_f32(0x80123FB4u), 0, 1);
                                pp_display_enable(1);
                                frontend_res_ensure_active();
                                player_state_set(-1, 0);
                                player_state_set(0, 1);
                                player_mode_set(-1, 1);
                                goto block_84;
                            }
                        if (!(var_v1 & 1073741824))
                            {
                                if (var_v1 & 4)
                                    {
                                        player_cleanup_slots();
                                        rom_race_load_slots_reset();
                                        if ((s8)pp_ld_u8(0x80156994u) == 0)
                                            {
                                                voice_manager_start(32, 16, 16, 5, 64, 1.0f, 2.0e2f, 0);
                                                voice_buffers_free();
                                            }
                                        pp_snd_master_volume_queue((f32)pp_ld_s8(0x80146115u) / 1.0e1f, pp_ld_f32(0x80123FB8u), 0, 1);
                                        pp_display_enable(1);
                                        frontend_res_ensure_active();
                                        if (!(pp_ld_s32(0x801174BCu) & 8183744))
                                            {
                                                var_a2 = 0;
                                                if (pp_ld_s16(0x8014A108u) > 0)
                                                    {
                                                        do
                                                            {
                                                                if (pp_ld_u32(0x8014A160u + (u32)var_a2 * 0x4Cu) != 0)
                                                                    {
                                                                        spDC = var_a2;
                                                                        (s32)pp_call_i(0x800A3424u, "iii", "pak_file_active_set", 3, pp_ai((u32)pp_ld_s32(pp_ld_u32(pp_ld_u32(0x8014A160u + (u32)var_a2 * 0x4Cu)) + 8 /*.unk8*/)), pp_ai(0), pp_ai((u32)var_a2));
                                                                    }
                                                                var_a2 = var_a2 + 1;
                                                            }
                                                        while (var_a2 < pp_ld_s16(0x8014A108u));
                                                    }
                                            }
                                        player_state_set(-1, 0);
                                        player_state_set(0, 1);
                                        player_mode_set(-1, 1);
                                        if ((s8)pp_ld_u8(0x80156994u) != 0 && !(pp_ld_s32(0x801174BCu) & 8126464) && (s8)pp_ld_u8(0x80146108u + 14 /*.unk0E*/) < 13)
                                            {
                                                pp_snd_master_volume_queue((f32)pp_ld_s8(0x80146108u + 12 * 1u) / 1.0e1f, pp_ld_f32(0x80123FBCu), 1, 0);
                                                sync_entry_register(6, 1);
                                            }
                                        var_v1 = pp_ld_s32(0x801174B4u);
                                        pp_st_u8(0x80151AD8u, 0);
                                    }
                                else
                                    {
                                        if (var_v1 & 8)
                                            {
                                                var_s0 = pp_ld_u32(0x8012E6E0u);
                                                if (var_s0 != 0)
                                                    {
                                                        do
                                                            {
                                                                (s32)pp_call_i(0x800C7308u, "i", "pak_note_image_release", 1, pp_ai(var_s0));
                                                                var_s0 = pp_ld_u32(pp_ld_u32(var_s0 + 0 /*D_8012E6E0_Node.next*/) + 0 /*D_8012E6E0_Node.next*/);
                                                            }
                                                        while (var_s0 != 0);
                                                    }
                                                scene_cleanup_slots();
                                                player_cleanup_slots();
                                                rom_race_load_slots_reset();
                                                if ((s8)pp_ld_u8(0x80156994u) == 0)
                                                    {
                                                        voice_manager_start(8, 8, 0, 0, 0, 1.0f, 2.0e2f, 0);
                                                    }
                                                pp_display_enable(0);
                                                if ((s8)pp_ld_u8(0x80156994u) != 0)
                                                    {
                                                        pp_overlay_b_load();
                                                    }
                                                goto block_84;
                                            }
                                        if (var_v1 & 16)
                                            {
                                                player_state_set(-1, 0);
                                                player_state_set(0, 1);
                                                player_mode_set(-1, 1);
                                                goto block_84;
                                            }
                                        if (var_v1 & 32)
                                            {
                                                var_s0_2 = 0;
                                                if (pp_ld_s16(0x8014A108u) > 0)
                                                    {
                                                        do
                                                            {
                                                                player_state_set(var_s0_2, 1);
                                                                player_mode_set(var_s0_2, 1);
                                                                var_s0_2 = var_s0_2 + 1;
                                                            }
                                                        while (var_s0_2 < pp_ld_s16(0x8014A108u));
                                                    }
                                                if (var_s0_2 < 4)
                                                    {
                                                        do
                                                            {
                                                                player_state_set(var_s0_2, 0);
                                                                var_s0_2 = var_s0_2 + 1;
                                                            }
                                                        while (var_s0_2 < 4);
                                                    }
                                                goto block_84;
                                            }
                                        if (var_v1 & 64)
                                            {
                                                player_state_set(-1, 0);
                                                player_state_set(0, 1);
                                                goto block_84;
                                            }
                                        if (!(var_v1 & 512) && !(var_v1 & 1024) && !(var_v1 & 2048) && !(var_v1 & 4096) && !(var_v1 & 8192) && !(var_v1 & 134217728))
                                            {
                                                if (var_v1 & 16384)
                                                    {
                                                        pp_res_request(57, 0, 0, 0, 0);
                                                        goto block_84;
                                                    }
                                                if (var_v1 & 256)
                                                    {
                                                        pp_res_request(56, 0, 0, 0, 0);
                                                        var_s0_3 = 0;
                                                        if (pp_ld_s16(0x8014A108u) > 0)
                                                            {
                                                                do
                                                                    {
                                                                        player_state_set(var_s0_3, 1);
                                                                        player_mode_set(var_s0_3, 1);
                                                                        var_s0_3 = var_s0_3 + 1;
                                                                    }
                                                                while (var_s0_3 < pp_ld_s16(0x8014A108u));
                                                            }
                                                        if (var_s0_3 < 4)
                                                            {
                                                                do
                                                                    {
                                                                        player_state_set(var_s0_3, 0);
                                                                        var_s0_3 = var_s0_3 + 1;
                                                                    }
                                                                while (var_s0_3 < 4);
                                                            }
                                                        goto block_84;
                                                    }
                                                if (var_v1 & 128)
                                                    {
                                                        pp_res_request(60, 0, 0, 0, 0);
                                                        player_state_set(-1, 0);
                                                        player_state_set(0, 1);
                                                        goto block_84;
                                                    }
                                                if (var_v1 & 262144)
                                                    {
                                                        if ((s8)pp_ld_u8(0x80114650u) == 0)
                                                            {
                                                                scene_cleanup_slots();
                                                                player_cleanup_slots();
                                                                rom_race_load_slots_reset();
                                                            }
                                                        pp_display_enable(0);
                                                        if ((s8)pp_ld_u8(0x80114650u) == 0)
                                                            {
                                                                temp_v1 = (s8)pp_ld_u8(0x80156994u);
                                                                if (temp_v1 == 0 && pp_ld_s32(0x8014A110u) != 6 && pp_ld_s32(0x8014A110u) != 4 && pp_ld_s32(0x8014A110u) != 5)
                                                                    {
                                                                        voice_manager_start(8, 8, 0, 0, 0, 1.0f, 2.0e2f, 0);
                                                                    }
                                                                if (temp_v1 == 0 && pp_ld_s32(0x8014A110u) == 6)
                                                                    {
                                                                        pp_call_v(0x800C84FCu, "iiiii", "snd_listener_voice_pools_init", 5, pp_ai(5), pp_ai(64), pp_ai(1065353216), pp_ai(1128792064), pp_ai(0));
                                                                    }
                                                                visual_objects_update(1);
                                                            }
                                                        if (pp_ld_s32(0x8014A110u) == 6 || pp_ld_s32(0x8014A110u) == 4 || pp_ld_s32(0x8014A110u) == 5 || (s8)pp_ld_u8(0x80156994u) != 0)
                                                            {
                                                                pp_overlay_b_load();
                                                            }
                                                        if ((s8)pp_ld_u8(0x80114650u) == 0)
                                                            {
                                                                font_size_set(13);
                                                                font_size_set(10);
                                                                font_size_set(11);
                                                                font_size_set(12);
                                                                font_size_set(4);
                                                                font_size_set(1);
                                                                font_size_set(2);
                                                                font_size_set(3);
                                                                font_size_set(9);
                                                                font_size_set(8);
                                                                rom_osRecvMesg(0x801461D0u, 0, 1);
                                                                sp84 = pp_text_font_set(5);
                                                                rom_osSendMesg(0x801461D0u, 0, 0);
                                                                rom_osRecvMesg(0x801461D0u, 0, 1);
                                                                sp6C = pp_text_font_set(6);
                                                                rom_osSendMesg(0x801461D0u, 0, 0);
                                                                rom_osRecvMesg(0x801461D0u, 0, 1);
                                                                sp54 = pp_text_font_set(7);
                                                                rom_osSendMesg(0x801461D0u, 0, 0);
                                                            }
                                                        player_mode_set(-1, 0);
                                                        goto block_84;
                                                    }
                                                if (var_v1 & 16777216)
                                                    {
                                                        player_mode_set(-1, 1);
                                                        goto block_84;
                                                    }
                                                if (var_v1 & 8388608)
                                                    {
                                                        (s32)pp_call_i(0x800C813Cu, "ii", "pak_note_scan", 2, pp_ai(1), pp_ai(0));
                                                        visual_objects_update(1);
                                                        goto block_84;
                                                    }
                                                if (var_v1 & 536870912)
                                                    {
                                                        scene_cleanup_slots();
                                                        rom_race_load_slots_reset();
                                                        pp_res_request(55, 0, 0, 0, 0);
block_84:
                                                        var_v1 = pp_ld_s32(0x801174B4u);
                                                    }
                                            }
                                    }
                            }
                    }
                if (var_v1 & 2080636926)
                    {
                        (s32)pp_call_i(0x800A7480u, "iiiiiii", "view_fog_set", 7, pp_ai(1000), pp_ai(999), pp_ai((u32)(s32)pp_ld_u8(0x80114658u + 57 /*.unk39*/)), pp_ai((u32)(s32)pp_ld_u8(0x80114658u + 58 /*.unk3A*/)), pp_ai((u32)(s32)pp_ld_u8(0x80114658u + 59 /*.unk3B*/)), pp_ai(255), pp_ai(0));
                        (s32)pp_call_i(0x800A7480u, "iiiiiii", "view_fog_set", 7, pp_ai(1000), pp_ai(999), pp_ai((u32)(s32)pp_ld_u8(0x80114658u + 57 /*.unk39*/)), pp_ai((u32)(s32)pp_ld_u8(0x80114658u + 58 /*.unk3A*/)), pp_ai((u32)(s32)pp_ld_u8(0x80114658u + 59 /*.unk3B*/)), pp_ai(255), pp_ai(1));
                    }
            }
    }
}

PPRet pp_thunk_playgame_state_change(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_playgame_state_change();
    return r;
}
const PPPortInfo pp_info_playgame_state_change = { "playgame_state_change", 0x800CA3B4u, "", 'v', 32, pp_thunk_playgame_state_change, 'o' };
