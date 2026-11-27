/*
 * pp_NewMultiBlit -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The descriptors are a table of the model (a global block) or a table of the caller's frame (a local the original built on its stack): a table of the frame
 * is decoded from the words of the case into host records (N64 layout: texture name word, eight halfwords, depth, alpha, animation function, id). The
 * texture name of every descriptor is the address of a string of the ROM data, so the entry puts a byte view of that address in the record
 * (nat_bytes_view; the export maps it back to the address), as the entry of NewBlit does. NewMultiBlit runs NewBlit, whose lookup searches the texture
 * banks: they are prepared like the ones of InitBlit.
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "dc_tex_banks.h"
#include "hud/blit_native.h"
#include "../../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

static PPRet dc_thunk_pp_NewMultiBlit(const PPArg *a)
{
    PPRet r;
    s16 n = (s16)a[3].v.i;
    u32 table = a[2].v.i;
    BlitDescriptor *d = NULL;
    s32 i;

    memset(&r, 0, sizeof r);
    dc_begin();
    dc_texture_banks_prepare();
    if (n > 0 && table != 0) {
        if ((table & 0x1FFFFFFFu) >= GC_RDRAM_SIZE) {
            d = (BlitDescriptor *)calloc((size_t)n, sizeof *d);
            for (i = 0; i < n; i++) {
                u32 e = table + (u32)i * 36u;
                u32 name = nt_rd32(e);

                d[i].texname = name == 0 ? NULL : name == 0xFFFFFFFFu ? (u8 *)NAT_PTR_NONE : (u8 *)nat_bytes_view(name, 48);
                d[i].dulx = (s16)nt_rd16(e + 4);
                d[i].duly = (s16)nt_rd16(e + 6);
                d[i].width = (s16)nt_rd16(e + 8);
                d[i].height = (s16)nt_rd16(e + 10);
                d[i].top = (s16)nt_rd16(e + 12);
                d[i].bot = (s16)nt_rd16(e + 14);
                d[i].left = (s16)nt_rd16(e + 16);
                d[i].right = (s16)nt_rd16(e + 18);
                d[i].zdepth = nt_rd32(e + 20);
                d[i].alpha = nt_rd32(e + 24);
                d[i].animfunc = (BlitFn)dc_arg_fn(nt_rd32(e + 28));
                d[i].animid = nt_rd32(e + 32);
            }
        } else {
            d = (BlitDescriptor *)dc_arg_struct(NAT_SID_BlitDescriptor, table);
            for (i = 0; i < n; i++)
                if (d[i].texname != NULL && d[i].texname != NAT_PTR_NONE && nat_is_token(d[i].texname))
                    d[i].texname = (u8 *)nat_bytes_view(nat_map_n64(d[i].texname), 48);
        }
    }
    r.i = dc_ret_ptr(pp_NewMultiBlit((s16)a[0].v.i, (s16)a[1].v.i, d, n));
    dc_end();
    return r;
}
const PPPortInfo dc_info_pp_NewMultiBlit = { "NewMultiBlit", 0x800B37E8u, "iiii", 'i', 32, dc_thunk_pp_NewMultiBlit, 'g' };
