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
#include "state.h"
#include "rom_calls.h"

void pp_sound_frame_update(void);

void pp_sound_frame_update(void)
{
    PP_FRAME(_fp, 8);
    {
        u32 effect;
        u32 next;
        u32 node;
        s32 i;
        if (LD(snd_manager.running))
            {
                sound_emitters_spatialize();
                sound_emitter_schedule();
                rom_osRecvMesg(0x80142728u, 0, 1);
                ST(snd_priority_tree.root, 0);
                pp_st_s32(0x80143F58u + 4 /*Tree.count*/, 0);
                ST(snd_cmds.stop_count, 0);
                ST(snd_cmds.start_count, 0);
                effect = pp_ld_u32(0x80144020u + 8 /*List.head*/);
                while (effect)
                    {
                        next = pp_ld_u32(effect + 0 * 1u);
                        if (!voice_is_active(pp_ld_s32(effect + 60 * 1u)))
                            {
                                if (pp_ld_s8(effect + 25 * 1u))
                                    snd_node_requeue_state3(effect);
                                else
                                    snd_node_free(effect);
                            }
                        else
                            {
                                pp_st_s32(effect + 28 * 1u, snd_priority_calc(effect));
                                node = LD(snd_priority_tree.nodes) + (u32)pp_ld_s32(0x80143F58u + 4 /*Tree.count*/) * 12u;
                                pp_st_u32(node + 8 /*TreeNode.object*/, effect);
                                tree_insert(0x80143F58u, 0x80143F58u + 8 /*Tree.root*/, node);
                            }
                        effect = next;
                    }
                ST(snd_stats.playing_count, (s32)pp_ld_u32(0x80144020u + 4 /*List.count*/));
                ST(snd_stats.waiting_other_count, 0);
                ST(snd_stats.waiting_state1_count, 0);
                effect = LD(list2);
                while (effect)
                    {
                        next = pp_ld_u32(effect + 0 * 1u);
                        if (!pp_ld_s8(effect + 25 * 1u))
                            {
                                pp_st_f32(effect + 32 * 1u, pp_ld_f32(effect + 32 * 1u) - 1.0f);
                                if (pp_ld_f32(effect + 32 * 1u) < -1.0e1f)
                                    {
                                        snd_node_free(effect);
                                        effect = next;
                                        continue;
                                    }
                            }
                        if (pp_ld_s32(effect + 16 * 1u) == 1)
                            ST(snd_stats.waiting_state1_count, LD(snd_stats.waiting_state1_count) + 1);
                        else
                            ST(snd_stats.waiting_other_count, LD(snd_stats.waiting_other_count) + 1);
                        pp_st_s32(effect + 28 * 1u, snd_priority_calc(effect));
                        node = LD(snd_priority_tree.nodes) + (u32)pp_ld_s32(0x80143F58u + 4 /*Tree.count*/) * 12u;
                        pp_st_u32(node + 8 /*TreeNode.object*/, effect);
                        tree_insert(0x80143F58u, 0x80143F58u + 8 /*Tree.root*/, node);
                        effect = next;
                    }
                pp_st_s32(_fp + 0, 0);
                tree_walk(0x80143F58u, pp_ld_u32(0x80143F58u + 8 /*Tree.root*/), _fp + 0, 0x800951E0u);
                rom_osSendMesg(0x80142728u, 0, 0);
                for (i = 0; i < LD(snd_cmds.stop_count); i++)
                    rom_osSendMesg(0x801427A8u, pp_ld_u32(0x80143CF0u + (u32)i * 4u), 0);
                for (i = 0; i < LD(snd_cmds.start_count); i++)
                    rom_osSendMesg(0x801427A8u, pp_ld_u32(0x80143AE8u + (u32)i * 4u), 0);
            }
        rom_osRecvMesg(0x80142728u, 0, 1);
        voices_update();
        rom_osSendMesg(0x80142728u, 0, 0);
    }
}

PPRet pp_thunk_sound_frame_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_frame_update();
    return r;
}
const PPPortInfo pp_info_sound_frame_update = { "sound_frame_update", 0x80098FB8u, "", 'v', 32, pp_thunk_sound_frame_update, 'o' };
