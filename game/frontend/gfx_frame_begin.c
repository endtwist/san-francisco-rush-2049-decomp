/*
 * gfx_frame_begin — sets up the command buffers and the display list of a frame.
 *
 * Picks the frame record (0x80156BE0 + 128 * the index byte 0x8015F72D), points the command, matrix and 2D list areas (0x8015B250, 0x8015B260, 0x801497C8) into its buffer, and writes the opening RDP and RSP commands
 * (framebuffer, Z buffer and viewport setup with physical addresses from osVirtualToPhysical), clears the screen, then reads the video mode and sets the VI special features. It starts the 2D list with ui_dl_begin and renders
 * the wheels (split_views_setup_2p_narrow) and world triggers.
 *
 * ROM: 0x800EDDC0 (2076 bytes)
 *
 * Native: the frame's display-list block is a native object (nat_gfx3d.h: frame_dl, the head of 40128 bytes and the command area of 4000 commands), the cursor gfxp a pointer
 * into it, and a command is appended with gfx3d_emit; the frame record is taskrec[frameidx]. The command words that hold an address are the N64 address words the RSP reads
 * (osVirtualToPhysical of the frame buffers, the ROM display lists at 0x8002E528 / 0x8002E4A0). The matrix cursor gfx_frame.mtx_cursor is the address word of the matrix area.
 */

#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_gfx3d.h"
#include "frontend_platform.h"
#include "rom_calls.h"
#undef split_views_setup_2p_narrow
s32 split_views_setup_2p_narrow(s32 players);
void text_style_reset(void);
void pp_ui_dl_begin(void);

void pp_gfx_frame_begin(void);

/* osVirtualToPhysical of a KSEG0 / KSEG1 address (the only kind the display-list words carry here): the low 29 bits */
static u32 physical_address(u32 virtual_address)
{
    if (virtual_address >= 0x80000000u && virtual_address < 0xC0000000u)
        return virtual_address & 0x1FFFFFFFu;
    return 0xFFFFFFFFu;     /* a user or mapped address needs the TLB, which the host does not have: osVirtualToPhysical answers -1 */
}

void pp_gfx_frame_begin(void)
{
    {
        s32 frame;
        u32 color;
        s32 layout;
        FrameDl *block;

        frame = NAT_IDX(frameidx, 2);
        block = &frame_dl[frame];
        gfx_frame.block = block->head;
        gfx_frame.mtx_cursor = taskrec[frame].commands + GFX3D_MTX_OFFSET;
        gfxp = block->cmds;
        gfx3d_emit(3674603520u, 0);
        gfx3d_emit(3724541952u, 0x8002E528u);
        gfx3d_emit(3724541952u, 0x8002E4A0u);
        gfx3d_emit(4261412864u, physical_address(gfx.dl_buffer));
        gfx3d_emit(3875536896u, 0);
        gfx3d_emit(3808430593u, 3145728);
        gfx3d_emit(4279238656u | (u32)((video.width - 1) & 4095), physical_address(gfx.dl_buffer));
        gfx3d_emit(4143972352u, 4294770684u);
        gfx3d_emit(4127195136u | (u32)(((video.width - 1) & 1023) << 14) | (u32)(((video.height - 1) & 1023) << 2), ((0 & 1023) << 14) | ((0 & 1023) << 2));
        gfx3d_emit(3657433087u, 1);
        color = gfx_80124FC8.fill_color_word;
        gfx3d_emit(3875536896u, 0);
        gfx3d_emit(4279238656u | (u32)((video.width - 1) & 4095), physical_address(taskrec[frame].next_framebuffer));
        gfx3d_emit(4143972352u, color);
        gfx3d_emit(4127195136u | (u32)(((video.width - 1) & 1023) << 14) | (u32)(((video.height - 1) & 1023) << 2), ((0 & 1023) << 14) | ((0 & 1023) << 2));
        layout = split_views_setup_2p_narrow(0);
        if (layout == 1)
            {
                gfx3d_emit(3875536896u, 0);
                gfx3d_emit(4143972352u, 65537);
                gfx3d_emit(4127195136u | (u32)(((video.width - 1) & 1023) << 14) | (u32)(((video.height - 1) & 1023) << 2), (u32)(((pp_div_s32(video.width * 3, 4) & 1023) << 14) | ((0 & 1023) << 2)));
                gfx3d_emit(3875536896u, 0);
                gfx3d_emit(4127195136u | (u32)(((video.width - 1) & 1023) << 14) | (u32)((pp_div_s32(video.height, 2) & 1023) << 2), (u32)(((0 & 1023) << 14) | (((pp_div_s32(video.height, 2) - 1) & 1023) << 2)));
                gfx3d_emit(3875536896u, 0);
                gfx3d_emit(4127195136u | ((1 & 1023) << 14) | (u32)(((video.height - 1) & 1023) << 2), ((0 & 1023) << 14) | ((0 & 1023) << 2));
            }
        else
            if (layout == 2)
                {
                    if (nplayers == 3)
                        {
                            gfx3d_emit(3875536896u, 0);
                            gfx3d_emit(4143972352u, 65537);
                            gfx3d_emit(4127195136u | (u32)(((video.width - 1) & 1023) << 14) | (u32)(((video.height - 1) & 1023) << 2), (u32)(((pp_div_s32(video.width, 2) & 1023) << 14) | ((pp_div_s32(video.height, 2) & 1023) << 2)));
                        }
                    gfx3d_emit(3875536896u, 0);
                    gfx3d_emit(4143972352u, 65537);
                    gfx3d_emit(4127195136u | (u32)((pp_div_s32(video.width, 2) & 1023) << 14) | (u32)(((video.height - 1) & 1023) << 2), (u32)((((pp_div_s32(video.width, 2) - 1) & 1023) << 14) | ((0 & 1023) << 2)));
                    gfx3d_emit(3875536896u, 0);
                    gfx3d_emit(4127195136u | (u32)(((video.width - 1) & 1023) << 14) | (u32)((pp_div_s32(video.height, 2) & 1023) << 2), (u32)(((0 & 1023) << 14) | (((pp_div_s32(video.height, 2) - 1) & 1023) << 2)));
                }
        gfx3d_emit(3875536896u, 0);
        switch (unk_8015F738)
            {
                case 0:
                    gfx3d_emit(3808432641u, 8192);
                break;
                case 1:
                    gfx3d_emit(3808432641u, 12288);
                break;
                case 2:
                    gfx3d_emit(3808432641u, 0);
                break;
            }
        switch (unk_80161380)
            {
                case 0:
                    gfx3d_emit(3808434177u, 192);
                break;
                case 1:
                    gfx3d_emit(3808434177u, 64);
                break;
                case 2:
                    gfx3d_emit(3808434177u, 0);
                break;
                case 3:
                    gfx3d_emit(3808434177u, 128);
                break;
            }
        switch (unk_80161398)
            {
                case 0:
                    osViSetSpecialFeatures(128);
                break;
                case 1:
                    osViSetSpecialFeatures(64);
                break;
            }
        if (unk_801613A4)
            osViSetSpecialFeatures(16);
        else
            osViSetSpecialFeatures(32);
        pp_ui_dl_begin();
        text_style_reset();
    }
}


/* ---- the harness: the display-list blocks are outside the serialized state. The pointers into frame_dl (gfx_frame.block, gfxp) map back to the N64 address
 * of the frame's block (taskrec[i].commands + the byte offset), and the commands the call wrote are put into the image copy so the comparison sees them. */
FrameDl frame_dl[2];

static u32 frame_dl_n64(const void *p)
{
    const u8 *b = (const u8 *)p;
    s32 i;

    for (i = 0; i < 2; i++) {
        const u8 *lo = (const u8 *)&frame_dl[i];
        if (b >= lo && b < lo + sizeof frame_dl[i])
            return taskrec[i].commands + (u32)(b - lo);
    }
    return 0xFFFFFFFFu;
}

PPRet pp_thunk_gfx_frame_begin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    s32 i;
    s32 frame = frameidx;
    u32 base = frame >= 0 && frame < 2 ? taskrec[frame].commands + GFX3D_CMD_OFFSET : 0;

    nat_foreign_hook_add(frame_dl_n64);
    memset(frame_dl, 0, sizeof frame_dl);
    pp_gfx_frame_begin();
    for (i = 0; frame >= 0 && frame < 2 && &frame_dl[frame].cmds[i] < gfxp; i++) {
        nat_poke_u32(base + 8u * (u32)i, frame_dl[frame].cmds[i].w0);
        nat_poke_u32(base + 8u * (u32)i + 4u, frame_dl[frame].cmds[i].w1);
    }
    return r;
}
const PPPortInfo pp_info_gfx_frame_begin = { "gfx_frame_begin", 0x800EDDC0u, "", 'v', 32, pp_thunk_gfx_frame_begin, 'g' };
