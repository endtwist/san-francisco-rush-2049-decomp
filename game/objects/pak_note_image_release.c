/*
 * pak_note_image_release — frees a controller-pak note image.
 *
 * arg0 points at an object pointer. When that object's word at +44 is non-zero
 * and the pointer at +8 is set, the note image is freed (pak_note_image_free)
 * and the word at +44 is cleared.
 *
 * ROM: 0x800C7308 (68 bytes)
 * Native: the function takes the object (PakImageObj); the thunk reads the object pointer from the word the registry argument names.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
#undef pak_note_image_free   /* the converted function (save/pak_note_image_free.c), called directly */
void pp_pak_note_image_free(PakNoteHandle *h);

void pp_pak_note_image_release(PakImageObj *obj);

void pp_pak_note_image_release(PakImageObj *obj)
{
    if (obj->linked != 0) {
        if (obj->image != NULL) {
            pp_pak_note_image_free(obj->image);
            obj->linked = 0;
        }
    }
}

PPRet pp_thunk_pak_note_image_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_note_image_release((PakImageObj *)nat_obj_at(NAT_SID_PakImageObj, nt_rd32(a[0].v.i)));
    return r;
}
const PPPortInfo pp_info_pak_note_image_release = { "pak_note_image_release", 0x800C7308u, "i", 'v', 32, pp_thunk_pak_note_image_release, 'g' };
