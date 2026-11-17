/*
 * sound_frame_update — per-frame update of the sound system.
 *
 * Runs on the sound command thread for every retrace message. When the s8 at
 * 0x8011023C is nonzero it calls sound_emitters_spatialize and sound_emitter_schedule,
 * then under the command lock 0x80142728 rebuilds the priority tree 0x80143F58:
 * every sound in the playing list 0x80144020 whose voice is no longer active is
 * released (snd_node_requeue_state3 if its byte +25 is set, snd_node_free
 * otherwise), and the rest are inserted with their snd_priority_calc result
 * stored at +28. The sounds of the waiting list 0x80144C50 are inserted
 * likewise, except that those with +25 clear lose 1.0 from their start time
 * (+32) each frame and are released once it is below -10.0. The tree is then
 * walked in order with snd_voice_rank_apply, and the stop and start commands
 * it queued (arrays 0x80143CF0 and 0x80143AE8) are sent to the queue
 * 0x801427A8. 0x80110278 holds the playing-list count; 0x8011027C and
 * 0x80110280 count the waiting sounds in state 1 and in other states. In every
 * case it finally calls voices_update under the lock.
 *
 * ROM: 0x80098FB8 (756 bytes)
 */
#include "pp_rt.h"

void pp_sound_frame_update(void);

void pp_sound_frame_update(void)
{
    PP_FRAME(_fp, 8);
    {
        u32 effect;
        u32 next;
        u32 node;
        s32 i;
        if (pp_ld_s8(0x8011023Cu))
            {
                pp_call_v(0x80098AE4u, "", "sound_emitters_spatialize", 0);
                pp_call_v(0x800988D8u, "", "sound_emitter_schedule", 0);
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
                pp_st_u32(0x80143F58u + 8 /*Tree.root*/, 0);
                pp_st_s32(0x80143F58u + 4 /*Tree.count*/, 0);
                pp_st_s32(0x80110250u, 0);
                pp_st_s32(0x8011024Cu, 0);
                effect = pp_ld_u32(0x80144020u + 8 /*List.head*/);
                while (effect)
                    {
                        next = pp_ld_u32(effect + 0 * 1u);
                        if (!(s32)pp_call_i(0x800987E8u, "i", "voice_is_active", 1, pp_ai((u32)pp_ld_s32(effect + 60 * 1u))))
                            {
                                if (pp_ld_s8(effect + 25 * 1u))
                                    pp_call_v(0x800959DCu, "i", "snd_node_requeue_state3", 1, pp_ai(effect));
                                else
                                    pp_call_v(0x80095800u, "i", "snd_node_free", 1, pp_ai(effect));
                            }
                        else
                            {
                                pp_st_s32(effect + 28 * 1u, (s32)pp_call_i(0x80098710u, "i", "snd_priority_calc", 1, pp_ai(effect)));
                                node = pp_ld_u32(0x80110248u) + (u32)pp_ld_s32(0x80143F58u + 4 /*Tree.count*/) * 12u;
                                pp_st_u32(node + 8 /*TreeNode.object*/, effect);
                                pp_call_v(0x80098620u, "iii", "tree_insert", 3, pp_ai(0x80143F58u), pp_ai(0x80143F58u + 8 /*Tree.root*/), pp_ai(node));
                            }
                        effect = next;
                    }
                pp_st_s32(0x80110278u, (s32)pp_ld_u32(0x80144020u + 4 /*List.count*/));
                pp_st_s32(0x80110280u, 0);
                pp_st_s32(0x8011027Cu, 0);
                effect = pp_ld_u32(0x80144C58u);
                while (effect)
                    {
                        next = pp_ld_u32(effect + 0 * 1u);
                        if (!pp_ld_s8(effect + 25 * 1u))
                            {
                                pp_st_f32(effect + 32 * 1u, pp_ld_f32(effect + 32 * 1u) - 1.0f);
                                if (pp_ld_f32(effect + 32 * 1u) < -1.0e1f)
                                    {
                                        pp_call_v(0x80095800u, "i", "snd_node_free", 1, pp_ai(effect));
                                        effect = next;
                                        continue;
                                    }
                            }
                        if (pp_ld_s32(effect + 16 * 1u) == 1)
                            pp_st_s32(0x8011027Cu, pp_ld_s32(0x8011027Cu) + 1);
                        else
                            pp_st_s32(0x80110280u, pp_ld_s32(0x80110280u) + 1);
                        pp_st_s32(effect + 28 * 1u, (s32)pp_call_i(0x80098710u, "i", "snd_priority_calc", 1, pp_ai(effect)));
                        node = pp_ld_u32(0x80110248u) + (u32)pp_ld_s32(0x80143F58u + 4 /*Tree.count*/) * 12u;
                        pp_st_u32(node + 8 /*TreeNode.object*/, effect);
                        pp_call_v(0x80098620u, "iii", "tree_insert", 3, pp_ai(0x80143F58u), pp_ai(0x80143F58u + 8 /*Tree.root*/), pp_ai(node));
                        effect = next;
                    }
                pp_st_s32(_fp + 0, 0);
                pp_call_v(0x80098574u, "iiii", "tree_walk", 4, pp_ai(0x80143F58u), pp_ai(pp_ld_u32(0x80143F58u + 8 /*Tree.root*/)), pp_ai(_fp + 0), pp_ai(0x800951E0u));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
                for (i = 0; i < pp_ld_s32(0x80110250u); i++)
                    (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(pp_ld_u32(0x80143CF0u + (u32)i * 4u)), pp_ai(0));
                for (i = 0; i < pp_ld_s32(0x8011024Cu); i++)
                    (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(pp_ld_u32(0x80143AE8u + (u32)i * 4u)), pp_ai(0));
            }
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        pp_call_v(0x80097CA0u, "", "voices_update", 0);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_sound_frame_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_frame_update();
    return r;
}
const PPPortInfo pp_info_sound_frame_update = { "sound_frame_update", 0x80098FB8u, "", 'v', 32, pp_thunk_sound_frame_update, 'o' };
