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
#include "runtime/shims/pp_shims.h"   /* pp_shim_table: the production fallback's shim tier (boot_list_ports) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <dlfcn.h>
#endif

#define OVL_LO 0x8038A400u
#define OVL_HI 0x80400000u

typedef struct { PPPortInfo w; const PPPortInfo *a, *b; char label[48]; const char *src_a, *src_b; } OvlEntry;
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

/* image: 1 front end (A), 2 battle (B); src: where the port was registered (shipped-port
 * audit, docs/126: boot_list_ports) */
static void ovl_add(const PPPortInfo *p, int image, const char *src)
{
    OvlEntry *e = get_ovl(p->addr, p);
    if (image == 1) { e->a = p; e->src_a = src; } else { e->b = p; e->src_b = src; }
    pp_hand_add(&e->w);
}
void boot_overlay_add_from(const PPPortInfo *p, int image, const char *src) { ovl_add(p, image, src); }
void boot_overlay_add(const PPPortInfo *p, int image)
{
    char *src = malloc(160);
    const void *pc = __builtin_return_address(0);
    snprintf(src, 160, "boot_overlay_add from pc %p", pc);
#ifndef _WIN32
    Dl_info di;
    if (dladdr(pc, &di) && di.dli_sname) snprintf(src, 160, "boot_overlay_add from %s", di.dli_sname);
#endif
    ovl_add(p, image, src);
}

/* registration source of a hand-table entry as a string (label, else the symbol of the
 * registering call) */
static const char *hand_src_str(const PPPortInfo *p, char *buf, size_t n)
{
    const char *src = NULL; const void *pc = NULL;
    if (!pp_hand_source(p, &src, &pc)) return NULL;
    if (src) return src;
#ifndef _WIN32
    Dl_info di;
    if (pc && dladdr(pc, &di) && di.dli_sname) { snprintf(buf, n, "call from %s", di.dli_sname); return buf; }
#endif
    snprintf(buf, n, "call from pc %p", pc);
    return buf;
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
    for (int i = 0; i < n; i++) {
        char b[160];
        const char *hs = hand_src_str(found[i], b, sizeof b);
        char *src = malloc(200);
        snprintf(src, 200, "%s (boot_overlay_install)", hs ? hs : "generated registry (registry_prod.c)");
        ovl_add(found[i], found[i]->origin == 'A' ? 1 : 2, src);
    }
}

/* ---- shipped-port audit (docs/126) -------------------------------------------
 * Every ROM address production can dispatch to C code, as pp_call resolves it now
 * (hand table first, then the merged registry, then the shim table of the production
 * fallback), with the implementation's name and where it was registered. Overlay-range
 * addresses list one row per image (A front end, B battle) that has a port. TSV:
 *   addr  image  name  origin  tier  source  shadows
 * image main|A|B; tier hand|registry|shim; shadows = the registry entry a hand entry hides. */
static int cmp_u32(const void *x, const void *y)
{
    u32 a = *(const u32 *)x, b = *(const u32 *)y;
    return a < b ? -1 : a > b;
}
static void row(FILE *f, u32 addr, const char *img, const PPPortInfo *p, const char *tier, const char *src)
{
    const PPPortInfo *g = pp_lookup_generated(addr);
    fprintf(f, "0x%08X\t%s\t%s\t%c\t%s\t%s\t%s\n", addr, img, p->name, p->origin ? p->origin : '-', tier,
            src ? src : "-", g && g != p && strcmp(tier, "registry") ? g->name : "-");
}
int boot_list_ports(FILE *f)
{
    int cap = pp_registry_count + pp_hand_count() + pp_shim_count + 16, n = 0, rows = 0;
    u32 *ad = malloc(sizeof *ad * (size_t)cap);
    if (pp_hand_table) for (int i = 0; pp_hand_table[i] && n < cap; i++) ad[n++] = pp_hand_table[i]->addr;
    for (int i = 0; i < pp_registry_count && n < cap; i++) ad[n++] = pp_registry[i]->addr;
    for (int i = 0; i < pp_shim_count && n < cap; i++) ad[n++] = pp_shim_table[i].addr;
    qsort(ad, (size_t)n, sizeof *ad, cmp_u32);
    fprintf(f, "# GENERATED by boot_list_ports (gamecore/boot/boot_overlay.c, docs/126): the ROM addresses production "
               "dispatches to C code (pp_lookup: hand %d entries > registry %d > shim table %d); pp_prefer_ports=%d pp_use_hand=%d\n",
            pp_hand_count(), pp_registry_count, pp_shim_count, pp_prefer_ports, pp_use_hand);
    fprintf(f, "addr\timage\tname\torigin\ttier\tsource\tshadows\n");
    for (int i = 0; i < n; i++) {
        u32 a = ad[i];
        if (i && ad[i - 1] == a) continue;
        if (!pp_prefer_ports) break;
        const PPPortInfo *h = pp_use_hand ? pp_lookup_hand(a) : NULL;
        const PPPortInfo *p = h ? h : pp_lookup_generated(a);
        char b[160];
        if (p) {
            OvlEntry *e = h && h->fn == ovl_thunk ? find_ovl(a) : NULL;
            if (e) {
                if (e->a) { row(f, a, "A", e->a, "hand", e->src_a); rows++; }
                if (e->b) { row(f, a, "B", e->b, "hand", e->src_b); rows++; }
                continue;
            }
            const char *src = h ? hand_src_str(h, b, sizeof b) : "generated registry (registry_prod.c)";
            row(f, a, a >= OVL_LO && a < OVL_HI ? "B?" : "main", p, h ? "hand" : "registry", src);
            rows++;
            continue;
        }
        const PPShim *sh = pp_shim_lookup(a);
        if (sh) {
            fprintf(f, "0x%08X\tmain\t%s\t%c\tshim\tgamecore/ported/shims/shims.c pp_shim_table (production pp_unported_call)\t-\n",
                    a, sh->name, sh->klass);
            rows++;
        }
    }
    free(ad);
    return rows;
}
