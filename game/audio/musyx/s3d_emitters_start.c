/*
 * s3d_emitters_start — MusyX 3D sound: starts queued emitters group by
 * group.
 *
 * Each group (12-byte records from 0x8004FDA0) has a queue of waiting
 * emitters sorted loudest first and a pointer into its running list. A
 * waiting emitter starts at once if nothing is running in its group or its
 * volume beats the running one by more than the upper threshold; between the
 * two thresholds it must win 20 times in a row (counter at offset 62) first;
 * at or below the lower threshold it waits. Starting means synthFXStart()
 * with volume 127 and pan 64: on failure the emitter is marked finished
 * (unless flag 2), on success its fade-in starts from 0 (flag 0x100000), its
 * parameters are applied with s3d_fx_params_set() and the group's running
 * pointer moves on.
 *
 * ROM: 0x8001DC08 (472 bytes)
 */
#include "pp_rt.h"

void pp_s3d_emitters_start(void);

void pp_s3d_emitters_start(void)
{
    {
        s32 i;
        u32 group;
        u32 entry;
        u32 state;
        f32 difference;
        f32 upper;
        f32 lower;
        i = 0;
        if (pp_ld_u8(0x8004FF20u) > 0)
            {
                lower = pp_ld_f32(0x8002D908u);
                upper = pp_ld_f32(0x8002D904u);
                group = 0x8004FDA0u;
                do
                    {
                        for (entry = pp_ld_u32(group + 4 /*SpatialGroup.pending*/); entry != 0; entry = pp_ld_u32(entry + 0 /*SpatialEntry.next*/))
                            {
                                if (pp_ld_u32(group + 8 /*SpatialGroup.active*/) != 0)
                                    {
                                        difference = pp_ld_f32(entry + 4 /*SpatialEntry.volume*/) - pp_ld_f32(pp_ld_u32(group + 8 /*SpatialGroup.active*/) + 4 /*SpatialEntry.volume*/);
                                        if (difference <= lower)
                                            continue;
                                        if (difference <= upper)
                                            {
                                                ({ u32 _t1 = pp_ld_u32(entry + 24 /*SpatialEntry.emitter*/) + 62 /*Emitter.counter*/; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; });
                                                if (pp_ld_u16(pp_ld_u32(entry + 24 /*SpatialEntry.emitter*/) + 62 /*Emitter.counter*/) < 20)
                                                    continue;
                                            }
                                        else
                                            pp_st_u16(pp_ld_u32(entry + 24 /*SpatialEntry.emitter*/) + 62 /*Emitter.counter*/, 0);
                                    }
                                state = pp_ld_u32(entry + 24 /*SpatialEntry.emitter*/);
                                pp_st_u32(state + 52 /*Emitter.handle*/, pp_call_i(0x8001B1D0u, "iii", "synthFXStart", 3, pp_ai(pp_ld_u16(state + 60 /*Emitter.identifier*/)), pp_ai(127), pp_ai(64)));
                                if (pp_ld_u32(state + 52 /*Emitter.handle*/) == 4294967295u)
                                    {
                                        if (!(pp_ld_u32(state + 8 /*Emitter.flags*/) & 2))
                                            {
                                                pp_st_u32(state + 8 /*Emitter.flags*/, pp_ld_u32(state + 8 /*Emitter.flags*/) | 262144);
                                                pp_st_u32(state + 8 /*Emitter.flags*/, pp_ld_u32(state + 8 /*Emitter.flags*/) & ~131072u);
                                            }
                                    }
                                else
                                    {
                                        pp_st_f32(state + 64 /*Emitter.fade*/, 0.0f);
                                        pp_st_u32(state + 8 /*Emitter.flags*/, pp_ld_u32(state + 8 /*Emitter.flags*/) | 1048576);
                                        pp_call_v(0x8001CCDCu, "ifffff", "s3d_fx_params_set", 6, pp_ai(state), pp_af(pp_ld_f32(entry + 4 /*SpatialEntry.volume*/)), pp_af(pp_ld_f32(entry + 8 /*SpatialEntry.pan*/)), pp_af(pp_ld_f32(entry + 12 /*SpatialEntry.span*/)), pp_af(pp_ld_f32(entry + 16 /*SpatialEntry.send*/)), pp_af(pp_ld_f32(entry + 20 /*SpatialEntry.pitch*/)));
                                        pp_st_u32(state + 8 /*Emitter.flags*/, pp_ld_u32(state + 8 /*Emitter.flags*/) & ~131072u);
                                        if (pp_ld_u32(group + 8 /*SpatialGroup.active*/) != 0)
                                            pp_st_u32(group + 8 /*SpatialGroup.active*/, pp_ld_u32(pp_ld_u32(group + 8 /*SpatialGroup.active*/) + 0 /*SpatialEntry.next*/));
                                    }
                            }
                        i++;
                        ({ u32 _o = group; group += 12u; _o; });
                    }
                while (i < pp_ld_u8(0x8004FF20u));
            }
    }
}

PPRet pp_thunk_s3d_emitters_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3d_emitters_start();
    return r;
}
const PPPortInfo pp_info_s3d_emitters_start = { "s3d_emitters_start", 0x8001DC08u, "", 'v', 32, pp_thunk_s3d_emitters_start, 'g' };
