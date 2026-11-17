/* game/tests/oracle/test/regcheck.c — registry conflict check of the PRODUCTION
 * library (docs/071 sec. 4). Linked exactly like a production consumer
 * (libgamecore_ported.a + core + shim deps), it:
 *   1. checks pp_rt_init() installed the hand adapters (production dispatch is
 *      hand > merged registry > loud stub);
 *   2. checks the merged registry has strictly increasing addresses (one entry
 *      per ROM function) and no NULL entries;
 *   3. lists every hand entry that REPLACED another hand entry at the same
 *      address (two lanes registering one function) -> error;
 *   4. for every hand entry that shadows a registry entry, compares signature
 *      and return class -> error on a disagreement;
 *   5. writes the dispatch table as TSV (argv[1]) for tools/port/regcheck.py,
 *      which checks every pp_call site and every IPA register map against it.
 * Exit status = number of errors. */
#include "pp_rt.h"
#include <stdio.h>
#include <string.h>

static PPRet dummy_fn(const PPArg *a) { PPRet r; (void)a; memset(&r, 0, sizeof r); return r; }

int main(int argc, char **argv)
{
    int err = 0;
    pp_rt_init();
    if (argc > 1 && !strcmp(argv[1], "-selftest")) {
        /* the detector must see a second lane registering an address already in
         * the hand table */
        static const PPPortInfo a = { "selftest_a", 0x80FFFFF0u, "", 'v', 32, dummy_fn, 'h' };
        static const PPPortInfo b = { "selftest_b", 0x80FFFFF0u, "", 'v', 32, dummy_fn, 'h' };
        const PPPortInfo *w[4], *n[4];
        int before = pp_hand_replacements(w, n, 4);
        pp_hand_add(&a); pp_hand_add(&b);
        int after = pp_hand_replacements(w, n, 4);
        printf("%s regcheck selftest: duplicate hand registration %sdetected\n", after == before + 1 ? "PASS" : "FAIL",
               after == before + 1 ? "" : "NOT ");
        return after == before + 1 ? 0 : 1;
    }
    if (!pp_hand_table || pp_hand_count() == 0) { printf("ERROR production did not install the hand adapters\n"); err++; }
    for (int i = 0; i < pp_registry_count; i++) {
        if (!pp_registry[i]) { printf("ERROR registry[%d] is NULL\n", i); err++; continue; }
        if (i && pp_registry[i - 1] && pp_registry[i - 1]->addr >= pp_registry[i]->addr) {
            printf("ERROR DUPLICATE/UNSORTED registry 0x%08X %s after 0x%08X %s\n", pp_registry[i]->addr,
                   pp_registry[i]->name, pp_registry[i - 1]->addr, pp_registry[i - 1]->name);
            err++;
        }
    }
    {
        const PPPortInfo *was[256], *now[256];
        int n = pp_hand_replacements(was, now, 256);
        for (int i = 0; i < n && i < 256; i++) {
            printf("ERROR DUPLICATE hand registration 0x%08X: %s replaced by %s\n", now[i]->addr, was[i]->name, now[i]->name);
            err++;
        }
    }
    int nh = pp_hand_count(), shadow = 0;
    for (int i = 0; i < nh; i++) {
        const PPPortInfo *h = pp_hand_table[i], *g = pp_lookup_generated(h->addr);
        if (!g) continue;
        shadow++;
        if (strcmp(h->sig, g->sig) || h->ret != g->ret) {
            printf("ERROR SIGNATURE hand %s (\"%s\" -> %c) vs registry %s (\"%s\" -> %c) at 0x%08X\n",
                   h->name, h->sig, h->ret, g->name, g->sig, g->ret, h->addr);
            err++;
        }
    }
    if (argc > 1) {
        FILE *f = fopen(argv[1], "w");
        if (!f) { printf("ERROR cannot write %s\n", argv[1]); return err + 1; }
        fprintf(f, "addr\tname\tsig\tret\torigin\ttier\n");
        for (int i = 0; i < nh; i++) {
            const PPPortInfo *h = pp_hand_table[i];
            fprintf(f, "0x%08X\t%s\t%s\t%c\t%c\thand\n", h->addr, h->name, h->sig, h->ret, h->origin);
        }
        for (int i = 0; i < pp_registry_count; i++) {
            const PPPortInfo *g = pp_registry[i];
            fprintf(f, "0x%08X\t%s\t%s\t%c\t%c\t%s\n", g->addr, g->name, g->sig, g->ret, g->origin,
                    pp_lookup_hand(g->addr) ? "shadowed" : "registry");
        }
        fclose(f);
    }
    printf("regcheck: %d registry entries, %d hand entries (%d shadow a registry entry), %d errors\n",
           pp_registry_count, nh, shadow, err);
    return err;
}
