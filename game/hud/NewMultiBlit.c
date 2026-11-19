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

/* one descriptor of the table NewMultiBlit reads (36 bytes in the resource) */
typedef struct MultiBlit {
    u32 texname;
    s16 dulx;
    s16 duly;
    s16 width;
    s16 height;
    s16 top;
    s16 bot;
    s16 left;
    s16 right;
    u32 zdepth;
    u32 alpha;
    u32 animfunc;
    u32 animid;
} MultiBlit;

Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const MultiBlit *mblit, s16 nblits);

Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const MultiBlit *mblit, s16 nblits)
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
        const MultiBlit *d = &mblit[i];

        curblit = (Blit *)nat_ptr(pp_call_i(0x800B3704u, "iiii", "NewBlit", 4, pp_ai(d->texname), pp_ai((u32)(ulx + d->dulx)),
                                            pp_ai((u32)(uly + d->duly)), pp_ai(d->animid & 2147483648u)));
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
        UpdateBlit(nat_map_n64(curblit));
        if (d->animfunc) {
            curblit->anim_id = d->animid & 2147483647u;
            if (d->texname == (u32)-1) {
                curblit->info = (heap_80097798_16416 *)nat_ptr(d->animfunc);       /* a procedurally drawn blit: the function is its image */
                curblit->image = nat_map_n64(curblit);
                UpdateBlit(nat_map_n64(curblit));
            } else {
                curblit->anim_func = d->animfunc;
                if (!(s32)pp_call_i(curblit->anim_func, "i", "indirect", 1, pp_ai(nat_map_n64(curblit)))) {
                    RemoveBlit(nat_map_n64(curblit));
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
    MultiBlit table[64];
    s32 i;

    if (nblits > 64)
        pp_fault("NewMultiBlit: more descriptors than the harness reads", (u32)nblits);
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
    return r;
}
const PPPortInfo pp_info_NewMultiBlit = { "NewMultiBlit", 0x800B37E8u, "iiii", 'i', 32, pp_thunk_NewMultiBlit, 'g' };
