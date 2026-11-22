/*
 * nat_vsprintf.h -- the native formatter of the C library's vsprintf (game/runtime/shims/gen/vsprintf.c).
 *
 * `bytes` holds the argument area as the N64 stack has it (big-endian words), `pos` the byte offset of the next argument (it starts at the
 * offset of the area's first word within an 8-byte block, so doubles align as on the N64). pp_vsprintf formats `fmt` into `output` and
 * returns the length; a "%s" argument word is the N64 address of the string.
 */
#ifndef NAT_VSPRINTF_H
#define NAT_VSPRINTF_H
#include "pp_rt.h"

typedef struct NatVa {
    const u8 *bytes;
    u32 size;
    u32 pos;
} NatVa;

s32 pp_vsprintf(u8 *output, const u8 *fmt, NatVa *va);
#endif
