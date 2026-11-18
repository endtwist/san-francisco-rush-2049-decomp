/*
 * audio_options_exit — tears down the race-setup page.
 *
 * Sends sound command 1 and, when the page is open (byte 0x8011062C), frees the scene node of each of its records (0x801102B4..0x801105B4, 64 bytes each), clears the sound handles and the box (0x80110648) outside the
 * front-end states, clears the open flag and removes the page's blit (RemoveBlit) and ambient sounds.
 *
 * ROM: 0x800D6698 (296 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_audio_options_exit(void);

void pp_audio_options_exit(void)
{
    {
        u32 temp_v0;
        u32 var_s0;
        s32 temp_v0_2;
        s32 new_var;
        rom_osRecvMesg(0x80142728u, 0, 1);
        temp_v0 = snd_cmd_alloc();
        pp_st_s8(temp_v0 + 2 * 1u, 1);
        temp_v0_2 = 0;
        rom_osSendMesg(0x80142728u, 0, 0);
        rom_osSendMesg(0x801427A8u, temp_v0, 0);
        if (LD(audio_options.open) != temp_v0_2)
            {
                var_s0 = 0x801102B4u;
                /* fixed: the near-miss source called snd_cmd_alloc (message-slot allocator) a second time here;
                 * the ROM does not (0x800D66FC..0x800D6718: straight into the record loop) */
                new_var = 0;
                do
                    {
                        temp_v0_2 = pp_ld_s32(var_s0 + 4 * 1u);
                        if (temp_v0_2 != -1)
                            {
                                scene_node_free((s16)temp_v0_2, new_var, 0);
                                pp_st_s32(var_s0 + 4 * 1u, -1);
                            }
                        var_s0 = var_s0 + 16 * 4u;
                    }
                while (var_s0 != 0x801105B4u);
                ST(audio_options.rows_built, new_var);
                temp_v0_2++;
                temp_v0_2--;
                if (!(pp_ld_s32(0x801174B4u) & 2080636926))
                    {
                        ui_boxes_release_all(new_var);
                        ST(audio_options.title_box, new_var);
                    }
                ST(audio_options.open, (s8)(LD(audio_options.open) + new_var));
                if (LD(audio_options.blit) != new_var)
                    {
                        RemoveBlit(LD(audio_options.blit));
                        ST(audio_options.blit, 0);
                    }
                view_frame_quads_free();
                ST(audio_options.boxes_created, (s8)new_var);
                ST(audio_options.open, 0);
            }
    }
}

PPRet pp_thunk_audio_options_exit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_exit();
    return r;
}
const PPPortInfo pp_info_audio_options_exit = { "audio_options_exit", 0x800D6698u, "", 'v', 32, pp_thunk_audio_options_exit, 'o' };
