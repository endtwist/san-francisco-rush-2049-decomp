/*
 * tools/loaders/test_standalone.c -- the native loaders on their own, with no game runtime linked.
 *
 *   tools/loaders/test_standalone.sh [RESOURCES_DIR]
 *
 * Builds the sources of game/native/loaders with strict warnings (and, in the script, AddressSanitizer + UBSan) together
 * with this file only: nothing of the emulated runtime (pp_*, RDRAM) is in the program. Loads every resource
 * file of the resources folder (data/res/NNN_*.bin) with the loaders, serializes it again and checks:
 *   - every file loads;
 *   - formats the game's loader only copies (everything but the OBJS containers): the loaded form equals the
 *     file byte for byte, for any base address;
 *   - no pointer field missed its target, no display-list address failed to resolve;
 *   - OBJS: the result serializes to the file's size and every typed pointer converts to an address inside
 *     the block;
 *   - the same resource loaded at two base addresses serializes to byte streams that differ only in address
 *     words (the native structs hold no address).
 * Prints one line per resource and a summary; exit 0 iff all pass.
 */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../game/native/loaders/nl_core.h"
#include "../../game/native/loaders/nl_formats.h"
#include "../../game/native/loaders/nl_save.h"
#include "../../game/native/loaders/nl_data.h"

static unsigned char *slurp(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    b = (unsigned char *)malloc(*n ? *n : 1);
    if (fread(b, 1, *n, f) != *n) { free(b); b = NULL; }
    fclose(f);
    return b;
}

static int is_objs(int id) { return (id >= 22 && id <= 37) || (id >= 54 && id <= 119); }

int main(int argc, char **argv)
{
    const char *root = argc > 1 ? argv[1] : "Rush2049-Mac/Resources";
    char dir[1024], path[1200];
    DIR *d;
    struct dirent *e;
    int seen[183] = { 0 }, fails = 0, loaded = 0;
    size_t total = 0, typed = 0;

    snprintf(dir, sizeof dir, "%s/data/res", root);
    d = opendir(dir);
    if (!d) { fprintf(stderr, "no %s\n", dir); return 2; }
    while ((e = readdir(d)) != NULL) {
        int id;
        size_t n = 0;
        unsigned char *file, *a, *b;
        NlLoadParams p1 = { .base = 0x80500000u, .flags = 10, .mirror = 0, .first = 1 };
        NlLoadParams p2 = { .base = 0x80380000u, .flags = 10, .mirror = 0, .first = 1 };
        NlRes *r1, *r2;
        const char *err = NULL;
        NlCoverage cv;
        char why[160] = "";
        if (sscanf(e->d_name, "%3d_", &id) != 1 || id < 0 || id > 182) continue;
        snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        file = slurp(path, &n);
        if (!file) { printf("%3d %-28s FAIL cannot read\n", id, e->d_name); fails++; continue; }
        seen[id] = 1;
        r1 = nl_res_load(id, file, n, &p1, &err);
        r2 = r1 ? nl_res_load(id, file, n, &p2, &err) : NULL;
        if (!r1 || !r2) {
            snprintf(why, sizeof why, "load: %s", err ? err : "?");
        } else {
            a = (unsigned char *)calloc(1, n + 16);
            b = (unsigned char *)calloc(1, n + 16);
            if (nl_res_serialize_loaded(r1, a, n) != n || nl_res_serialize_loaded(r2, b, n) != n) snprintf(why, sizeof why, "serialize size");
            else if (!is_objs(id) && memcmp(a, file, n)) snprintf(why, sizeof why, "loaded form differs from the file");
            else if (nl_res_bad_pointers(r1) || nl_res_dl_problems(r1)) snprintf(why, sizeof why, "bad pointers %d, display-list problems %d", nl_res_bad_pointers(r1), nl_res_dl_problems(r1));
            else if (is_objs(id)) {
                /* the two loads differ only where an address word is: count differing bytes per 4-byte word and
                 * require every difference to sit in a word whose two values differ by exactly the base delta (mod 2^24 for display lists) */
                long delta = (long)p1.base - (long)p2.base;
                size_t bad = 0;
                for (size_t i = 0; i + 4 <= n; i += 4) {
                    if (!memcmp(a + i, b + i, 4)) continue;
                    unsigned wa = nl_be32(a + i), wb = nl_be32(b + i);
                    if ((wa - wb) == (unsigned)delta || ((wa - wb) & 0xFFFFFFu) == ((unsigned)delta & 0xFFFFFFu)) continue;
                    if (++bad < 3 && !why[0]) snprintf(why, sizeof why, "word at +0x%zX differs by 0x%X, not the base delta", i, wa - wb);
                }
                (void)bad;
            }
            free(a); free(b);
            nl_res_coverage(r1, &cv);
            total += cv.total; typed += cv.typed;
        }
        printf("%3d %-28s %-12s %s %s\n", id, e->d_name, nl_format_name(nl_format_of_id(id)), why[0] ? "FAIL" : "ok  ", why);
        if (why[0]) fails++; else loaded++;
        nl_res_free(r1); nl_res_free(r2);
        free(file);
    }
    closedir(d);
    for (int i = 0; i <= 182; i++)
        if (!seen[i]) { printf("%3d missing from %s\n", i, dir); fails++; }
    /* the resource directory and the save structures need no files: exercise the checksum and an all-zero profile */
    {
        NlProfile pr;
        unsigned char img[NL_PROFILE_SIZE] = { 0 }, out[NL_PROFILE_SIZE];
        int vok;
        nl_profile_parse(&pr, img, sizeof img);
        nl_profile_serialize(&pr, out, sizeof out);
        if (memcmp(img, out, sizeof img)) { printf("profile round trip FAIL\n"); fails++; }
        (void)nl_profile_check(&pr, &vok, NULL, 0);
    }
    printf("\n%d resources loaded and checked, %d failures; typed bytes %zu of %zu\n", loaded, fails, typed, total);
    return fails != 0;
}
