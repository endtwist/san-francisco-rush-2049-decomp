/*
 * pak_note_image_release — frees a controller-pak note image.
 *
 * arg0 points at an object pointer. When that object's word at +44 is non-zero
 * and the pointer at +8 is set, the note image is freed (pak_note_image_free)
 * and the word at +44 is cleared.
 *
 * ROM: 0x800C7308 (68 bytes)
 */
#include "pp_rt.h"

void pp_pak_note_image_release(u32 arg0);

/* pak_note_image_release @ 0x800C7308 */
void pp_pak_note_image_release(u32 arg0)
{
    {
        u32 temp_v0;
        u32 temp_a0;
        temp_v0 = pp_ld_u32(arg0);
        if (pp_ld_s32(temp_v0 + 44 * 1u) != 0)
            {
                temp_a0 = pp_ld_u32(temp_v0 + 8 * 1u);
                if (temp_a0 != 0)
                    {
                        pp_call_v(0x800A25C0u, "i", "pak_note_image_free", 1, pp_ai(temp_a0));
                        pp_st_s32(temp_v0 + 44 * 1u, 0);
                    }
            }
    }
}

PPRet pp_thunk_pak_note_image_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_note_image_release(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_image_release = { "pak_note_image_release", 0x800C7308u, "i", 'v', 32, pp_thunk_pak_note_image_release, 'g' };
