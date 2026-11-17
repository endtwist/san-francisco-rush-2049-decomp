/* the call wrappers of the callwrap test case (the real ones: game/runtime/rom_calls.h) */
#ifndef ROM_CALLS_H
#define ROM_CALLS_H
#include "pp_rt.h"
#define text_draw(a0, a1, a2) pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai(a0), pp_ai(a1), pp_ai(a2)) /* 0x800B71D4 void(u32, s32, u32) */
#define text_width(a0, a1) ((s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(a0), pp_ai(a1))) /* 0x800B3FA4 s32(u32, s32) */
#define rom_osRecvMesg(a0, a1, a2) ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(a0), pp_ai(a1), pp_ai(a2))) /* 0x80007270 s32(u32, u32, u32) */
#define rom_sinf(a0) pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(a0)) /* 0x80008730 f32(f32) */
#endif
