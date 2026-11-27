/*
 * race_load — hand ports on the race-load path, car select to first frame.
 *
 * race_load_slots_reset (race_load_slots_reset.c) resets the resource slots on a change into a race or the
 * front end; its wait on the gfx task count hands time on through race_load_spin_hook, which the boot host
 * sets and this file holds.
 * race_load_venue sets up the venue once everything is resident. race_load_ghosts
 * adds the ghost cars for the race. race_load_slot_release frees one resource
 * slot's data. race_load_cmp_name returns strcmp's result:
 * a void port reads as 0 (equal) to the dispatch search, so these keep the int.
 *
 * Native: the loader record, the resource slots, the ghost tables and the car option tables are members of the model; the chunk table of the
 * venue's resource is a local ResTab; the WHDR entries of the world resource are WorldHdrEntry records made at their addresses (a block of the
 * resource).
 *
 * ROM: 0x800BB9B0 (2104 bytes)  race_load_venue
 * ROM: 0x800F6AB8 (2180 bytes)  race_load_ghosts
 * ROM: 0x8009508C (32 bytes)  race_load_cmp_name
 */
#include "native/nat_bounds.h"
#include "native/nat_ghost.h"
#include "native/nat_reschunks.h"
#include "physics/venue_native.h"
#include "native/nat_heap_alloc.h"
#include "native/nat_table.h"

s32 bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, Heap *arena);   /* boot/boot_spine.c */
void pp_res_chunks_init(ResTab *table, void *header_block);
s32 pp_strcmp(const u8 *s1, const u8 *s2);   /* game/libc/strcmp.c */
void *pp_lookup_with_output(ResTab *table, s32 key, s32 *out);   /* memory/lookup_with_output.c: the chunk's data in the block, NULL for none */
u32 heap_payload_origin(const void *payload);                    /* the original's address of a heap payload */
void pp_level_object_pools_init(s32 arg0);
void pp_view_scene_nodes_create(void);
void pp_model_node_tree_create(ModelNode *node, s16 parent);
void car_model_tables_init(s32 for_game);
void pp_car_slots_shuffle_load(s32 force);
void pp_effect_entity_pool_init(void);
void gate_table_load(void);
void pp_poly_pool_reset(void);
void road_data_load_and_ai_reset(void);
s32 pp_ghost_slot_bind(PakEntrySlot *h, s32 back, s32 select);
void car_effect_pools_init(void);
void effect_node_pool_init(void);
void venue_ids_init_and_spawn(void);
void road_tables_init(const u8 *road);   /* track/road_tables_init.c: the road resource of the venue (set above from the road slot) */
void track_point_list_advance(void);   /* track/track_point_list_advance.c: the step for the current track, on the lists the program data holds */
void battle_scorch_reset(void);   /* battle/src/battle_core.c: clears the scorch-mark ring (image B) */

void (*race_load_spin_hook)(void);
/* race_load_slots_reset is native, in race_load_slots_reset.c; the hook it waits through is this one */

#define KEY_WHDR 0x57484452   /* 'WHDR' */
#define KEY_GDAT 0x47444154   /* 'GDAT' */
#define KEY_GTLD 0x47544C44   /* 'GTLD' */
#define WORLD_ENTRY_BYTES 20u
#define CARS_PER_PLAYER 13
#define OPTION_SOUND_ROW 68   /* the sound option's table inside car_tex_index */

/* ---- race_load_venue the venue (track / arena) loader --------------------------
 * (idx = venue index s8 track_index: 0-5 tracks, 6-13 arenas, 14.. stunt /
 *  obstacle; async = load through the loader thread; quiet = skip the
 *  car_slots_shuffle_load start-up) -> 1 when the venue is resident and set up, 0 while a
 * requested resource is still loading (the caller race_prepare_step retries next
 * frame). Progress lives in venue_load and track_res_slots:
 *   venue_load.world_hdr_*  / track_res_slots.world_hdr_slot   resource idx+0x65 (venue world header block)
 *   venue_load.chunk_file_* / track_res_slots.chunk_file_slot   resource idx+0x78 (chunked file: WHDR/GDAT/GTLD), whdr_relocated, chunks_looked_up
 *   venue_load.gdat_*       / track_res_slots.gdat_slot  resource idx+0x8B -> the road header (audio_and_road_data.road_header)
 *   venue_load.track_blob_* / track_blob_slot        resource idx+0x9E (hhigh == 0) or idx+0xB1 -> track_blob
 *   venue_load.shared_*     the shared resources requested (synchronously, slot kind 0):
 *                unless state 0x100: 0x4C (mode 6 or an arena), then unless
 *                state 8 without the Expansion Pak: 0x44, then
 *                idx 0x12: 0x4E; tracks 0-5: pak ? 0x4E + (track + 0x52)
 *                : 0x4F; then 0x4D; always 0x3E; pak or venue >= 6:
 *                0x50 + 0x3D, else 0x51; 0x40; 2+ viewports: 0x42 (+0x41 when
 *                pak or venue >= 6); mode 6: 0x3F, mode 4: 0x43
 * One-time set-up (first call that finds everything resident): the object pools of the venue, the scene nodes of the view, scenery_first = -1, the venue's
 * WHDR entry (searched by name) -> scene_boxes, the model node tree, the road tables, the effect node pool, the venue ids, unless state 0x100 or quiet the car slot
 * shuffle, the car model tables, the finished bytes, the gate table, the road data and AI reset, tracks 0-5 the point list advance, the poly pool, the
 * effect entity pool, the car effect pools; the pak or an arena: the battle overlay's scorch ring reset. */

/* the one-time set-up flag of the loader record: the first byte of the word at its start, which the model holds as repeat[4].buttons
 * (race_prepare_step clears it the same way) */
static s32 venue_setup_done(void)
{
    return (s8)(repeat[4].buttons >> 24) != 0;
}
static void venue_setup_done_set(void)
{
    repeat[4].buttons = (repeat[4].buttons & 0x00FFFFFFu) | 0x01000000u;
}

static s32 vt_req(s32 id, s32 async)
{
    return bsp_resource_request((u32)id, 0, (u32)async, 0, 0);
}
static void vt_req0(s32 id) { vt_req(id, 0); }
static ResSlot *res_slot(s32 slot) { return &NAT_AT(res_slots, slot); }

/* the entry `i` of the WHDR chunk whose entries start at `first` (the records lie back to back in the resource, each made at its address) */
static WorldHdrEntry *world_entry(WorldHdrEntry *first, s32 i)
{
    if (i == 0)
        return first;
    return NAT_TABLE_RECORD(WorldHdrEntry, first, i, WORLD_ENTRY_BYTES);
}

/* bsearch over the `n` entries from `first` for the venue name: the library routine's halving, the order is strcmp of the names */
static WorldHdrEntry *world_entry_find(WorldHdrEntry *first, u32 n, const char *name)
{
    u32 lo = 0, count = n;
    s32 order;

    if (n == 0 || first == NULL)
        return NULL;
    while (count != 0) {
        u32 mid = lo + count / 2;

        order = strcmp(name, (const char *)world_entry(first, (s32)mid)->name);
        if (order < 0) {
            count = count / 2;
        } else if (order > 0) {
            lo = mid + 1;
            count = count / 2 - ((count & 1) ? 0u : 1u);
        } else {
            return world_entry(first, (s32)mid);
        }
    }
    if (lo < n && strcmp(name, (const char *)world_entry(first, (s32)lo)->name) == 0)
        return world_entry(first, (s32)lo);
    return NULL;
}

/* the first road box of a WHDR entry: its word holds the original's address of the box (relocated by race_load_venue), a place in the chunk file */
static ModelNode *venue_first_box(const WorldHdrEntry *entry)
{
    const u8 *chunk_file = (const u8 *)res_slot(track_res_slots.chunk_file_slot)->p0C;

    return NAT_RECORD_AT(ModelNode, chunk_file + (entry->first - heap_payload_origin(chunk_file)));
}

s32 race_load_venue(s32 idx, s32 async, s32 quiet)
{
    ResTab chunks;
    void *base;
    const u8 *wh;
    ResSlot *slot;

    if (venue_load.world_hdr_requested == 0) {
        track_res_slots.world_hdr_slot = vt_req(idx + 0x65, async);
        venue_load.world_hdr_requested = 1;
    }
    if (res_slot(track_res_slots.world_hdr_slot)->loaded == 0)
        return 0;
    venue_load.world_hdr_seen_a = 1;
    venue_load.world_hdr_seen_b = 1;
    venue_load.world_hdr_seen_c = 1;
    if (venue_load.chunk_file_requested == 0) {
        track_res_slots.chunk_file_slot = vt_req(idx + 0x78, async);
        venue_load.chunk_file_requested = 1;
    }
    if (res_slot(track_res_slots.chunk_file_slot)->loaded == 0)
        return 0;
    venue_load.chunk_file_seen = 1;
    if (venue_load.chunks_looked_up == 0) {
        base = res_slot(track_res_slots.chunk_file_slot)->p0C;
        pp_res_chunks_init(&chunks, base);
        wh = (const u8 *)pp_lookup_with_output(&chunks, KEY_WHDR, NULL);
        if (wh == NULL)
            pp_fault("race_load_venue: the world resource has no WHDR chunk", (u32)idx);
        venue_whdr = NAT_RECORD_AT(WorldHdr, wh);
        venue_whdr_entries = venue_whdr->count > 0 ? NAT_RECORD_AT(WorldHdrEntry, wh + 4) : NULL;
        if (venue_load.whdr_relocated == 0) {
            if (venue_whdr->count > 0) {
                s32 i = 0;

                do {
                    world_entry(venue_whdr_entries, i)->first += heap_payload_origin(base);   /* the file offset becomes the original's address */
                    i++;
                } while (i < venue_whdr->count);
            }
            venue_load.whdr_relocated = 1;
        }
        level.object_tree = (ObjTreeNode *)pp_lookup_with_output(&chunks, KEY_GDAT, &object_tree_chunk_word.value);
        level.placement_keys = (PlacementKeyBlock *)pp_lookup_with_output(&chunks, KEY_GTLD, &placement_key_count);
        venue_load.chunks_looked_up = 1;
    }
    if (venue_load.gdat_requested == 0) {
        track_res_slots.gdat_slot = vt_req(idx + 0x8B, async);
        venue_load.gdat_requested = 1;
    }
    if (res_slot(track_res_slots.gdat_slot)->loaded == 0)
        return 0;
    venue_load.gdat_seen_a = 1;
    venue_load.gdat_seen_b = 1;
    if (venue_load.gdat_done == 0) {
        audio_and_road_data.road_header = (RoadHeader *)res_slot(track_res_slots.gdat_slot)->p0C;
        venue_load.gdat_done = 1;
    }
    if (venue_load.track_blob_requested == 0) {
        s32 blob = hhigh ? 0xB1 : 0x9E;

        venue_load.track_blob_slot = (u32)vt_req(blob + idx, async);
        venue_load.track_blob_requested = 1;
    }
    slot = res_slot((s32)venue_load.track_blob_slot);
    if (slot->loaded == 0)
        return 0;
    venue_load.track_blob_seen_a = 1;
    venue_load.track_blob_seen_b = 1;
    if (venue_load.track_blob_done == 0) {
        track_blob = slot->p0C;
        venue_load.track_blob_done = 1;
    }
    if (venue_load.shared_requested == 0) {
        venue_load.shared_requested = 1;
        if (!(gstate & 0x100u)) {
            u32 st = gstate;
            s32 mode;

            if (game_mode == 6 || (idx >= 6 && idx < 14)) {
                vt_req0(0x4C);
                st = gstate;
            }
            if (!(st & 8u) || expansion_pak != 0) {
                vt_req0(0x44);
                if (idx == 0x12) {
                    vt_req0(0x4E);
                } else if (idx >= 0 && idx < 6) {
                    if (expansion_pak != 0) {
                        vt_req0(0x4E);
                        vt_req0(track_index + 0x52);
                    } else {
                        vt_req0(0x4F);
                    }
                }
                vt_req0(0x4D);
            }
            vt_req0(0x3E);
            if (expansion_pak != 0 || track_index >= 6) {
                vt_req0(0x50);
                vt_req0(0x3D);
            } else {
                vt_req0(0x51);
            }
            vt_req0(0x40);
            if (nplayers >= 2) {
                vt_req0(0x42);
                if (expansion_pak != 0 || track_index >= 6)
                    vt_req0(0x41);
            }
            mode = game_mode;
            if (mode == 6)
                vt_req0(0x3F);
            else if (mode == 4)
                vt_req0(0x43);
        }
        venue_load.setup_set_a = 1;
        venue_load.setup_set_c = 1;
        venue_load.setup_set_b = 1;
    }
    if (venue_setup_done())
        return 1;
    venue_setup_done_set();
    pp_level_object_pools_init((s16)idx);
    pp_view_scene_nodes_create();
    scenery_first = -1;
    {
        /* the venue's WHDR entry: the table venue_name_addr names the venue's name text by address, the names lie back to back from the first */
        const char *name = (const char *)&NAT_AT(venue_name_text, NAT_AT(venue_name_addr, idx) - venue_name_addr[0]);
        WorldHdrEntry *entry = world_entry_find(venue_whdr_entries, (u32)venue_whdr->count, name);

        if (entry == NULL)
            pp_fault("race_load_venue: no WHDR entry for the venue", (u32)idx);
        scene_boxes = venue_first_box(entry);
    }
    pp_model_node_tree_create(venue_model_node(0), -1);
    road_tables_init((const u8 *)audio_and_road_data.road_header);
    effect_node_pool_init();
    venue_ids_init_and_spawn();
    if ((gstate & 0x100u) == 0 && quiet == 0)
        pp_car_slots_shuffle_load(0);
    car_model_tables_init((gstate & 0x100u) == 0);
    finished[0].controller = 0;
    finished[1].controller = 0;
    gate_table_load();
    road_data_load_and_ai_reset();
    if (track_index >= 0 && track_index < 6)
        track_point_list_advance();
    pp_poly_pool_reset();
    pp_effect_entity_pool_init();
    car_effect_pools_init();
    if (expansion_pak != 0 || (u32)idx >= 6u)
        battle_scorch_reset();
    return 1;
}

/* the car colour byte of a profile block (profile_colour_get): the byte +2 of the record of the block's mode (6, 4, 5, else the race one) */
static u8 profile_block_colour(const ProfileBlock *block)
{
    switch (block->mode) {
    case 6: return block->b6[2];
    case 4: return block->b4[2];
    case 5: return block->b5[2];
    default: return block->a[2];
    }
}

/* the best time of a venue row of a profile block: a halfword of the 96-byte row (the rows lie in prog_a) */
static u16 profile_block_best_time(const ProfileBlock *block, s32 row)
{
    s32 at = 0xE0 - 0x8C + 96 * row;

    return (u16)((NAT_AT(block->prog_a, at) << 8) | NAT_AT(block->prog_a, at + 1));
}

/* the profile block of player p: the handle word -> the profile slot -> its data handle -> the block */
static ProfileBlock *player_profile_block(s32 p)
{
    return NAT_AT(players, p).profile->object->next->data;
}

/* ---- race_load_ghosts ghost-race set-up (mode 2) ---------------------------------
 * Runs only in game mode 2. n = Expansion Pak ? 4 : 2 ghost slots. Once (ghost_refs_init_done): the profile handle cells ghost_race_profile_refs[i] name the
 * profile records ghost_race_profile_slots[i] and the handle cells ghost_race_header_cells[i] the ghost headers ghost_race_headers[i] (i < n). Attract (no_hud):
 * the slot count and the human count are 1. Then, for every human player i: the list cell ghost_race_entry_slots[i] names the entry ghost_race_entries[i]
 * (ghost_binds[i] names the cell, the entry's image the header cell); the player's ghost header: loaded = -1, best_time = the venue's best time word (u16 of the row
 * (hhigh ? 6 : 0) + track of the player's profile), player = track, mode = hhigh, name and idents of the profile, setup_front[0] = the car colour, 12 bytes of the car
 * setup (the car's saved setup record), car, tick_len; unless attract: tail = (s32)((f32)((f64)best venue length + 10.0) * ticks_per_sec) samples and a heap
 * buffer of 3 bytes each; head = 0. Then the slots i in [humans, n): a saved ghost list entry e = ghost_binds[i].slot (stop at the first NULL) is bound (back 1,
 * select 1); 0 -> the entry is dropped (ghost_binds[i..2] = [i+1..3]); else the ghost becomes car c (the running count, starting at the humans): its player record
 * (cleared, handle = the profile handle cell i, the profile record cleared with the ghost's name, car = port = i, active = header setup_front[0]), the seven per-car
 * option bytes of the player i and the car <- the header's setup, the two wheel scales <- wheel_front / wheel_rear / 100 + 0.75, the car slot c (model, track,
 * car type, tune, variant, selection = c, flags 0xB0, kind 6), the car c (kind 2, fastin_modeltime = header tick_len); the count + 1 -> nslots. Finally num_humans
 * = local_player_count = the count. */

void race_load_ghosts(void)
{
    s32 n = expansion_pak ? 4 : 2;
    s32 player_index = 0;
    s32 count;
    s32 humans;

    if (game_mode != 2)
        return;
    if (ghost_refs_init_done == 0) {
        s32 i;

        for (i = 0; i < n; i++) {
            ghost_race_profile_refs[i].slot = &ghost_race_profile_slots[i];
            ghost_race_header_cells[i].header = &ghost_race_headers[i];
        }
        ghost_refs_init_done = 1;
    }
    if (no_hud != 0) {
        track_state_block.nslots = 1;
        num_humans = 1;
    }
    humans = num_humans;
    count = humans;
    if (humans > 0) {
        do {
            PlayerRec *player = &NAT_AT(players, player_index);
            ProfileSlot *profile = player->profile->object;
            ProfileBlock *block = player_profile_block(player_index);
            GhostHeader *header;
            const u8 *setup;
            s32 car;

            ghost_race_entry_slots[player_index].entry = &ghost_race_entries[player_index];
            NAT_AT(ghost_binds, player_index).slot = &ghost_race_entry_slots[player_index];
            header = ghost_race_header_cells[player_index].header;
            ghost_race_entries[player_index].image = &ghost_race_header_cells[player_index];
            header->loaded = -1;
            header->best_time = profile_block_best_time(block, (hhigh ? 6 : 0) + track_index);
            header->player = (s8)track_index;
            header->mode = (u8)hhigh;
            memcpy(header->name, profile->name, sizeof header->name);
            header->ident_a = profile->w12;
            header->ident_b = profile->w16;
            header->setup_front[0] = profile_block_colour(block);
            car = NAT_AT(slots, player_index).model;
            (void)NAT_AT(block->cars, car * 16 + 4 + 11);   /* the 12 bytes of the setup lie inside the car table */
            setup = &NAT_AT(block->cars, car * 16 + 4);
            header->setup_front[1] = setup[0];
            header->setup_front[2] = setup[1];
            header->tire = (s8)setup[2];
            header->setup_mid[0] = setup[3];
            header->setup_mid[1] = setup[4];
            header->paint_r = setup[5];
            header->paint_g = setup[6];
            header->paint_b = (s8)setup[7];
            header->tyre = (s8)setup[8];
            header->setup_gap = setup[9];
            header->wheel_front = (s8)setup[10];
            header->wheel_rear = (s8)setup[11];
            header->car = (u8)car;
            header->tick_len = tick_len;
            if (no_hud == 0) {
                f32 length = NAT_AT(track_time_limit, track_index);
                f32 seconds = (f32)(length + 10.0);
                s32 samples = pp_f2i_s32(seconds * ticks_per_sec);

                header->tail = (u32)samples;
                header->offset = heap_alloc_payload(NULL, (u32)(samples * 3));
            }
            header->head = 0;
            player_index++;
        } while (player_index < num_humans);
    }
    if (player_index < n) {
        for (;;) {
            PakEntrySlot *bound = NAT_AT(ghost_binds, player_index).slot;

            if (bound == NULL)
                break;
            if (pp_ghost_slot_bind(bound, 1, 1) == 0) {
                s32 v;

                for (v = player_index; v < 3; v++)
                    ghost_binds[v].slot = ghost_binds[v + 1].slot;
            } else {
                PakEntry *entry = ghost_entry(ghost_binds[player_index].slot);
                GhostHeader *header = ghost_header(entry);
                GhostDataHandle *samples = ghost_samples(entry);
                PlayerRec *player = &NAT_AT(players, player_index);
                SlotStatus *slot = &NAT_AT(slots, count);
                Car *car = &NAT_AT(cars, count);
                s32 o13 = CARS_PER_PLAYER * player_index;
                s32 model = header->car;

                header->offset = samples != NULL ? samples->samples : NULL;
                header->head = 0;
                memset(player, 0, sizeof *player);
                player->profile = (default_car_t *)&ghost_race_profile_refs[player_index];
                memset(ghost_race_profile_refs[player_index].slot, 0, sizeof *ghost_race_profile_refs[player_index].slot);
                memcpy(ghost_race_profile_refs[player_index].slot->name, header->name, sizeof header->name);
                player->car_slot = (u8)player_index;
                player->port = (u8)player_index;
                player->active = header->setup_front[0];
                NAT_AT(car_trans.current, o13 + model) = (s8)header->setup_front[1];
                NAT_AT(car_engine.current, o13 + model) = (s8)header->setup_front[2];
                NAT_AT(car_tire.current, o13 + model) = header->tire;
                NAT_AT(car_frame.current, o13 + model) = (s8)header->setup_mid[0];
                NAT_AT(car_param_idx.v, CARS_PER_PLAYER + o13 + model) = (s8)header->setup_mid[1];
                NAT_AT(car_tex_index, CARS_PER_PLAYER + o13 + model) = header->tyre;
                NAT_AT(car_tex_index, OPTION_SOUND_ROW + CARS_PER_PLAYER + o13 + model) = (s8)header->setup_gap;
                NAT_AT(wheel_scale_front, CARS_PER_PLAYER + o13 + model) = (f32)header->wheel_front / 100.0f + 0.75f;
                NAT_AT(wheel_scale_rear, CARS_PER_PLAYER + o13 + model) = (f32)header->wheel_rear / 100.0f + 0.75f;
                slot->model = (u8)model;
                slot->track = header->player;
                slot->car_type = header->paint_r;
                slot->tune_3_ = header->paint_g;
                slot->start_place = (u8)count;
                slot->variant_4_ = (u8)header->paint_b;
                slot->flags_6_ = 0xB0;
                slot->kind = 6;
                car->kind = 2;
                car->fastin_modeltime = header->tick_len;
                count++;
                track_state_block.nslots = (s16)count;
            }
            player_index++;
            if (!(player_index < n))
                break;
        }
    }
    num_humans = (s16)count;
    local_player_count = (s16)count;
}

/* ---- the two bsearch comparators of the load path ---------------------------
 * race_load_cmp_name is the comparator bsearch calls for the texture directory (MBOX_FindTexture_Err: key name vs 36-byte directory entry). The
 * ROM body is `jal strcmp` with the arguments unchanged and returns its v0 (nothing touches v0 after the jal). The original's second comparator
 * (strcmp of both names + 4) is world_entry_find's strcmp of the venue name and WorldHdrEntry.name (tools/native/dead_functions.tsv). The generated ports are typed void ('v'), so through the dispatch bsearch always saw 0 = "equal" and returned the middle entry: on the race
 * load the MAP_LG lookup found a font glyph sheet and the minimap blit AnimateTrackMap cleared 4.6 KB of that font resource, then faulted. These
 * return the strcmp result. The venue world header search of race_load_venue is a typed search (world_entry_find) and no longer goes through bsearch.
 * */
/* strcmp of the two NUL-terminated names (the texture directory is a block of the resource image): the bytes are
 * read through the memory view and compared by the native strcmp */
static s32 names_compare(u32 a, u32 b)
{
    u8 *first = nb_load(a, nb_strlen(a) + 1u, NULL);
    u8 *second = nb_load(b, nb_strlen(b) + 1u, NULL);
    s32 order = pp_strcmp(first, second);

    nb_free(first);
    nb_free(second);
    return order;
}

s32 race_load_cmp_name(u32 a, u32 b)
{
    return names_compare(a, b);
}
