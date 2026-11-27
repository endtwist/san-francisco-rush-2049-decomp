/*
 * dc_vtx_origin.h -- the original's address of the two vertex buffers (vtx_buffer, render_view.c), for the harness: a recorded state names the
 * vertices of a frame by these words, so the harness registers vtx_buffer[i] at them when it imports or composes an image.
 */
#ifndef DC_VTX_ORIGIN_H
#define DC_VTX_ORIGIN_H
#define GFX3D_VTX_BASE 0x80161498u   /* origin: vtx_buffer[0] in the original's .bss; vtx_buffer[1] follows it (GFX3D_VTX_BYTES on) */
#endif
