/*
 * synthVolume — MusyX: starts a volume fade on fader groups.
 *
 * Fades to `volume` over `time` milliseconds (at least 1). `vGroup` selects
 * one group, or a class: 255 all groups of type 0 and 1, 253 type 0, 254
 * type 1, 250 type 2, 251 type 3, 252 types 2 and 3. A single group also
 * records `seqMode` and `seqId` so the sequencer can act when the fade ends;
 * the class forms clear the sequence id.
 *
 * ROM: 0x8001B9F8 (960 bytes)
 */
#include "pp_rt.h"

void pp_synthVolume(u8 volume, u16 time, u8 vGroup, u8 seqMode, u32 seqId);

void pp_synthVolume(u8 volume, u16 time, u8 vGroup, u8 seqMode, u32 seqId)
{
    PP_FRAME(_fp, 8);
    {
        s32 i;
        u8 type;
        if (time == 0)
            {
                ++time;
            }
        pp_st_u32(_fp + 0, time);
        pp_call_v(0x8001E930u, "i", "sndConvertMs", 1, pp_ai(_fp + 0));
        switch ((s32)vGroup)
            {
                case 255:
                    for (i = 0; i < 32; ++i)
                        {
                            if (pp_ld_u8(0x8004F300u + (u32)i * 40u + 20 /*MasterFader.type*/) == 0 || pp_ld_u8(0x8004F300u + (u32)i * 40u + 20 /*MasterFader.type*/) == 1)
                                {
                                    pp_st_u32(0x8004F300u + (u32)i * 40u + 4 /*MasterFader.target*/, (u32)(volume << 16));
                                    pp_st_u32(0x8004F300u + (u32)i * 40u + 12 /*MasterFader.time*/, pp_ld_u32(_fp + 0));
                                    pp_st_s32(0x8004F300u + (u32)i * 40u + 8 /*MasterFader.delta*/, pp_div_s32((s32)(pp_ld_u32(0x8004F300u + (u32)i * 40u + 4 /*MasterFader.target*/) - pp_ld_u32(0x8004F300u + (u32)i * 40u + 0 /*MasterFader.volume*/)), time));
                                    pp_st_u32(0x8004F300u + (u32)i * 40u + 16 /*MasterFader.seqId*/, 4294967295u);
                                }
                        }
                return;
                case 252:
                    for (i = 0; i < 32; ++i)
                        {
                            if (pp_ld_u8(0x8004F300u + (u32)i * 40u + 20 /*MasterFader.type*/) == 2 || pp_ld_u8(0x8004F300u + (u32)i * 40u + 20 /*MasterFader.type*/) == 3)
                                {
                                    pp_st_u32(0x8004F300u + (u32)i * 40u + 4 /*MasterFader.target*/, (u32)(volume << 16));
                                    pp_st_u32(0x8004F300u + (u32)i * 40u + 12 /*MasterFader.time*/, pp_ld_u32(_fp + 0));
                                    pp_st_s32(0x8004F300u + (u32)i * 40u + 8 /*MasterFader.delta*/, pp_div_s32((s32)(pp_ld_u32(0x8004F300u + (u32)i * 40u + 4 /*MasterFader.target*/) - pp_ld_u32(0x8004F300u + (u32)i * 40u + 0 /*MasterFader.volume*/)), time));
                                    pp_st_u32(0x8004F300u + (u32)i * 40u + 16 /*MasterFader.seqId*/, 4294967295u);
                                }
                        }
                return;
                case 250:
                    type = 2;
                goto setup_type;
                case 251:
                    type = 3;
                goto setup_type;
                case 253:
                    type = 0;
                goto setup_type;
                case 254:
                    type = 1;
                goto setup_type;
setup_type:
                for (i = 0; i < 32; ++i)
                    {
                        if (pp_ld_u8(0x8004F300u + (u32)i * 40u + 20 /*MasterFader.type*/) == type)
                            {
                                pp_st_u32(0x8004F300u + (u32)i * 40u + 4 /*MasterFader.target*/, (u32)(volume << 16));
                                pp_st_u32(0x8004F300u + (u32)i * 40u + 12 /*MasterFader.time*/, pp_ld_u32(_fp + 0));
                                pp_st_s32(0x8004F300u + (u32)i * 40u + 8 /*MasterFader.delta*/, pp_div_s32((s32)(pp_ld_u32(0x8004F300u + (u32)i * 40u + 4 /*MasterFader.target*/) - pp_ld_u32(0x8004F300u + (u32)i * 40u + 0 /*MasterFader.volume*/)), time));
                                pp_st_u32(0x8004F300u + (u32)i * 40u + 16 /*MasterFader.seqId*/, 4294967295u);
                            }
                    }
                return;
                default:
                    i = vGroup;
                pp_st_u32(0x8004F300u + (u32)i * 40u + 4 /*MasterFader.target*/, (u32)(volume << 16));
                pp_st_u32(0x8004F300u + (u32)i * 40u + 12 /*MasterFader.time*/, pp_ld_u32(_fp + 0));
                pp_st_s32(0x8004F300u + (u32)i * 40u + 8 /*MasterFader.delta*/, pp_div_s32((s32)(pp_ld_u32(0x8004F300u + (u32)i * 40u + 4 /*MasterFader.target*/) - pp_ld_u32(0x8004F300u + (u32)i * 40u + 0 /*MasterFader.volume*/)), time));
                pp_st_u8(0x8004F300u + (u32)i * 40u + 21 /*MasterFader.seqMode*/, seqMode);
                pp_st_u32(0x8004F300u + (u32)i * 40u + 16 /*MasterFader.seqId*/, seqId);
                return;
            }
    }
}

PPRet pp_thunk_synthVolume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synthVolume((u8)a[0].v.i, (u16)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_synthVolume = { "synthVolume", 0x8001B9F8u, "iiiii", 'v', 32, pp_thunk_synthVolume, 'g' };
