/* tools/native/live_view_stub.c -- what tools/native/harness/nat_live_view.c needs from the game when a standalone test links it without the game's code
 * (core_tests.sh): the frame and vertex blocks it registers (game/frontend/gfx_frame_begin.c, render) and the resource and code-image hooks it sets
 * (game/native/nat_res_fill.c, nat_data_section.c), all unset. */
#include "native/types.h"
#include "native/nat_res.h"
#include "native/nat_gfx3d.h"
#include "native/nat_data_section.h"

FrameDl frame_dl[2];
VtxRec vtx_buffer[2][GFX3D_VTX_COUNT];
void (*nat_res_offline_sink)(const void *dst, const void *src, u32 n);
void (*nat_res_bank_hook)(const void *block, u32 n);
u32 (*nat_res_log_addr_of)(const void *p);
void (*nat_code_image_hook)(const GcResEntry *image, void *places, u32 size);
