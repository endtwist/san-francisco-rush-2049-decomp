/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : track_data_decompress
 *   ROM addr : 0x800A1F18   size: 652 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/game_C96/group_boolean.c : track_data_decompress (attempt, whole)
 *   oracle   : UNTESTED 0/0 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

static void pp_func_800A1BB4(s32 channel);
static s32 pp_func_800A1C6C(u32 handle, u32 bytes, u32 offset, u32 address);
static void pp_func_800A1DD4(u32 handle, u32 address, u32 bytes, s32 mark);
s32 pp_track_data_decompress(u32 handle, s32 mode);

static /* func_800A1BB4 @ 0x800A1BB4: mechanically ported by port.py */
void pp_func_800A1BB4(s32 channel)
{
    {
        u32 node;
        u32 next;
        u32 file;
        if ((!pp_ld_s8(((0x80144030u + (u32)(channel) * 772u) + 11 /*C96Channel.modified*/))))
            return;
        (node = (u32)(pp_ld_u32(((0x80144D68u + (u32)(channel) * 16u) + 0 /*C96List.head*/))));
        while (node)
            {
                (file = (u32)(pp_ld_u32((node + 0 /*C96Handle.file*/))));
                (next = (u32)(pp_ld_u32((file + 0 /*C96File.next*/))));
                if ((pp_ld_u32((file + 72 /*C96File.data*/)) && ((s32)(pp_ld_s8(((((0x80144030u + (u32)(channel) * 772u) + 132 /*C96Channel.slots*/) + (u32)(pp_ld_u8((file + 17 /*C96File.slot*/))) * 40u) + 1 /*C96Slot.modified*/))))))
                    break;
                (node = (u32)(next));
            }
        if ((!node))
            pp_st_s8(((0x80144030u + (u32)(channel) * 772u) + 11 /*C96Channel.modified*/), ((s8)(0)));
    }
}

static /* func_800A1C6C @ 0x800A1C6C: mechanically ported by port.py */
s32 pp_func_800A1C6C(u32 handle, u32 bytes, u32 offset, u32 address)
{
    {
        u32 file = (u32)(pp_ld_u32((handle + 0 /*C96Handle.file*/)));
        u32 map;
        u32 scan;
        u32 i;
        u32 j;
        s32 complete = (s32)(0);
        if ((!pp_ld_u32((file + 72 /*C96File.data*/))))
            return 0;
        pp_st_s32(bytes, 0);
        (map = (u32)(((u32)(pp_ld_u32(pp_ld_u32((file + 72 /*C96File.data*/)))) + (u32)(pp_ld_u32((file + 64 /*C96File.data_size*/))) * 1u)));
        (scan = (u32)(map));
        for ((i = (u32)(((u32)(0)))); (i < ((u32)(pp_ld_u16(((((0x80144030u + (u32)(pp_ld_u8((file + 16 /*C96File.channel*/))) * 772u) + 132 /*C96Channel.slots*/) + (u32)(pp_ld_u8((file + 17 /*C96File.slot*/))) * 40u) + 4 /*C96Slot.map_bytes*/))))); ((i++), (scan++)))
            {
                if ((((s32)(pp_ld_u8(scan))) == 0))
                    continue;
                for ((j = (u32)(((u32)(0)))); (j < ((u32)(8))); (j++))
                    {
                        if ((((s32)(pp_ld_u8(scan))) & ((1 << j))))
                            {
                                if ((pp_ld_s32(bytes) == 0))
                                    {
                                        pp_st_s32(offset, ((s32)(((((i * ((u32)(8))) + j)) * ((u32)(32))))));
                                        pp_st_u32(address, ((u32)(pp_ld_u32(pp_ld_u32((file + 72 /*C96File.data*/)))) + (u32)(pp_ld_s32(offset)) * 1u));
                                        pp_st_s32(bytes, 1);
                                    }
                                else
                                    ({ u32 _t1 = bytes; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; });
                            }
                        else
                            if (pp_ld_s32(bytes))
                                {
                                    (complete = (s32)(1));
                                    break;
                                }
                    }
                if (complete)
                    break;
            }
        ({ u32 _t2 = bytes; pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) * (s32)(32))); });
        return (((pp_ld_s32(bytes) == 0)) ^ 1);
    }
}

static /* func_800A1DD4 @ 0x800A1DD4: mechanically ported by port.py */
void pp_func_800A1DD4(u32 handle, u32 address, u32 bytes, s32 mark)
{
    {
        u32 file = (u32)(pp_ld_u32((handle + 0 /*C96Handle.file*/)));
        u32 base = (u32)(pp_ld_u32(pp_ld_u32((file + 72 /*C96File.data*/))));
        u32 map;
        u32 first;
        u32 last;
        if (((address >= base) && (address < ((u32)(base) + (u32)(pp_ld_u32((file + 64 /*C96File.data_size*/))) * 1u))))
            (map = (u32)(((u32)(base) + (u32)(pp_ld_u32((file + 64 /*C96File.data_size*/))) * 1u)));
        else
            (map = (u32)(((u32)(base) + (u32)(pp_ld_u32((file + 64 /*C96File.data_size*/))) * 1u)));
        (first = (u32)((((u32)((((s32)((u32)(address) - (u32)(base)) / 1)))) >> 5)));
        (last = (u32)((((u32)(((((s32)((u32)(((u32)(address) + (u32)(bytes) * 1u)) - (u32)(base)) / 1) - 1)))) >> 5)));
        for (; (first <= last); (first++))
            {
                if (mark)
                    ({ u32 _t1 = (map + (u32)((first >> 3)) * 1u); pp_st_u8(_t1, (u8)((s32)pp_ld_u8(_t1) | (s32)((1 << ((first & ((u32)(7)))))))); });
                else
                    ({ u32 _t2 = (map + (u32)((first >> 3)) * 1u); pp_st_u8(_t2, (u8)((s32)pp_ld_u8(_t2) & (s32)((~((1 << ((first & ((u32)(7)))))))))); });
            }
    }
}

/* track_data_decompress @ 0x800A1F18: mechanically ported by port.py */
s32 pp_track_data_decompress(u32 handle, s32 mode)
{
    PP_FRAME(_fp, 24);
    {
        u32 file;
        u32 channel;
        u32 slot;
        s32 index;
        s32 result;
        if ((!handle))
            return 1;
        (file = (u32)(pp_ld_u32((handle + 0 /*C96Handle.file*/))));
        (index = (s32)(((s32)(pp_ld_u8((file + 16 /*C96File.channel*/))))));
        (channel = (u32)((0x80144030u + (u32)(index) * 772u)));
        (slot = (u32)(((channel + 132 /*C96Channel.slots*/) + (u32)(pp_ld_u8((file + 17 /*C96File.slot*/))) * 40u)));
        if ((!pp_ld_s8((slot + 1 /*C96Slot.modified*/))))
            return 1;
        pp_call_v(0x80007CA0u, "ii", "osWritebackDCache", 2, pp_ai((u32)(((u32)(pp_ld_u32(pp_ld_u32((file + 72 /*C96File.data*/))))))), pp_ai((u32)(((s32)(pp_ld_u32((file + 64 /*C96File.data_size*/)))))));
        if (pp_func_800A1C6C(handle, (_fp + 0), (_fp + 4), (_fp + 8)))
            {
                do
                    {
                        pp_call_v(0x80007CA0u, "ii", "osWritebackDCache", 2, pp_ai((u32)(((u32)(pp_ld_u32((_fp + 8)))))), pp_ai((u32)(pp_ld_s32((_fp + 0)))));
write_retry:
                        (result = (s32)(((s32)pp_call_i(0x8000AEC4u, "iiiiii", "osPfsGetFileSize", 6, pp_ai((u32)((channel + 12 /*C96Channel.pfs*/))), pp_ai((u32)(((s32)(pp_ld_u8((file + 17 /*C96File.slot*/)))))), pp_ai((u32)(((u8)(1)))), pp_ai((u32)(pp_ld_s32((_fp + 4)))), pp_ai((u32)(pp_ld_s32((_fp + 0)))), pp_ai((u32)(pp_ld_u32((_fp + 8))))))));
                        if (result)
                            {
                                pp_st_s32((channel + 116 /*C96Channel.error*/), ((s32)pp_call_i(0x800A1E94u, "i", "func_800A1E94", 1, pp_ai((u32)(result)))));
                                if ((!mode))
                                    {
                                        if ((((s32)(pp_ld_s8((channel + 6 /*C96Channel.flag6*/)))) || ((((s32)(pp_ld_s8((channel + 1 /*C96Channel.state*/)))) && (!pp_ld_s8((channel + 9 /*C96Channel.flag9*/)))))))
                                            pp_st_s32((channel + 116 /*C96Channel.error*/), 3);
                                        else
                                            if ((!pp_ld_s8((channel + 1 /*C96Channel.state*/))))
                                                pp_st_s32((channel + 116 /*C96Channel.error*/), 2);
                                        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                                        pp_st_s8(0x8011EAE8u, ((s8)(index)));
                                        pp_call_v((u32)(pp_ld_u32(0x80144008u)), "iiiiiii", "indirect", 7, pp_ai((u32)(index)), pp_ai((u32)(pp_ld_s32((channel + 116 /*C96Channel.error*/)))), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 16))), pp_ai((u32)(0)));
                                        pp_st_s8(0x8011EAE8u, ((s8)((-1))));
                                        if ((!pp_ld_s8(0x8011194Cu)))
                                            {
                                                pp_st_s8(0x8011194Cu, ((s8)(1)));
                                                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0x801527E4u)), pp_ai((u32)(1)));
                                                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                                            }
                                        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)((_fp + 20))), pp_ai((u32)(1))));
                                        if (pp_ld_s8((_fp + 12)))
                                            goto write_retry;
                                    }
                                if ((!mode))
                                    {
                                        pp_st_s8((slot + 1 /*C96Slot.modified*/), ((s8)(0)));
                                        pp_func_800A1BB4(index);
                                    }
                                return 0;
                            }
                        pp_func_800A1DD4(handle, pp_ld_u32((_fp + 8)), ((u32)(pp_ld_s32((_fp + 0)))), 0);
                    }
                while (pp_func_800A1C6C(handle, (_fp + 0), (_fp + 4), (_fp + 8)));
            }
        pp_st_s8((slot + 1 /*C96Slot.modified*/), ((s8)(0)));
        pp_func_800A1BB4(index);
        return 1;
    }
}

PPRet pp_thunk_track_data_decompress(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_track_data_decompress((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_track_data_decompress = { "track_data_decompress", 0x800A1F18u, "ii", 'i', 32, pp_thunk_track_data_decompress, 'g' };
