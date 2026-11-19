/*
 * nat_gfx.h -- a display-list command as native code sees it. Display lists stay a byte command buffer (output to the GPU, not game
 * state): a command is two 32-bit words with the N64 meaning (the high byte of w0 is the opcode), the words numeric values of the
 * big-endian command. An address inside a command is an N64 address word, resolved by the renderer through the address map.
 */
#ifndef NAT_GFX_H
#define NAT_GFX_H
#include "pp_rt.h"
#include "native/types.h"       /* GfxCmd: two words, the command as the N64 reads it */

/* the largest span of commands a harness thunk copies out of the image for one call */
#define NAT_GFX_SPAN 4096

#endif
