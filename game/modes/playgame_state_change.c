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
 * Native: the state words are gstate (0x801174B4), gstate_next, gstate_latch, num_humans, nplayers, the load-slot and screen flag bytes and the model's names
 * for the rest; the private copies of the helpers are static native functions over the same members (the resource slots are arr_80156D38[64] with a bound
 * check, the resource size table arr_8002E580[184]; the overlay flags are pp_ovl_flag_a / pp_ovl_flag_b; the font metrics are the loader's, reached through
 * nat_font.h as text_font_tables_refresh does). The ghost list is ghost_refs_a (its head word is the first element of the list the original reads as
 * arr_8012E690[6].z); a node holds the link to its object, whose own first word is the next node. The pak note of a player is
 * players[i].handle_48 -> ProfileSlot (note, +8), handed to the callee as an N64 address (0 when the player has none). The receive slot of an async
 * resource request is a local with a stack address (nat_local_addr). A resource request with skip set and every slot taken used an uninitialised register
 * as the slot in the original; the native code uses -1 there (no caller passes skip).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_font.h"
#include "rom_calls.h"
#undef heap_alloc_at
#undef heap_free
#undef player_cleanup_slots
#undef view_fog_set

/* the converted callees, called directly */
s32 pp_font_size_set(s32 sel);
void pp_frame_submit_and_poll_inputs(void);
u32 heap_alloc_at(u32 addr, u32 size);
u32 pp_heap_block_size(u32 address);
void pp_heap_block_use_count_adjust(u32 address, s32 decrement);
void heap_free(u32 address, s32 tag);
void player_cleanup_slots(void);
void pp_player_mode_set(s32 player, s32 value);
void pp_player_state_set(s32 player, s32 value);
void pp_res_load(s32 index);
void pp_res_slot_activate(s32 index);
void pp_res_slot_type_init(s32 arg0);
void pp_sync_entry_register(s32 arg0, s32 arg1);
void view_fog_set(s16 near_clip, s16 far_clip, s8 red, s8 green, u8 blue, u8 alpha, s32 view);
void pp_visual_objects_update(s32 action);

void pp_playgame_state_change(void);
void pp_pak_file_active_set(PakNoteHandle *handle, s32 active);
void pp_snd_listener_voice_pools_init(s32 numA, s32 numB, f32 arg2, f32 arg3, s32 arg4);
void pp_pak_note_scan(u32 a0, u32 a1);

#define OVERLAY_BASE 0x8038A400u    /* the overlay region: loaded and released as one heap block */
#define OVERLAY_END 0x803BB380u

/* game_load_overlay @ 0x800A11E4 (private copy): once per overlay, claims [dst, dst_end) in the heap, locks the block, inflates the image from `rom`,
 * clears [clear_start, clear_end) and sets the flag. */
static void load_overlay(u32 dst, u32 dst_end, u32 clear_start, u32 clear_end, s8 *loaded, u32 rom)
{
    u32 reserved;

    if (*loaded != 0)
        return;
    reserved = heap_alloc_at(dst, (s32)(dst_end - dst));
    pp_heap_block_use_count_adjust(reserved, 0);
    inflate_decompress(rom, dst, 1);
    rom_bzero(clear_start, (s32)(clear_end - clear_start));
    *loaded = 1;
}

/* overlay_b_load @ 0x800A1244 (private copy): the ROM pointer of overlay B is the word at 0x8002B024 */
static void pp_overlay_b_load(void)
{
    load_overlay(OVERLAY_BASE, OVERLAY_END, 0x80394F70u, 0x8039B440u, &pp_ovl_flag_b, gViewportOffsetXExtra[5].unk_4);
}

static void overlay_release(void)
{
    rom_osRecvMesg(0x80152770u, 0, 1);
    heap_free(OVERLAY_BASE, 0);
    rom_osSendMesg(0x80152770u, 0, 0);
}

/* display_enable @ 0x800C8FA4 (private copy) */
static void pp_display_enable(s32 on)
{
    if (on) {
        if (display.enabled == 0) {
            if (pp_ovl_flag_b) {
                overlay_release();
                pp_ovl_flag_b = 0;
            }
            load_overlay(OVERLAY_BASE, OVERLAY_END, 0x803B9A50u, 0x803BAE20u, &pp_ovl_flag_a, gViewportOffsetXExtra[5].unk_0);
            display.enabled = 1;
        }
    } else if (display.enabled) {
        if (pp_ovl_flag_a) {
            overlay_release();
            pp_ovl_flag_a = 0;
        }
        display.enabled = 0;
    }
}

/* The data of a font slot (its first word is the address of the font metrics). A slot that a resource request makes during the call holds the address
 * a callee returned; the thunk side decodes that word out of the native state on first use and drops the decoded copy after the call (as nat_font_adopt
 * does for the metrics); in the end state the loader's own object is registered at the address already. */
#define SLOT_DATA_LAZY 8
static NatFontSlotData slot_data_lazy[SLOT_DATA_LAZY];
static int slot_data_lazy_n;

static NatFontSlotData *font_slot_data(u32 p0c)
{
    if (nat_foreign_host(p0c) == NULL) {
        if (slot_data_lazy_n == SLOT_DATA_LAZY)
            pp_fault("font_slot_data: too many font slots", p0c);
        slot_data_lazy[slot_data_lazy_n].bank = nat_peek_u32(p0c);
        nat_foreign_add(p0c, 4, &slot_data_lazy[slot_data_lazy_n], sizeof slot_data_lazy[0], 0, 0, "font slot data");
        slot_data_lazy_n++;
    }
    return (NatFontSlotData *)nat_map_host(p0c);
}

/* text_font_tables_refresh @ 0x800B3D18 (private copy): reloads the current text font */
static void pp_text_font_tables_refresh(s32 force)
{
    ResSlot *slot = &NAT_AT(arr_80156D38, text.font_slot);
    NatFontSlotData *data = font_slot_data(slot->p0C);
    u32 p = data->bank;
    NlFontMetrics *bank = nat_font_bank(p);
    s32 i;

    if (force || bank != text.bank) {
        text.bank = bank;
        text.glyphs = bank->glyph;
        p += (u32)(bank->hdr.table_count * 12) * 1u + NL_FONTHDR_SIZE;
        if (bank->hdr.kerning != 0) {
            for (i = 0; i < bank->hdr.table_count; i++) {
                bank->glyph[i].image = p;
                p += (u32)(s32)bank->hdr.table_count * 1u;
            }
        }
        for (i = 0; i < 256; i++)
            text.char_to_glyph[i] = -1;
        for (i = 0; i < bank->hdr.table_count; i++)
            text.char_to_glyph[bank->glyph[i].code] = (s16)i;
    }
    bank = text.bank;
    if (force) {
        for (i = 0; i < bank->hdr.b11; i++)
            NAT_AT(text.page_tex, i) = (s32)NAT_AT(arr_80151AE8, text.tex_slot).first + i * 36;
        text.line_gap = (s8)bank->hdr.b4;
        text.char_gap = bank->hdr.char_gap;
    }
    text.tex_fmt = bank->hdr.mode == 1 ? 4 : 3;
    text.tex_siz = bank->hdr.mode == 1 ? 0 : 1;
}

/* res_slot_find @ 0x80097694 (private copy) */
static s32 pp_res_slot_find(s32 type, s8 sub)
{
    s32 i;

    for (i = 0; i < 64; i++) {
        const ResSlot *slot = &NAT_AT(arr_80156D38, i);
        if (slot->p0C != 0 && type == slot->type && (sub < 0 || sub == slot->sub))
            return i;
    }
    return -1;
}

/* res_request @ 0x80097798 (private copy): the slot of resource `kind` (sub-type `flag`), made when none is held, then loaded (or queued when async) */
static s32 pp_res_request(s32 kind, s32 skip, s32 async, s32 flag, u32 buf)
{
    s32 i;
    s32 slot;
    s32 found = -1;

    if (skip == 0 && (found = pp_res_slot_find(kind, (s8)flag)) >= 0) {
        slot = found;
        if (NAT_AT(arr_80156D38, slot).loaded_3 != 0)
            res_models_mirror_apply(slot);
        return slot;
    }
    slot = found;
    for (i = 0; i < 64; i++) {
        ResSlot *r = &arr_80156D38[i];
        s32 size;

        if (r->p0C != 0)
            continue;
        r->f0 = 0;
        r->loaded = 0;
        r->active = 0;
        r->mode = 0;
        r->type = (u8)kind;
        r->sub = (s8)flag;
        size = (NAT_AT(arr_8002E580, kind).unk_0 + 31) & ~31;
        if (flag != 0)
            r->p0C = (u32)heap_handle_alloc(buf, size);
        else
            r->p0C = (u32)heap_alloc((s32)buf, size);
        r->unk_8 = (u32)pp_heap_block_size(r->p0C);
        pp_res_slot_type_init(i);
        slot = i;
        break;
    }
    if (async != 0) {
        u32 message = 0;

        rom_osRecvMesg(0x80035440u, nat_local_addr(&message, sizeof message), 1);
        nat_local_release(&message);
        unk_801569AC = slot;
        rom_osSendMesg(0x80156BB0u, 0, 1);
    } else {
        pp_res_load(slot);
    }
    return slot;
}

/* snd_master_volume_queue @ 0x800C9210 (private copy) */
static u32 f32_bits(f32 v)
{
    u32 b;

    memcpy(&b, &v, sizeof b);
    return b;
}

static void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second)
{
    SndCmdSlot *cmd;

    rom_osRecvMesg(0x80142728u, 0, 1);
    cmd = (SndCmdSlot *)nat_map_host(snd_cmd_alloc());
    cmd->kind = 10;
    if (blend < 0.0f)
        cmd->value = f32_bits(0.0f);
    else
        cmd->value = f32_bits(blend > 1.0f ? 1.0f : blend);
    cmd->arg08 = f32_bits(amount < 0.0f ? 0.0f : amount);
    cmd->byte0C = (s8)first;
    cmd->byte0D = (s8)second;
    rom_osSendMesg(0x80142728u, 0, 0);
    rom_osSendMesg(0x801427A8u, nat_map_n64(cmd), 0);
}

/* text_font_set @ 0x800B4200 (private copy): returns the previous font */
static s32 pp_text_font_set(s32 selection)
{
    s8 old = text.font;

    text.font = (s8)selection;
    if (selection != -1) {
        text.font_slot = pp_res_slot_find(text.font + 38, -1);
        if (text.font_slot < 0) {
            text.font_slot = pp_res_request(text.font + 38, 0, 0, 1, 0);
            pp_res_slot_activate(text.font_slot);
        }
        text.tex_slot = pp_res_slot_find(text.font + 22, -1);
        if (text.tex_slot < 0) {
            text.tex_slot = pp_res_request(text.font + 22, 0, 0, 0, unk_80114740);
            pp_res_slot_activate(text.tex_slot);
        }
        pp_text_font_tables_refresh(old != selection);
    }
    if (selection == 0)
        text_spacing_set(1);
    return old;
}

/* the voice manager of a menu state: restarted in full unless the Expansion Pak flag is set */
static void voice_manager_restart_full(void)
{
    voice_manager_start(32, 16, 16, 5, 64, 1.0f, 2.0e2f, 0);
    voice_buffers_free();
}

/* the human players to state 1 and mode 1, the rest of the four to state 0 */
static void players_state_set_all(void)
{
    s32 i = 0;

    if (num_humans > 0) {
        do {
            pp_player_state_set(i, 1);
            pp_player_mode_set(i, 1);
            i++;
        } while (i < num_humans);
    }
    if (i < 4) {
        do {
            pp_player_state_set(i, 0);
            i++;
        } while (i < 4);
    }
}

/* playgame_state_change @ 0x800CA3B4 */
void pp_playgame_state_change(void)
{
    s32 state;

    if ((s32)gstate == gstate_next)
        return;
    state_change_preprocess();
    state = gstate_next;
    gstate = (u32)state;
    if (state & 1) {
        unk_801461F8 = 0;
        unk_80146205 = 0;
        screen.left_once = 0;
        unk_80149774.unk_0 = 0;
        unk_80149794 = 0;
        unk_801497C4 = 0;
        rom_race_load_slots_reset();
        if (unk_80156994 == 0)
            voice_manager_restart_full();
        pp_display_enable(1);
        num_humans = 1;
        nplayers = 1;
        init_state_begin();
        viScheduleTick(3.0e1f);
        pp_frame_submit_and_poll_inputs();
        pp_frame_submit_and_poll_inputs();
        pp_frame_submit_and_poll_inputs();
        records_reset();
        state = (s32)gstate;
        gstate_next = 2;
    } else if (state & 2) {
        player_cleanup_slots();
        rom_race_load_slots_reset();
        if (unk_80156994 == 0)
            voice_manager_restart_full();
        pp_snd_master_volume_queue((f32)options.sfx_volume / 1.0e1f, unk_80123FB4, 0, 1);
        pp_display_enable(1);
        frontend_res_ensure_active();
        pp_player_state_set(-1, 0);
        pp_player_state_set(0, 1);
        pp_player_mode_set(-1, 1);
        state = (s32)gstate;
    } else if (!(state & 1073741824)) {
        if (state & 4) {
            player_cleanup_slots();
            rom_race_load_slots_reset();
            if (unk_80156994 == 0)
                voice_manager_restart_full();
            pp_snd_master_volume_queue((f32)options.sfx_volume / 1.0e1f, unk_80123FB8, 0, 1);
            pp_display_enable(1);
            frontend_res_ensure_active();
            if (!(gstate_latch & 8183744)) {
                s32 i;

                for (i = 0; i < num_humans; i++) {
                    const PlayerRec *player = &NAT_AT(players, i);

                    if (player->handle_48 != NULL) {
                        PakNoteHandle *note = player->handle_48->object->note;

                        pp_pak_file_active_set(note != NULL ? (PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, nat_map_n64(note)) : NULL, 0);
                    }
                }
            }
            pp_player_state_set(-1, 0);
            pp_player_state_set(0, 1);
            pp_player_mode_set(-1, 1);
            if (unk_80156994 != 0 && !(gstate_latch & 8126464) && options.song < 13) {
                pp_snd_master_volume_queue((f32)options.music_volume / 1.0e1f, unk_80123FBC, 1, 0);
                pp_sync_entry_register(6, 1);
            }
            state = (s32)gstate;
            mirror_a = 0;
        } else if (state & 8) {
            const GhostRefA *node;

            for (node = ghost_refs_a.first; node != NULL; node = node->next->next)
                pak_note_image_release(nat_map_n64(node));
            scene_cleanup_slots();
            player_cleanup_slots();
            rom_race_load_slots_reset();
            if (unk_80156994 == 0)
                voice_manager_start(8, 8, 0, 0, 0, 1.0f, 2.0e2f, 0);
            pp_display_enable(0);
            if (unk_80156994 != 0)
                pp_overlay_b_load();
            state = (s32)gstate;
        } else if (state & 16) {
            pp_player_state_set(-1, 0);
            pp_player_state_set(0, 1);
            pp_player_mode_set(-1, 1);
            state = (s32)gstate;
        } else if (state & 32) {
            players_state_set_all();
            state = (s32)gstate;
        } else if (state & 64) {
            pp_player_state_set(-1, 0);
            pp_player_state_set(0, 1);
            state = (s32)gstate;
        } else if (!(state & (512 | 1024 | 2048 | 4096 | 8192 | 134217728))) {
            if (state & 16384) {
                pp_res_request(57, 0, 0, 0, 0);
                state = (s32)gstate;
            } else if (state & 256) {
                pp_res_request(56, 0, 0, 0, 0);
                players_state_set_all();
                state = (s32)gstate;
            } else if (state & 128) {
                pp_res_request(60, 0, 0, 0, 0);
                pp_player_state_set(-1, 0);
                pp_player_state_set(0, 1);
                state = (s32)gstate;
            } else if (state & 262144) {
                if (no_hud == 0) {
                    scene_cleanup_slots();
                    player_cleanup_slots();
                    rom_race_load_slots_reset();
                }
                pp_display_enable(0);
                if (no_hud == 0) {
                    s8 expansion = unk_80156994;

                    if (expansion == 0 && game_mode != 6 && game_mode != 4 && game_mode != 5)
                        voice_manager_start(8, 8, 0, 0, 0, 1.0f, 2.0e2f, 0);
                    if (expansion == 0 && game_mode == 6)
                        pp_snd_listener_voice_pools_init(5, 64, 1.0f, 2.0e2f, 0);
                    pp_visual_objects_update(1);
                }
                if (game_mode == 6 || game_mode == 4 || game_mode == 5 || unk_80156994 != 0)
                    pp_overlay_b_load();
                if (no_hud == 0) {
                    pp_font_size_set(13);
                    pp_font_size_set(10);
                    pp_font_size_set(11);
                    pp_font_size_set(12);
                    pp_font_size_set(4);
                    pp_font_size_set(1);
                    pp_font_size_set(2);
                    pp_font_size_set(3);
                    pp_font_size_set(9);
                    pp_font_size_set(8);
                    rom_osRecvMesg(0x801461D0u, 0, 1);
                    pp_text_font_set(5);
                    rom_osSendMesg(0x801461D0u, 0, 0);
                    rom_osRecvMesg(0x801461D0u, 0, 1);
                    pp_text_font_set(6);
                    rom_osSendMesg(0x801461D0u, 0, 0);
                    rom_osRecvMesg(0x801461D0u, 0, 1);
                    pp_text_font_set(7);
                    rom_osSendMesg(0x801461D0u, 0, 0);
                }
                pp_player_mode_set(-1, 0);
                state = (s32)gstate;
            } else if (state & 16777216) {
                pp_player_mode_set(-1, 1);
                state = (s32)gstate;
            } else if (state & 8388608) {
                pp_pak_note_scan(1, 0);
                pp_visual_objects_update(1);
                state = (s32)gstate;
            } else if (state & 536870912) {
                scene_cleanup_slots();
                rom_race_load_slots_reset();
                pp_res_request(55, 0, 0, 0, 0);
                state = (s32)gstate;
            }
        }
    }
    if (state & 2080636926) {
        view_fog_set(1000, 999, unk_80114691, unk_80114692, unk_80114693, 255, 0);
        view_fog_set(1000, 999, unk_80114691, unk_80114692, unk_80114693, 255, 1);
    }
}

PPRet pp_thunk_playgame_state_change(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    /* the harness state keeps the ghost list head as a plain word of the image: make its first node an object, the chain follows */
    u32 first_a = nat_peek_u32(0x8012E6E0u);
    NatFontAttach font;

    if (first_a)
        ghost_refs_a.first = (GhostRefA *)nat_obj_at(NAT_SID_GhostRefA, first_a);
    nat_font_attach(&font);
    pp_playgame_state_change();
    while (slot_data_lazy_n > 0)
        nat_foreign_remove(&slot_data_lazy[--slot_data_lazy_n]);
    nat_font_detach(&font);
    return r;
}
const PPPortInfo pp_info_playgame_state_change = { "playgame_state_change", 0x800CA3B4u, "", 'v', 32, pp_thunk_playgame_state_change, 'o' };
