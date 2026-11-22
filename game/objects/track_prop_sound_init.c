/*
 * track_prop_sound_init — effect-node callback that sets up a track prop.
 *
 * With mode 0 the node is freed. While 0x801170FC is 0, on the first run (model
 * flag bit 1 clear) it picks 2, 1 or 0 from whether the model name contains
 * "BLU", "GRN" or neither, loads a sound bank for that colour (res_palette_find)
 * and stores it in the model's resource record (+56 of the 68-byte entry at
 * 0x8012E700), reads the team number that follows "_OFF" in the name (0 if
 * absent) into obj+4, and sets the flag. Every run it sets the object's
 * callback (+20) to 0x80094888 and clears +16.
 *
 * ROM: 0x8010D85C (368 bytes)
 * Native: the node's link is the model record (TexAnimModel, made at its address) and its data word points at the model's name (a host string
 * through the address map); the name is searched with pp_strstr for "BLU", "GRN" and "_OFF", and the team digit is the character after "_OFF".
 * The palette name of the team is a string of the table at 0x80118E08 (REDFLAG, GRNFLAG, BLUFLAG). res_palette_find is a direct call (its id output is
 * a local that is not read back). The word 0x80094888 stored in the node is the ROM entry of effect_node_texture_anim_step: the node's callback word.
 *
 * dc-direct: 0x800B0F68=audio/res_palette_find.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"
#undef effect_node_free
void effect_node_free(EffectNode *node, s32 unlink);

/* the strings the model name is searched for (ROM data at 0x80121DA0 / DA4 / DA8) */
static const char TEXT_BLU[] = "BLU";
static const char TEXT_GRN[] = "GRN";
static const char TEXT_OFF[] = "_OFF";
static const char *const flag_palette[3] = { "REDFLAG", "GRNFLAG", "BLUFLAG" };   /* ROM table at 0x80118E08: the palette of the team (i = 0, 1, 2) */
#define CB_TEXTURE_ANIM_STEP 0x80094888u /* effect_node_texture_anim_step */

const char *pp_strstr(const char *haystack, const char *needle);   /* libc/strstr.c */
void pp_track_prop_sound_init(EffectNode *obj, s16 mode);
void *pp_res_palette_find(const char *name, u16 *out, s8 lo, s8 hi);

void pp_track_prop_sound_init(EffectNode *obj, s16 mode)
{
    TexAnimModel *m;
    const char *name;
    const char *p;
    s32 i;
    void *palette;
    u16 palette_id;

    if (mode == 0) {
        effect_node_free(obj, 1);
        return;
    }
    if (walk_disable != 0)
        return;
    m = (TexAnimModel *)nat_obj_at(NAT_SID_TexAnimModel, nat_map_n64(obj->link));
    if (!(m->flags & 1)) {
        name = m->data != NULL ? (const char *)nat_ptr(nat_map_n64(m->data)) : "";
        m->count = 10;
        if (pp_strstr(name, TEXT_BLU) != NULL)
            i = 2;
        else if (pp_strstr(name, TEXT_GRN) != NULL)
            i = 1;
        else
            i = 0;
        palette = pp_res_palette_find(flag_palette[i], &palette_id, 0, (s8)(lang.unk_0_0 - 1));
        NAT_AT(models, m->id).pal = (NlPalette *)palette;
        p = pp_strstr(name, TEXT_OFF);
        if (p != NULL)
            i = (s8)(p[4] - 48);
        else
            i = 0;
        obj->count = (s16)i;
        m->flags = (u8)(m->flags | 1);
    }
    obj->unk_14 = CB_TEXTURE_ANIM_STEP;
    obj->value = 0.0f;
}

PPRet pp_thunk_track_prop_sound_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_prop_sound_init((EffectNode *)nat_obj_at(NAT_SID_EffectNode, a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_track_prop_sound_init = { "track_prop_sound_init", 0x8010D85Cu, "ii", 'v', 32, pp_thunk_track_prop_sound_init, 'g' };
