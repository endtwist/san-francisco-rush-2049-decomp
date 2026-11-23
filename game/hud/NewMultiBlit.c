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
#include "hud/blit_native.h"


Blit *pp_NewBlit(const u8 *name, s32 x, s32 y);
void pp_UpdateBlit(Blit *spr);
void RemoveBlit(Blit *blit);


Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);

/* runs the callback of a blit once: its result is 0 when the blit is to be removed */
int blit_anim_run(Blit *blit)
{
    return blit->anim_func(blit) != 0;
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
            if (nat_is_token((const void *)d->animfunc))
                pp_fault("NewMultiBlit: the callback word is no function of nat_callbacks", nat_map_n64((const void *)d->animfunc));
            curblit->anim_id = d->animid & 2147483647u;
            if (d->texname == NAT_PTR_NONE) {
                curblit->draw = d->animfunc;       /* a procedurally drawn blit: the function is its image */
                curblit->image = curblit;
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

        table[i].texname = (u8 *)nat_map_host(nt_rd32(p + 0));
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
        table[i].animfunc = (BlitFn)nat_callback_of(nt_rd32(p + 28));
        if (table[i].animfunc == NULL && nt_rd32(p + 28) != 0)
            pp_fault("NewMultiBlit: the callback word is no function of nat_callbacks", nt_rd32(p + 28));
        table[i].animid = nt_rd32(p + 32);
    }
    r.i = nat_map_n64(pp_NewMultiBlit((s16)a[0].v.i, (s16)a[1].v.i, table, nblits));
    free(table);
    return r;
}
const PPPortInfo pp_info_NewMultiBlit = { "NewMultiBlit", 0x800B37E8u, "iiii", 'i', 32, pp_thunk_NewMultiBlit, 'g' };
