/*
 * game_late_init — late game initialisation, run by the main thread after the scheduler is up.
 *
 * Sets up the heaps (heap_system_init(50, 10)), saves the options, waits for the boot info word
 * at 0x80000300 and runs viewport_setup with the TV type and the screen size. It allocates the
 * three 140832-byte buffers (one from the bottom of the heap, two from the top) and aligns
 * them to 64 bytes, fills the two task views at 0x80156BE0 (command lists 0x800586D0 and
 * 0x8006A090, kind 2, the buffers) and the display-list pointers at 0x8015B250, 0x8015B260 and
 * 0x801497C8, resets the scene, the HUD object pool and the particle velocities, starts the voice
 * manager (the graphics start-up), frees two held blocks outside the 0x80156994 case, spawns
 * the effects, resets the player state, sets the option defaults, starts the VI tick and creates
 * the font mutex 0x801461D0 once (byte 0x801147C0).
 *
 * ROM: 0x800EEA7C (820 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_game_late_init(void);

/* game_late_init @ 0x800EEA7C */
void pp_game_late_init(void)
{
    {
        u32 release;
        heap_system_init(50, 10);
        profile_slots_init();
        pp_st_s32(0x8015F738u, 0);
        pp_st_s32(0x80161380u, 0);
        pp_st_s32(0x80161398u, 0);
        pp_st_s32(0x801613A4u, 0);
        pp_st_f32(0x80154188u, 9.0e1f);
        while (!pp_ld_s32(0x80000300u))
            {
            }
        viewport_setup(pp_ld_s32(0x80000300u), vi_mode_index(), pp_ld_s32(0x8002AFC0u), pp_ld_s32(0x8002AFC4u));
        pp_st_u32(0x8002EBB0u, heap_alloc(0, 140832));
        heap_block_use_count_adjust(pp_ld_u32(0x8002EBB0u), 0);
        pp_st_u32(0x80156CECu, heap_alloc_top(0, 140832));
        heap_block_use_count_adjust(pp_ld_u32(0x80156CECu), 0);
        pp_st_u32(0x80157240u, heap_alloc_top(0, 140832));
        heap_block_use_count_adjust(pp_ld_u32(0x80157240u), 0);
        pp_st_u32(0x8002EBB0u, (pp_ld_u32(0x8002EBB0u) + 32) & ~63u);
        pp_st_u32(0x80156CECu, (pp_ld_u32(0x80156CECu) + 32) & ~63u);
        pp_st_u32(0x80157240u, (pp_ld_u32(0x80157240u) + 32) & ~63u);
        pp_st_u32(0x80156BE0u + 1 * 128u + 124 /*TaskView128.buffer*/, pp_ld_u32(0x80157240u));
        pp_st_u32(0x80156BE0u + 0 * 128u + 88 /*TaskView128.commands*/, 0x800586D0u);
        pp_st_u32(0x80156BE0u + 1 * 128u + 88 /*TaskView128.commands*/, 0x8006A090u);
        pp_st_u16(0x80156BE0u + 0 * 128u + 92 /*TaskView128.kind*/, 2);
        pp_st_u16(0x80156BE0u + 1 * 128u + 92 /*TaskView128.kind*/, 2);
        pp_st_u32(0x80156BE0u + 0 * 128u + 124 /*TaskView128.buffer*/, pp_ld_u32(0x80156CECu));
        pp_st_u32(0x8015B250u, 0x800586D0u);
        pp_st_u32(0x8015B260u, 0x800586D0u + 1728 * 1u);
        pp_st_u32(0x801497C8u, 0x800586D0u + 40128 * 1u);
        pp_st_u32(0x801497F4u, pp_ld_u32(0x801497C8u));
        scene_reset();
        hud_obj_pool_init();
        view_records_reset_all();
        voice_manager_start(32, 16, 16, 5, 64, 1.0f, 2.0e2f, 0);
        if (!pp_ld_s8(0x80156994u))
            {
                if ((release = pp_ld_u32(0x8011025Cu)) != 0)
                    {
                        rom_osRecvMesg(0x80152770u, 0, 1);
                        heap_free(release, 0);
                        rom_osSendMesg(0x80152770u, 0, 0);
                        pp_st_u32(0x8011025Cu, 0);
                    }
                if ((release = pp_ld_u32(0x80110260u)) != 0)
                    {
                        rom_osRecvMesg(0x80152770u, 0, 1);
                        heap_free(release, 0);
                        rom_osSendMesg(0x80152770u, 0, 0);
                        pp_st_u32(0x80110260u, 0);
                    }
            }
        input_and_ctrl_configs_reset();
        player_state_set(-1, 0);
        options_defaults_init();
        viTickStart();
        if (!pp_ld_s8(0x801147C0u))
            {
                pp_st_s8(0x801147C0u, 1);
                rom_osCreateMesgQueue(0x801461D0u, 0x801461FCu, 1);
                rom_osSendMesg(0x801461D0u, 0, 0);
            }
        pp_st_s8(0x80149DA0u, -1);
    }
}

PPRet pp_thunk_game_late_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_game_late_init();
    return r;
}
const PPPortInfo pp_info_game_late_init = { "game_late_init", 0x800EEA7Cu, "", 'v', 32, pp_thunk_game_late_init, 'g' };
