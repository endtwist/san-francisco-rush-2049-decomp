/* gamecore/wave2/musyx/overrides/__osContRamWrite.c — HAND decompilation (wave 2, batch musyx).
 *   function : __osContRamWrite   ROM addr 0x8000F680   size 592
 *   why      : the draft (src/libultra/os_pfs_rw.c) calls an unresolvable
 *              __osPfsAddressChecksum, drops the early-out on low addresses and
 *              decodes the status byte wrongly; the work/ attempt is an empty stub.
 *              Written from the disassembly (libultra 2.0 shape: writes the request
 *              in place in __osPfsPifRam, CRC of the caller's buffer computed after
 *              the DMA is started, retry while CONTRFAIL).
 *   globals  : 0x80037AE0 u8  __osContLastCmd
 *              0x8002C4C0 s32 __osPfsLastChannel
 *              0x80037F60     __osPfsPifRam (pifstatus word at +0x3C)
 *   callees  : 0x8000E5B0 __osSiGetAccess, 0x8000F9F0 __osContAddressCrc,
 *              0x8000D2B0 bcopy, 0x8000E4B0 __osSiRawStartDma, 0x8000FAC0 __osContDataCrc,
 *              0x80007270 osRecvMesg, 0x8000E620 __osPfsGetStatus, 0x8000E5F4 __osSiRelAccess
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
s32 pp___osContRamWrite(u32 mq, s32 channel, u16 address, u32 buffer, s32 force)
{
    s32 ret;
    s32 retry = 2;
    u32 ptr;
    u32 i;
    u32 crc;

    if (force != 1 && address < 7 && address != 0)
        return 0;
    pp_call_v(0x8000E5B0u, "", "__osSiGetAccess", 0);
    do {
        ptr = 0x80037F60u;
        if (pp_ld_u8(0x80037AE0u) != 3 || pp_ld_s32(0x8002C4C0u) != channel) {
            pp_st_u8(0x80037AE0u, 3);
            pp_st_s32(0x8002C4C0u, channel);
            for (i = 0; (s32)i < channel; i++)
                pp_st_u8(ptr++, 0);
            pp_st_s32(0x80037F60u + 0x3C, 1);
            pp_st_u8(ptr + 0, 0xFF);
            pp_st_u8(ptr + 1, 0x23);
            pp_st_u8(ptr + 2, 1);
            pp_st_u8(ptr + 3, 3);
            pp_st_u8(ptr + 0x26, 0xFF);
            pp_st_u8(ptr + 0x27, 0xFE);
        } else {
            ptr = 0x80037F60u + (u32)channel;
        }
        pp_st_u8(ptr + 4, (u8)((s32)address >> 3));
        {
            u32 ac = pp_call_i(0x8000F9F0u, "i", "__osContAddressCrc", 1, pp_ai(address));
            pp_st_u8(ptr + 5, (u8)(ac | ((u32)address << 5)));
        }
        pp_call_v(0x8000D2B0u, "iii", "bcopy", 3, pp_ai(buffer), pp_ai(ptr + 6), pp_ai(0x20));
        pp_call_i(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, pp_ai(1), pp_ai(0x80037F60u));
        crc = pp_call_i(0x8000FAC0u, "i", "__osContDataCrc", 1, pp_ai(buffer)) & 0xFF;
        pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(mq), pp_ai(0), pp_ai(1));
        pp_call_i(0x8000E4B0u, "ii", "__osSiRawStartDma", 2, pp_ai(0), pp_ai(0x80037F60u));
        pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(mq), pp_ai(0), pp_ai(1));
        ret = (s32)(pp_ld_u8(ptr + 2) & 0xC0) >> 4;
        if (ret == 0) {
            if (pp_ld_u8(ptr + 0x26) != crc) {
                ret = (s32)pp_call_i(0x8000E620u, "ii", "__osPfsGetStatus", 2, pp_ai(mq), pp_ai(channel));
                if (ret != 0)
                    break;
                ret = 4;
            }
        } else {
            ret = 1;
        }
    } while (ret == 4 && retry-- >= 0);
    pp_call_v(0x8000E5F4u, "", "__osSiRelAccess", 0);
    return ret;
}

PPRet pp_thunk___osContRamWrite(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp___osContRamWrite(a[0].v.i, (s32)a[1].v.i, (u16)a[2].v.i, a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info___osContRamWrite = { "__osContRamWrite", 0x8000F680u, "iiiii", 'i', 32, pp_thunk___osContRamWrite, 'o' };
