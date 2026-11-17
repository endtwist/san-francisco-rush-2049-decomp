/*
 * seq_pitchbend_stream_handle — MusyX sequencer: plays the pitch wheel
 * streams of the current sequence.
 *
 * Same stream format as seq_modwheel_stream_handle(): each due event adds a
 * signed change to the track's 14-bit wheel value, which is written to
 * controllers 128 (high 7 bits) and 129 (low 7 bits) of the track's channel.
 *
 * ROM: 0x8001824C (508 bytes)
 */
#include "pp_rt.h"

void pp_seq_pitchbend_stream_handle(void);

void pp_seq_pitchbend_stream_handle(void)
{
    {
        s32 i;
        u8 done;
        u8 first;
        u8 second;
        u16 increment;
        s16 change;
        u32 now;
        u32 deadline;
        s32 width;
        for (i = 0; i < 64; i++)
            {
                done = 0;
                if (pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 16 /*Track.first10*/) != 0)
                    {
                        do
                            {
                                first = pp_ld_u8(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 16 /*Track.first10*/) + 0 * 1u);
                                second = pp_ld_u8(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 16 /*Track.first10*/) + 1 * 1u);
                                if (first == 128 && second == 0)
                                    {
                                        pp_st_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 16 /*Track.first10*/, 0);
                                        done = 1;
                                    }
                                else
                                    {
                                        now = pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 4 /*Track.whole*/) + pp_ld_u32(pp_ld_u32(0x8004BE80u) + 288 /*Context.lookahead120*/);
                                        if (first & 128)
                                            {
                                                increment = (u16)(((first & 127) << 8) | second);
                                                width = 2;
                                            }
                                        else
                                            {
                                                increment = first;
                                                width = 1;
                                            }
                                        deadline = pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 28 /*Track.firstTime1C*/) + increment;
                                        if (now >= deadline)
                                            {
                                                ({ u32 _t1 = pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 16 /*Track.first10*/; pp_st_u32(_t1, pp_ld_u32(_t1) + (u32)width * 1u); });
                                                pp_st_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 28 /*Track.firstTime1C*/, deadline);
                                                first = pp_ld_u8(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 16 /*Track.first10*/) + 0 * 1u);
                                                second = pp_ld_u8(pp_ld_u32(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 16 /*Track.first10*/) + 1 * 1u);
                                                if (first & 128)
                                                    {
                                                        change = (s16)(((u32)first << 8) | second);
                                                        change = (s16)((u16)change << 1);
                                                        change = (s16)(change >> 1);
                                                        ({ u32 _t2 = pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 16 /*Track.first10*/; pp_st_u32(_t2, pp_ld_u32(_t2) + 2 * 1u); });
                                                    }
                                                else
                                                    {
                                                        change = first;
                                                        change = (s16)((u16)change << 9);
                                                        change = (s16)(change >> 9);
                                                        ({ u32 _t3 = pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 16 /*Track.first10*/; u32 _o = pp_ld_u32(_t3); u32 _n = _o + 1; pp_st_u32(_t3, _n); _n; });
                                                    }
                                                ({ u32 _t4 = pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 24 /*Track.first18*/; pp_st_u16(_t4, (u16)(pp_ld_u16(_t4) + change)); });
                                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(128), pp_ai(pp_ld_u8(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 36 /*Track.channel24*/)), pp_ai((u8)pp_ld_u32(0x8004BE78u)), pp_ai((u8)(pp_ld_u16(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 24 /*Track.first18*/) >> 7)));
                                                pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(129), pp_ai(pp_ld_u8(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 36 /*Track.channel24*/)), pp_ai((u8)pp_ld_u32(0x8004BE78u)), pp_ai((u8)(pp_ld_u16(pp_ld_u32(0x8004BE80u) + 1384 /*Context.tracks*/ + (u32)i * 40u + 24 /*Track.first18*/) & 127)));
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

PPRet pp_thunk_seq_pitchbend_stream_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_pitchbend_stream_handle();
    return r;
}
const PPPortInfo pp_info_seq_pitchbend_stream_handle = { "seq_pitchbend_stream_handle", 0x8001824Cu, "", 'v', 32, pp_thunk_seq_pitchbend_stream_handle, 'g' };
