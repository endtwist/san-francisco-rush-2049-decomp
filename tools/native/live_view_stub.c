/* live_view_stub.c -- the globals harness/nat_live_view.c links against that the core tests (core_tests.sh) have no game unit for: the frame blocks
 * and vertex buffers, and the loader and code-image hooks (no resource is loaded in these tests). */
#include "native/nat.h"
#include "native/nat_gfx3d.h"
#include "native/nat_data_section.h"
#include "native/nat_res.h"
FrameDl frame_dl[2];
VtxRec vtx_buffer[2][GFX3D_VTX_COUNT];
void (*nat_code_image_hook)(const GcResEntry *image, void *places, u32 size);
void (*nat_res_offline_sink)(const void *dst, const void *src, u32 n);
void (*nat_res_bank_hook)(const void *block, u32 n);
u32 (*nat_res_log_addr_of)(const void *p);
void (*nat_res_typed_map_hook)(u32 origin, u32 size, void *host, u32 host_size, u32 elem_n64, u32 elem_host, const char *what);
void (*nat_res_typed_unmap_hook)(const void *host);
