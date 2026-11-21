/*
 * nat_gbi.h -- the display-list commands of the graphics microcode (F3DEX2 and the RDP) as native code writes them.
 *
 * A command is a GfxCmd (two words, nat_gfx.h); the high byte of w0 is the opcode. The opcodes below are the ones the 3D draw
 * code emits; gfx_emit appends one command at a cursor and advances it. An address inside a command is an N64 address word the
 * renderer resolves (nat_map_n64 of the object). The command buffer is output to the RSP, not game state.
 */
#ifndef NAT_GBI_H
#define NAT_GBI_H
#include "native/nat_gfx.h"

#define G_VTX 0x01u
#define G_CULLDL 0x03u
#define G_TRI1 0x05u
#define G_TRI2 0x06u
#define G_TEXTURE 0xD7u
#define G_POPMTX 0xD8u
#define G_GEOMETRYMODE 0xD9u
#define G_MTX 0xDAu
#define G_MOVEWORD 0xDBu
#define G_MOVEMEM 0xDCu
#define G_DL 0xDEu
#define G_ENDDL 0xDFu
#define G_SETOTHERMODE_L 0xE2u
#define G_SETOTHERMODE_H 0xE3u
#define G_RDPLOADSYNC 0xE6u
#define G_RDPPIPESYNC 0xE7u
#define G_RDPTILESYNC 0xE8u
#define G_SETSCISSOR 0xEDu
#define G_SETPRIMDEPTH 0xEEu
#define G_LOADTLUT 0xF0u
#define G_SETTILESIZE 0xF2u
#define G_LOADBLOCK 0xF3u
#define G_LOADTILE 0xF4u
#define G_SETTILE 0xF5u
#define G_FILLRECT 0xF6u
#define G_SETFILLCOLOR 0xF7u
#define G_SETFOGCOLOR 0xF8u
#define G_SETPRIMCOLOR 0xFAu
#define G_SETENVCOLOR 0xFBu
#define G_SETCOMBINE 0xFCu
#define G_SETTIMG 0xFDu
#define G_SETCIMG 0xFFu

/* append one command at the cursor */
static inline void gfx_emit(GfxCmd **cursor, u32 w0, u32 w1)
{
    GfxCmd *g = *cursor;

    g->w0 = w0;
    g->w1 = w1;
    *cursor = g + 1;
}

#endif
