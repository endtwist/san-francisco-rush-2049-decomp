/*
 * s3dHandle — MusyX 3D sound: per-frame update of every emitter.
 *
 * Clears the start lists, then walks the emitter list (head 0x8004FD50). An
 * emitter flagged finished (0x40000) is shut down. Others get volume,
 * doppler and pan from s3d_emitter_calc(). A starting emitter either goes
 * into its group's start queue (s3d_starting_emitter_add) or starts its
 * sound effect directly with synthFXStart(); a running one is checked with
 * sndFXCheck() and is keyed off when its volume reaches 0 (for emitters that
 * stop when silent) or has its volume, pan, surround pan and doppler pushed
 * to the voice with s3d_fx_params_set() and is added to its group's running
 * list. A fade-in counter is stepped while flag 0x100000 is set. At the end
 * s3d_emitters_start() starts the queued emitters.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001D084 (108 bytes)  s3d_emitter_shutdown
 * ROM: 0x8001D928 (28 bytes)  s3d_start_lists_clear
 * ROM: 0x8001DDE0 (736 bytes)  s3dHandle
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void pp_s3d_emitter_shutdown(u32 state);
static void pp_s3d_start_lists_clear(void);
void pp_s3dHandle(void);

static void pp_s3d_emitter_shutdown(u32 state)
{
    {
        if (pp_ld_u32(state + 0 /*StateNode.next*/) != 0)
            pp_st_u32(pp_ld_u32(state + 0 /*StateNode.next*/) + 4 /*StateNode.previous*/, pp_ld_u32(state + 4 /*StateNode.previous*/));
        if (pp_ld_u32(state + 4 /*StateNode.previous*/) != 0)
            pp_st_u32(pp_ld_u32(state + 4 /*StateNode.previous*/) + 0 /*StateNode.next*/, pp_ld_u32(state + 0 /*StateNode.next*/));
        else
            ST(s3d.emitter_list, pp_ld_u32(state + 0 /*StateNode.next*/));
        pp_st_u32(state + 8 /*StateNode.flags08*/, pp_ld_u32(state + 8 /*StateNode.flags08*/) & 65535);
        if (pp_ld_u32(state + 52 /*StateNode.identifier34*/) != 4294967295u)
            synthSendKeyOff(pp_ld_u32(state + 52 /*StateNode.identifier34*/));
    }
}

static void pp_s3d_start_lists_clear(void)
{
    {
        ST(s3d.group_count, 0);
        ST(s3d.start_queue_count, 0);
        ST(s3d.running_entry_count, 0);
    }
}

void pp_s3dHandle(void)
{
    PP_FRAME(_fp, 24);
    {
        u32 emitter;
        u32 next;
        pp_s3d_start_lists_clear();
        emitter = LD(s3d.emitter_list);
        for (; emitter != 0; emitter = next)
            {
                next = pp_ld_u32(emitter + 0 /*StateNode.next*/);
                if (pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & 262144)
                    {
                        pp_s3d_emitter_shutdown(emitter);
                        continue;
                    }
                if (pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & 131073)
                    {
                        s3d_emitter_calc(emitter, _fp + 0, _fp + 16, _fp + 4, _fp + 8, _fp + 12);
                    }
                if (!(pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & 524288))
                    {
                        if (pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & 131072)
                            {
                                if (pp_ld_f32(_fp + 0) == 0.0f && (pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & 4))
                                    {
                                        pp_st_u32(emitter + 8 /*StateNode.flags08*/, pp_ld_u32(emitter + 8 /*StateNode.flags08*/) | 524288);
                                        pp_st_u32(emitter + 8 /*StateNode.flags08*/, pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & (u32)~131072);
                                        goto found_emitter;
                                    }
                                if (pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & 1)
                                    {
                                        if (s3d_starting_emitter_add(emitter, pp_ld_f32(_fp + 0), pp_ld_f32(_fp + 4), pp_ld_f32(_fp + 8), pp_ld_f32(_fp + 12), pp_ld_f32(_fp + 16)))
                                            {
                                                continue;
                                            }
                                    }
                                else
                                    {
                                        if (pp_st_u32(emitter + 52 /*StateNode.identifier34*/, synthFXStart(pp_ld_u16(emitter + 60 /*StateNode.sound_id*/), 127, 64)) == 4294967295u)
                                            {
                                                if (!(pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & 2))
                                                    {
                                                        pp_st_u32(emitter + 8 /*StateNode.flags08*/, pp_ld_u32(emitter + 8 /*StateNode.flags08*/) | 262144);
                                                        pp_st_u32(emitter + 8 /*StateNode.flags08*/, pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & (u32)~131072);
                                                    }
                                                else
                                                    {
                                                        continue;
                                                    }
                                            }
                                    }
                            }
                        else
                            if (pp_st_u32(emitter + 52 /*StateNode.identifier34*/, sndFXCheck(pp_ld_u32(emitter + 52 /*StateNode.identifier34*/))) == 4294967295u)
                                {
                                    if (pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & 2)
                                        {
                                            pp_st_u32(emitter + 8 /*StateNode.flags08*/, pp_ld_u32(emitter + 8 /*StateNode.flags08*/) | 131072);
                                        }
                                    else
                                        {
                                            pp_st_u32(emitter + 8 /*StateNode.flags08*/, pp_ld_u32(emitter + 8 /*StateNode.flags08*/) | 262144);
                                        }
                                }
found_emitter:
                        if (pp_ld_u32(emitter + 52 /*StateNode.identifier34*/) != 4294967295u)
                            {
                                if (pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & 1)
                                    {
                                        s3d_running_emitter_add(emitter, pp_ld_f32(_fp + 0));
                                    }
                                if (pp_ld_f32(_fp + 0) == 0.0f && (pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & 4))
                                    {
                                        synthSendKeyOff(pp_ld_u32(emitter + 52 /*StateNode.identifier34*/));
                                        pp_st_u32(emitter + 52 /*StateNode.identifier34*/, 4294967295u);
                                        if (pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & 2)
                                            {
                                                pp_st_u32(emitter + 8 /*StateNode.flags08*/, pp_ld_u32(emitter + 8 /*StateNode.flags08*/) | 524288);
                                            }
                                        else
                                            {
                                                pp_st_u32(emitter + 8 /*StateNode.flags08*/, pp_ld_u32(emitter + 8 /*StateNode.flags08*/) | 262144);
                                            }
                                    }
                                else
                                    {
                                        s3d_fx_params_set(emitter, pp_ld_f32(_fp + 0), pp_ld_f32(_fp + 4), pp_ld_f32(_fp + 8), pp_ld_f32(_fp + 12), pp_ld_f32(_fp + 16));
                                    }
                            }
                        if (pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & 1048576)
                            {
                                pp_st_f32(emitter + 64 /*StateNode.fade*/, pp_ld_f32(emitter + 64 /*StateNode.fade*/) + pp_ld_f32(0x8002D90Cu));
                                if (pp_ld_f32(emitter + 64 /*StateNode.fade*/) >= 1.0f)
                                    {
                                        pp_st_u32(emitter + 8 /*StateNode.flags08*/, pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & (u32)~1048576);
                                    }
                            }
                    }
                else
                    if (pp_ld_f32(_fp + 0) != 0.0f)
                        {
                            pp_st_u32(emitter + 8 /*StateNode.flags08*/, pp_ld_u32(emitter + 8 /*StateNode.flags08*/) & (u32)~524288);
                            pp_st_u32(emitter + 8 /*StateNode.flags08*/, pp_ld_u32(emitter + 8 /*StateNode.flags08*/) | 131072);
                        }
            }
        s3d_emitters_start();
    }
}

PPRet pp_thunk_s3dHandle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3dHandle();
    return r;
}
const PPPortInfo pp_info_s3dHandle = { "s3dHandle", 0x8001DDE0u, "", 'v', 32, pp_thunk_s3dHandle, 'g' };
