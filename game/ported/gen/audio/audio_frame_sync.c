/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_frame_sync
 *   ROM addr : 0x80097798   size: 520 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/audio_frame_sync/group.c — CONTEXT definition of group src/blob/groups/audio_frame_sync/group.json, NOT byte-matched
 *              (tools/port/data/context_ports.txt; ROM equivalence = oracle evidence only)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_frame_sync.c (see docs/058). */
#include "pp_rt.h"

s32 pp_audio_frame_sync(s32 kind, s32 skip, s32 async, s32 flag, u32 buf);
static s32 pp_func_80097694(s32 arg0, s8 arg1);
static void pp_func_800972C4(s32 arg0);

/* audio_frame_sync @ 0x80097798: mechanically ported by port.py */
s32 pp_audio_frame_sync(s32 kind, s32 skip, s32 async, s32 flag, u32 buf)
{
    PP_FRAME(_fp, 8);
    {
        u32 r;
        s32 i;
        s32 slot;
        s32 res;
        if (((skip == 0) && (((res = (s32)(pp_func_80097694(kind, ((s8)(flag)))))) >= 0)))
            {
                (slot = (s32)(res));
                if ((((s32)(pp_ld_s8(((0x80156D38u + (u32)(slot) * 20u) + 3 /*ResSlot.f3*/)))) != 0))
                    {
                        pp_call_v(0x800965BCu, "i", "entity_render_mode", 1, pp_ai((u32)(slot)));
                    }
                return slot;
            }
        (r = (u32)(0x80156D38u));
        for ((i = (s32)(0)); (i != 64); ((i++), ({ u32 _o = r; r += 20u; _o; })))
            {
                if ((pp_ld_u32((r + 12 /*ResSlot.p0C*/)) == ((u32)(0))))
                    {
                        pp_st_s8((r + 0 /*ResSlot.f0*/), ((s8)(0)));
                        pp_st_s8((r + 1 /*ResSlot.loaded*/), ((s8)(0)));
                        pp_st_s8((r + 2 /*ResSlot.f2*/), ((s8)(0)));
                        pp_st_s8((r + 4 /*ResSlot.f4*/), ((s8)(0)));
                        pp_st_u8((r + 6 /*ResSlot.type*/), ((u8)(kind)));
                        pp_st_s8((r + 5 /*ResSlot.f5*/), ((s8)(flag)));
                        if ((flag != 0))
                            {
                                pp_st_u32((r + 12 /*ResSlot.p0C*/), ((u32)(((s32)pp_call_i(0x800974ECu, "ii", "audio_task_complete", 2, pp_ai((u32)(buf)), pp_ai((u32)((((pp_ld_s32((0x8002E580u + (u32)(kind) * 4u)) + 31)) & (~31)))))))));
                            }
                        else
                            {
                                pp_st_u32((r + 12 /*ResSlot.p0C*/), ((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(((s32)(buf)))), pp_ai((u32)((((pp_ld_s32((0x8002E580u + (u32)(kind) * 4u)) + 31)) & (~31))))))));
                            }
                        pp_st_s32(((u32)((((u32)(((u32)(r))) + (u32)(8) * 1u)))), ((s32)pp_call_i(0x8009731Cu, "i", "audio_buffer_sync", 1, pp_ai((u32)(((u32)(pp_ld_u32((r + 12 /*ResSlot.p0C*/)))))))));
                        pp_func_800972C4(i);
                        (slot = (s32)(i));
                        goto done;
                    }
            }
        (slot = (s32)(res));
done:
        if ((async != 0))
            {
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80035440u)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(1))));
                pp_st_s32(0x801569ACu, slot);
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80156BB0u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(1))));
            }
        else
            {
                pp_call_v(0x80097164u, "i", "func_80097164", 1, pp_ai((u32)(slot)));
            }
        return slot;
    }
}

PPRet pp_thunk_audio_frame_sync(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_audio_frame_sync((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (u32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_audio_frame_sync = { "audio_frame_sync", 0x80097798u, "iiiii", 'i', 32, pp_thunk_audio_frame_sync, 'g' };

static /* func_80097694 @ 0x80097694: mechanically ported by port.py */
s32 pp_func_80097694(s32 arg0, s8 arg1)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < 64); (i++))
            {
                if (((((pp_ld_u32(((0x80156D38u + (u32)(i) * 20u) + 12 /*ResSlot.p0C*/)) != ((u32)(0)))) && ((arg0 == ((s32)(pp_ld_u8(((0x80156D38u + (u32)(i) * 20u) + 6 /*ResSlot.type*/))))))) && ((((((s32)(arg1)) < 0)) || ((((s32)(arg1)) == ((s32)(pp_ld_s8(((0x80156D38u + (u32)(i) * 20u) + 5 /*ResSlot.f5*/))))))))))
                    {
                        return i;
                    }
            }
        return (-1);
    }
}

static /* func_800972C4 @ 0x800972C4: mechanically ported by port.py */
void pp_func_800972C4(s32 arg0)
{
    {
        if ((((s32)((pp_st_s8(((0x80156D38u + (u32)(arg0) * 20u) + 3 /*ResSlot.f3*/), pp_ld_s8((0x801234ACu + (u32)(pp_ld_u8(((0x80156D38u + (u32)(arg0) * 20u) + 6 /*ResSlot.type*/))) * 1u)))))) != 0))
            {
                if ((!((arg0 < ((s32)(pp_ld_u8(0x80140BDCu)))))))
                    {
                        pp_st_u8(0x80140BDCu, ((u8)((arg0 + 1))));
                    }
            }
    }
}
