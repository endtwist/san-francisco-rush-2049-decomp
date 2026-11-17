/*
 * pak_note_load — reads a note's image from the pak into RAM.
 *
 * node -> object req (port +16, file index +17, image length +64). Does
 * nothing when an image is already loaded (+72). Otherwise allocates
 * length + one dirty byte per 256-byte page (file entry +136), clears the
 * dirty bytes, invalidates the data cache and, under the pak lock, reads
 * `size` bytes (rounded up to 32) from `offset` with osPfsReadWriteFile.
 * Success records at file +134 whether only part of the image was read.
 * An error is mapped with pak_err_map into record +116: code 9 deletes
 * the note; anything else goes through the error callback at 0x80144008
 * and the read is retried while it asks for that. If it gives up and the
 * node is still on the port's list the image is freed again.
 *
 * ROM: 0x800A2990 (852 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_pak_note_load(u32 node, s32 offset, s32 size);

void pp_pak_note_load(u32 node, s32 offset, s32 size)
{
    PP_FRAME(_fp, 16);
    {
        u32 req;
        u32 file;
        u32 ctl;
        u32 cur;
        u32 port;
        u32 index;
        u32 rounded;
        u32 h;
        u32 buf;
        s32 result;
        req = pp_ld_u32(node);
        port = pp_ld_u8(req + 16 * 1u);
        index = pp_ld_u8(req + 17 * 1u);
        if (pp_ld_u32(req + 72 * 1u) != 0)
            {
                return;
            }
        file = 0x80144030u + port * 772 * 1u + index * 40 * 1u;
        h = heap_handle_alloc(0, pp_ld_u16(file + 136 * 1u) + pp_ld_u32(req + 64 * 1u));
        pp_st_u32(req + 72 * 1u, h);
        rom_memset(pp_ld_u32(h) + pp_ld_u32(req + 64 * 1u), 0, pp_ld_u16(file + 136 * 1u));
        rom_osInvalDCache(pp_ld_u32(pp_ld_u32(req + 72 * 1u)), pp_ld_s32(req + 64 * 1u));
        if (pp_ld_s8(0x8011194Cu) == 0)
            {
                pp_st_s8(0x8011194Cu, 1);
                rom_osCreateMesgQueue(0x801497D0u, 0x801527E4u, 1);
                rom_osSendMesg(0x801497D0u, 0, 0);
            }
        rom_osRecvMesg(0x801497D0u, _fp + 0, 1);
        ctl = 0x80144030u + port * 772 * 1u;
        rounded = ((u32)(size + 31) >> 5) << 5;
        for (; ; )
            {
                result = osPfsReadWriteFile(ctl + 12 * 1u, (s32)index, 0, offset, (s32)rounded, pp_ld_u32(pp_ld_u32(req + 72 * 1u)));
                if (result == 0)
                    {
                        rom_osSendMesg(0x801497D0u, 0, 0);
                        pp_st_u8(file + 134 * 1u, (u8)((u32)size != pp_ld_u32(req + 64 * 1u)));
                        return;
                    }
                pp_st_s32(ctl + 116 * 1u, pak_err_map(result));
                if (pp_ld_s32(ctl + 116 * 1u) == 9)
                    {
                        rom_osSendMesg(0x801497D0u, 0, 0);
                        pak_note_delete(node);
                        return;
                    }
                rom_osSendMesg(0x801497D0u, 0, 0);
                pp_st_s8(0x8011EAE8u, (s8)port);
                pp_call_v(pp_ld_u32(0x80144008u), "iiiiiii", "indirect", 7, pp_ai((u32)(s32)port), pp_ai((u32)pp_ld_s32(ctl + 116 * 1u)), pp_ai(0), pp_ai(0), pp_ai(_fp + 8), pp_ai(_fp + 12), pp_ai(0x8008A6A4u));
                pp_st_s8(0x8011EAE8u, -1);
                if (pp_ld_s8(0x8011194Cu) == 0)
                    {
                        pp_st_s8(0x8011194Cu, 1);
                        rom_osCreateMesgQueue(0x801497D0u, 0x801527E4u, 1);
                        rom_osSendMesg(0x801497D0u, 0, 0);
                    }
                rom_osRecvMesg(0x801497D0u, _fp + 4, 1);
                if (pp_ld_s8(_fp + 8) == 0)
                    {
                        break;
                    }
            }
        cur = pp_ld_u32(0x80144D60u + port * 16 * 1u + 8 * 1u);
        while (cur != 0)
            {
                if (node == cur)
                    {
                        buf = pp_ld_u32(req + 72 * 1u);
                        if (buf != 0)
                            {
                                rom_osRecvMesg(0x80152770u, 0, 1);
                                heap_free(buf, 0);
                                rom_osSendMesg(0x80152770u, 0, 0);
                                pp_st_u32(req + 72 * 1u, 0);
                            }
                        break;
                    }
                cur = pp_ld_u32(pp_ld_u32(cur));
            }
        rom_osSendMesg(0x801497D0u, 0, 0);
    }
}

PPRet pp_thunk_pak_note_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_note_load(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_load = { "pak_note_load", 0x800A2990u, "iii", 'v', 32, pp_thunk_pak_note_load, 'g' };
