/*
 * audio_options_exit — tears down the race-setup page.
 *
 * Sends sound command 1 and, when the page is open (byte 0x8011062C), frees the scene node of each of its records (0x801102B4..0x801105B4, 64 bytes each), clears the sound handles and the box (0x80110648) outside the
 * front-end states, clears the open flag and removes the page's blit (RemoveBlit) and ambient sounds.
 *
 * ROM: 0x800D6698 (296 bytes)
 */
#include "pp_rt.h"

void pp_audio_options_exit(void);

void pp_audio_options_exit(void)
{
    {
        u32 temp_v0;
        u32 var_s0;
        s32 temp_v0_2;
        s32 new_var;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        temp_v0 = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
        pp_st_s8(temp_v0 + 2 * 1u, 1);
        temp_v0_2 = 0;
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(temp_v0), pp_ai(0));
        if (pp_ld_s8(0x8011062Cu) != temp_v0_2)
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
                                pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)(s16)temp_v0_2), pp_ai((u32)new_var), pp_ai(0));
                                pp_st_s32(var_s0 + 4 * 1u, -1);
                            }
                        var_s0 = var_s0 + 16 * 4u;
                    }
                while (var_s0 != 0x801105B4u);
                pp_st_s32(0x801105B4u, new_var);
                temp_v0_2++;
                temp_v0_2--;
                if (!(pp_ld_s32(0x801174B4u) & 2080636926))
                    {
                        pp_call_v(0x800B45BCu, "i", "ui_boxes_release_all", 1, pp_ai((u32)new_var));
                        pp_st_s32(0x80110648u, new_var);
                    }
                pp_st_s8(0x8011062Cu, (s8)(pp_ld_s8(0x8011062Cu) + new_var));
                if (pp_ld_s32(0x80110630u) != new_var)
                    {
                        pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai((u32)pp_ld_s32(0x80110630u)));
                        pp_st_s32(0x80110630u, 0);
                    }
                pp_call_v(0x800B557Cu, "", "view_frame_quads_free", 0);
                pp_st_s8(0x80110634u, (s8)new_var);
                pp_st_s8(0x8011062Cu, 0);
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
