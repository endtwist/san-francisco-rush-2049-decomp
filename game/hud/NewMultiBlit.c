/*
 * NewMultiBlit — creates a chain of blits from a table of descriptors.
 *
 * mblit points at nblits 36-byte descriptors (texture name, offset, width, height, crop, alpha, depth, animation function and id). For each
 * one it makes a blit with NewBlit at (ulx + offset), copies the alpha, depth, crop and size fields, and, when an animation function is
 * given, stores it and its id; a procedurally drawn blit (name -1) uses the function as its image, otherwise the function is called once
 * and the whole chain is removed if it returns 0. The blits are linked through +60; the first is returned.
 *
 * ROM: 0x800B37E8 (468 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
#include "hud/blit_native.h"

#undef RemoveBlit

Blit *pp_NewBlit(u32 owner, s32 x, s32 y);
void pp_UpdateBlit(Blit *spr);
void RemoveBlit(Blit *blit);


Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);

/* the blit callbacks of the HUD: native functions of a blit that return 0 when the blit is to be removed */
s32 pp_AnimateTach(Blit *blt);                      /* hud/AnimateTach.c */
s32 pp_AnimateRadar(Blit *node);                    /* hud/AnimateRadar.c */
s32 pp_AnimateTraffic(Blit *blt);                   /* hud/AnimateTraffic.c */
s32 pp_AnimateTrackMap(Blit *blt);                  /* hud/AnimateTrackMap.c */
s32 pp_AnimateDot(Blit *blt);                       /* hud/AnimateDot.c */
s32 pp_AnimateFlag(Blit *blt);                      /* hud/AnimateFlag.c */
s32 pp_hud_speed_bg_anim(Blit *obj);                /* hud/hud_speed_bg_anim.c */
s32 pp_hud_crossbones_anim(Blit *blit);             /* hud/hud_crossbones_anim.c */
s32 pp_hud_odometer_anim(Blit *blt);                /* hud/hud_odometer_anim.c */
s32 pp_hud_elapsed_bg_anim(Blit *blit);             /* hud/hud_elapsed_bg_anim.c */
s32 pp_hud_laptime_box_anim(Blit *blit);            /* hud/hud_laptime_box_anim.c */
s32 pp_blit_controllers_present_update(Blit *spr);  /* audio/blit_controllers_present_update.c */
s32 pp_blit_hide_callback(Blit *blt);               /* boot/blit_hide_callback.c */
s32 blit_anim_run(Blit *blit);

/* The callback word of a blit holds the game address of its function (the word is part of the state image and of the descriptor tables of the
 * game data); this table maps the words to the native functions of the HUD. */
typedef struct BlitAnimEntry {
    u32 word;
    s32 (*run)(Blit *blit);
} BlitAnimEntry;

static const BlitAnimEntry blit_anims[] = {
    { 0x80094FE8u, pp_blit_controllers_present_update },
    { 0x800EF62Cu, pp_AnimateTach },
    { 0x800EFEA8u, pp_hud_speed_bg_anim },
    { 0x80105DA8u, pp_hud_crossbones_anim },
    { 0x80106D94u, pp_hud_odometer_anim },
    { 0x801073D8u, pp_hud_elapsed_bg_anim },
    { 0x80108154u, pp_hud_laptime_box_anim },
    { 0x80108DA8u, pp_AnimateRadar },
    { 0x80108F40u, pp_AnimateTraffic },
    { 0x80109468u, pp_AnimateTrackMap },
    { 0x80109A60u, pp_AnimateDot },
    { 0x80109F54u, pp_AnimateFlag },
    { 0x8010B560u, pp_blit_hide_callback },
};

/* runs the callback of a blit once: its result is 0 when the blit is to be removed. The callbacks of the front end and the battle overlay are
 * functions of those modules and are called through the registry. */
s32 blit_anim_run(Blit *blit)
{
    u32 i;

    if (blit->anim_func == 0x80100D24u)
        return 1;                 /* callback_return_true: the blit stays */
    for (i = 0; i < sizeof blit_anims / sizeof blit_anims[0]; i++) {
        if (blit_anims[i].word == blit->anim_func)
            return blit_anims[i].run(blit);
    }
    return (s32)pp_call_i(blit->anim_func, "i", "indirect", 1, pp_ai(nat_map_n64(blit)));
}

Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits)
{
    Blit *rootblit;
    Blit *lastblit;
    Blit *curblit;
    s32 i;

    if (nblits <= 0)
        return NULL;
    rootblit = NULL;
    lastblit = NULL;
    for (i = 0; i < nblits; i++) {
        const BlitDescriptor *d = &mblit[i];

        curblit = pp_NewBlit(d->texname, ulx + d->dulx, uly + d->duly);
        curblit->alpha = (u8)d->alpha;
        curblit->state = (u16)d->zdepth;
        curblit->left = d->left;
        curblit->top = d->top;
        curblit->right = d->right;
        curblit->bot = d->bot;
        if (d->width >= 0)
            curblit->width = d->width;
        if (d->height >= 0)
            curblit->height = d->height;
        pp_UpdateBlit(curblit);
        if (d->animfunc) {
            curblit->anim_id = d->animid & 2147483647u;
            if (d->texname == (u32)-1) {
                curblit->info = (heap_80097798_16416 *)nat_ptr(d->animfunc);       /* a procedurally drawn blit: the function is its image */
                curblit->image = nat_map_n64(curblit);
                pp_UpdateBlit(curblit);
            } else {
                curblit->anim_func = d->animfunc;
                if (!blit_anim_run(curblit)) {
                    RemoveBlit(curblit);
                    return rootblit;
                }
            }
        }
        if (i == 0)
            rootblit = curblit;
        else
            lastblit->child = curblit;
        lastblit = curblit;
    }
    return rootblit;
}

PPRet pp_thunk_NewMultiBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    s16 nblits = (s16)a[3].v.i;
    BlitDescriptor *table = (BlitDescriptor *)calloc(nblits > 0 ? (size_t)nblits : 1u, sizeof *table);
    s32 i;

    for (i = 0; i < nblits; i++) {
        u32 p = a[2].v.i + 36u * (u32)i;

        table[i].texname = nt_rd32(p + 0);
        table[i].dulx = (s16)nt_rd16(p + 4);
        table[i].duly = (s16)nt_rd16(p + 6);
        table[i].width = (s16)nt_rd16(p + 8);
        table[i].height = (s16)nt_rd16(p + 10);
        table[i].top = (s16)nt_rd16(p + 12);
        table[i].bot = (s16)nt_rd16(p + 14);
        table[i].left = (s16)nt_rd16(p + 16);
        table[i].right = (s16)nt_rd16(p + 18);
        table[i].zdepth = nt_rd32(p + 20);
        table[i].alpha = nt_rd32(p + 24);
        table[i].animfunc = nt_rd32(p + 28);
        table[i].animid = nt_rd32(p + 32);
    }
    r.i = nat_map_n64(pp_NewMultiBlit((s16)a[0].v.i, (s16)a[1].v.i, table, nblits));
    free(table);
    return r;
}
const PPPortInfo pp_info_NewMultiBlit = { "NewMultiBlit", 0x800B37E8u, "iiii", 'i', 32, pp_thunk_NewMultiBlit, 'g' };
