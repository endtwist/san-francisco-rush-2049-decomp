/*
 * seq_modwheel_stream_handle — MusyX sequencer: plays the modulation wheel
 * streams of the current sequence.
 *
 * For each of the 64 tracks with a stream, applies every event that is due.
 * An event is a time delta (1 byte, or 2 with bit 7 set) followed by a
 * signed change (1 or 2 bytes); the bytes 0x80 0x00 end the stream. The
 * change is added to the track's 14-bit wheel value, which is written to
 * controllers 1 (high 7 bits) and 33 (low 7 bits) of the track's channel.
 *
 * ROM: 0x80018448 (492 bytes)
 */
#include "pp_rt.h"

void pp_seq_modwheel_stream_handle(void);

void pp_seq_modwheel_stream_handle(void)
{
    {
        s32 i;
        u8 done;
        u8 first;
        u8 second;
        s16 increment;
        s16 change;
        u32 now;
        u32 deadline;
        s32 width;
        for (i = 0; i < 64; i++)
            {
                done = 0;
                if (pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 20 /*Track.second14*/) != 0)
                    {
                        do
                            {
                                first = pp_ld_u8(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 20 /*Track.second14*/) + 0 * 1u);
                                second = pp_ld_u8(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 20 /*Track.second14*/) + 1 * 1u);
                                if (first == 128 && second == 0)
                                    {
                                        pp_st_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 20 /*Track.second14*/, 0);
                                        done = 1;
                                    }
                                else
                                    {
                                        now = pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 4 /*Track.whole*/) + pp_ld_u32(pp_ld_u32(0x8004BE80u) + 288 /*Context.lookahead120*/);
                                        if (first & 128)
                                            {
                                                increment = (s16)(((first & 127) << 8) | second);
                                                width = 2;
                                            }
                                        else
                                            {
                                                increment = first;
                                                width = 1;
                                            }
                                        deadline = pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 32 /*Track.secondTime20*/) + (u32)increment;
                                        if (now >= deadline)
                                            {
                                                ({ u32 _t1 = pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 20 /*Track.second14*/; pp_st_u32(_t1, pp_ld_u32(_t1) + (u32)width * 1u); });
                                                pp_st_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 32 /*Track.secondTime20*/, deadline);
                                                first = pp_ld_u8(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 20 /*Track.second14*/) + 0 * 1u);
                                                second = pp_ld_u8(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 20 /*Track.second14*/) + 1 * 1u);
                                                if (first & 128)
                                                    {
                                                        change = (s16)(u16)((((u32)first << 8) | second) << 1);
                                                        change = (s16)(change >> 1);
                                                        ({ u32 _t2 = pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 20 /*Track.second14*/; pp_st_u32(_t2, pp_ld_u32(_t2) + 2 * 1u); });
                                                    }
                                                else
                                                    {
                                                        change = (s8)first;
                                                        ({ u32 _t3 = pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 20 /*Track.second14*/; u32 _o = pp_ld_u32(_t3); u32 _n = _o + 1; pp_st_u32(_t3, _n); _n; });
                                                    }
                                                ({ u32 _t4 = pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 26 /*Track.second1A*/; pp_st_u16(_t4, (u16)(pp_ld_u16(_t4) + change)); });
                                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(1), pp_ai(pp_ld_u8(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 36 /*Track.channel24*/)), pp_ai((u8)pp_ld_u32(0x8004BE78u)), pp_ai((u8)(pp_ld_u16(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 26 /*Track.second1A*/) >> 7)));
                                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(33), pp_ai(pp_ld_u8(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 36 /*Track.channel24*/)), pp_ai((u8)pp_ld_u32(0x8004BE78u)), pp_ai((u8)(pp_ld_u16(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 26 /*Track.second1A*/) & 127)));
                                            }
                                        else
                                            {
                                                done = 1;
                                            }
                                    }
                            }
                        while (!done);
                    }
            }
    }
}

PPRet pp_thunk_seq_modwheel_stream_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_modwheel_stream_handle();
    return r;
}
const PPPortInfo pp_info_seq_modwheel_stream_handle = { "seq_modwheel_stream_handle", 0x80018448u, "", 'v', 32, pp_thunk_seq_modwheel_stream_handle, 'g' };
