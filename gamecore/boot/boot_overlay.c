/* gamecore/boot/boot_overlay.c — overlay-aware dispatch at 0x8038A400 (docs/072).
 *
 * Two code images share the overlay region: image A (the front end, ROM
 * *(0x8002B020)) and image B (the battle HUD / weapons, *(0x8002B024));
 * inflate_rom loads one or the other (boot_res.c tracks which). The merged
 * registry's overlay entries are all image-B ports (battle lane, docs/068),
 * registered by address only. While image A is resident a call to one of
 * those addresses is front-end code that has no port: it must be a loud
 * stub, never the battle function that happens to share the address.
 *
 * boot_overlay_install() wraps every hand / registry entry in the overlay
 * range: the wrapper runs the original only while image B is resident and
 * reports the call as unported (pp_unported_call -> stub sink, counted)
 * otherwise. Image-A ports, when they exist, are added the same way with
 * image 1 (boot_overlay_add). */
#include "boot.h"
#include <stdio.h>
#include <stdlib.h>

#define OVL_LO 0x8038A400u
#define OVL_HI 0x80400000u

typedef struct { PPPortInfo w; const PPPortInfo *a, *b; char label[48]; } OvlEntry;
static OvlEntry *g_ovl[1024];
static int g_novl;

static OvlEntry *find_ovl(u32 addr)
{
    for (int i = 0; i < g_novl; i++) if (g_ovl[i]->w.addr == addr) return g_ovl[i];
    return NULL;
}

static PPRet ovl_thunk(const PPArg *args)
{
    const PPPortInfo *me = pp_cur_port;
    OvlEntry *e = me ? find_ovl(me->addr) : NULL;
    if (!e) gc_fatal("boot: overlay thunk without entry");
    const PPPortInfo *p = boot_res_overlay == 1 ? e->a : boot_res_overlay == 2 ? e->b : NULL;
    if (p) return p->fn(args);
    int n = 0;
    for (const char *s = e->w.sig; s && *s; s++) n++;
    return pp_unported_call(e->w.addr, e->w.sig, e->label, n, args);
}

static OvlEntry *get_ovl(u32 addr, const PPPortInfo *like)
{
    OvlEntry *e = find_ovl(addr);
    if (e) return e;
    if (g_novl >= 1024) gc_fatal("boot: too many overlay entries");
    e = calloc(1, sizeof *e);
    e->w = *like;
    e->w.fn = ovl_thunk;
    e->w.origin = 'h';
    snprintf(e->label, sizeof e->label, "overlay@%08X", addr);
    g_ovl[g_novl++] = e;
    return e;
}

/* image: 1 front end (A), 2 battle (B) */
void boot_overlay_add(const PPPortInfo *p, int image)
{
    OvlEntry *e = get_ovl(p->addr, p);
    if (image == 1) e->a = p; else e->b = p;
    pp_hand_add(&e->w);
}

void boot_overlay_install(void)
{
    const PPPortInfo *found[1024];
    int n = 0;
    if (pp_hand_table)
        for (int i = 0; pp_hand_table[i] && n < 1024; i++)
            if (pp_hand_table[i]->addr >= OVL_LO && pp_hand_table[i]->addr < OVL_HI) found[n++] = pp_hand_table[i];
    for (int i = 0; i < pp_registry_count && n < 1024; i++)
        if (pp_registry[i]->addr >= OVL_LO && pp_registry[i]->addr < OVL_HI && !pp_lookup_hand(pp_registry[i]->addr))
            found[n++] = pp_registry[i];
    /* origin 'A': an image-A (front-end) port registered through the global
     * hand table (lane fe10, gamecore/ported/hand/fe10_adapters.c, docs/076);
     * every other overlay-range entry is an image-B port */
    for (int i = 0; i < n; i++) boot_overlay_add(found[i], found[i]->origin == 'A' ? 1 : 2);
}
