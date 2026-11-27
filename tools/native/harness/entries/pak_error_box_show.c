/*
 * pak_error_box_show -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The registry form of the error callback: (port, mode, unused, unused, retry flag address, abort flag address, poll), poll the code address of the
 * routine the box polls (pak_is_disabled, the only one any caller passes, or 0). The native function is pak_error_box_show
 * (game/frontend/pak_error_box.c) on the two flag bytes and a function pointer.
 */
#include "runtime/pp_registry.h"
#include "../tools/native/harness/nat_thunk.h"
#include "save/pak_note_cb.h"
#include "../tools/native/harness/dc_text.h"

#define PAK_IS_DISABLED_ROM 0x8008A6A4u   /* ROM: pak_is_disabled */

static void pak_error_box(u32 port, s32 mode, u32 retry_addr, u32 abort_addr, u32 poll)
{
    s8 flag_a = (s8)nt_rd8(retry_addr), flag_b = (s8)nt_rd8(abort_addr);

    if (poll != 0 && poll != PAK_IS_DISABLED_ROM)
        pp_fault("pak_error_box: poll routine outside the known set", poll);
    pak_error_box_show((s32)port, mode, &flag_a, &flag_b, poll != 0 ? pak_error_poll_is_disabled : NULL);
    nt_wr8(retry_addr, (u8)flag_a);
    nt_wr8(abort_addr, (u8)flag_b);
}

static PPRet dc_thunk_pak_error_box(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    /* prompt_box_update (run for real) sets the prompt font with text_font_set: a font whose slot the case does not hold is loaded by the resource
     * loader, whose typed records (the glyph page textures text.page_tex lists after the refresh with force) are made from the resources folder and
     * registered in the address map (dc_text.h) */
    dc_text_resources_open();
    pak_error_box(a[0].v.i, (s32)a[1].v.i, a[4].v.i, a[5].v.i, a[6].v.i);
    return r;
}
const PPPortInfo dc_info_pak_error_box_show = { "pak_error_box", 0x800DE20Cu, "iiiiiii", 'v', 32, dc_thunk_pak_error_box, 'g' };
