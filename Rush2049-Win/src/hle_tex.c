/* Rush2049-Win/src/hle_tex.c — texture cache keyed by the references/display-lists-and-textures.md texture
 * key (port of Rush2049-Mac/Sources/RenderHLE/RHLETextureCache.swift).
 *
 * One GL texture per KEY, persistent across frames, LRU-evicted by the frame
 * it was last used in. A key is resolved in this order:
 *   1. <resources>/textures/<KEY>.png          (any resolution: hi-res packs)
 *   2. <resources>/textures/aliases.json       {"KEY": "OTHERKEY" | "file.png"}
 *   3. the texels the interpreter decoded from TMEM for this frame
 * A replacement is sampled in the ORIGINAL texel space (the shader divides by
 * the decoded (w, h) of the key). Replacements larger than the original get a
 * GL mip chain (glGenerateMipmap) so minification does not alias. Main thread
 * only (GL). */
#include "hle_internal.h"
#include "util.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static int parse_hex64(const char *s, size_t n, uint64_t *out)
{
    /* UInt64(s, radix: 16): 1..16 hex digits, nothing else */
    if (n == 0 || n > 16) return 0;
    uint64_t v = 0;
    for (size_t i = 0; i < n; i++) {
        int c = (unsigned char)s[i], d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
        else return 0;
        v = v << 4 | (uint64_t)d;
    }
    *out = v;
    return 1;
}

static int cmp_u64(const void *a, const void *b)
{
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return x < y ? -1 : x > y;
}

static int cmp_alias(const void *a, const void *b)
{
    return cmp_u64(a, b);   /* key is the first member */
}

static void drop_all_entries(HleTexCache *c)
{
    for (int i = 0; i < c->nentries; i++) if (c->entries[i].tex) glDeleteTextures(1, &c->entries[i].tex);
    c->nentries = 0;
    if (c->table) memset(c->table, 0, sizeof(int) * (size_t)c->tablecap);
}

static void index_resources(HleTexCache *c)
{
    free(c->available); c->available = NULL; c->navailable = 0;
    for (int i = 0; i < c->naliases; i++) free(c->aliases[i].file);
    free(c->aliases); c->aliases = NULL; c->naliases = 0;
    drop_all_entries(c);
    if (!c->resources) return;
    char dir[1200];
    snprintf(dir, sizeof dir, "%s/textures", c->resources);
    DIR *d = opendir(dir);
    if (d) {
        int cap = 0;
        struct dirent *e;
        while ((e = readdir(d)) != NULL) {
            const char *n = e->d_name;
            size_t L = strlen(n);
            uint64_t k;
            if (L != 20 || strcmp(n + 16, ".png") != 0 || !parse_hex64(n, 16, &k)) continue;
            if (c->navailable == cap) {
                cap = cap ? cap * 2 : 256;
                uint64_t *a = realloc(c->available, sizeof *a * (size_t)cap);
                if (!a) break;
                c->available = a;
            }
            c->available[c->navailable++] = k;
        }
        closedir(d);
        if (c->navailable) qsort(c->available, (size_t)c->navailable, sizeof *c->available, cmp_u64);
    }
    char path[1300];
    snprintf(path, sizeof path, "%s/aliases.json", dir);
    size_t len = 0;
    unsigned char *txt = read_file(path, &len);
    if (txt) {
        Js *j = json_parse((const char *)txt);
        if (j && j->type == JS_OBJ && j->n > 0) {
            c->aliases = calloc((size_t)j->n, sizeof *c->aliases);
            for (int i = 0; c->aliases && i < j->n; i++) {
                const Js *m = &j->kids[i];
                uint64_t key;
                if (!m->key || m->type != JS_STR || !m->str || !parse_hex64(m->key, strlen(m->key), &key)) continue;
                size_t sl = strlen(m->str);
                char *file = malloc(sl + 5);
                if (!file) continue;
                if (sl >= 4 && strcmp(m->str + sl - 4, ".png") == 0) memcpy(file, m->str, sl + 1);
                else {
                    for (size_t q = 0; q < sl; q++) file[q] = (char)toupper((unsigned char)m->str[q]);
                    memcpy(file + sl, ".png", 5);
                }
                c->aliases[c->naliases].key = key;
                c->aliases[c->naliases].file = file;
                c->naliases++;
            }
            if (c->naliases) qsort(c->aliases, (size_t)c->naliases, sizeof *c->aliases, cmp_alias);
        }
        json_free(j);
        free(txt);
    }
}

void hle_tex_init(HleTexCache *c, const char *resources)
{
    memset(c, 0, sizeof *c);
    c->maxResident = 4096;
    c->maxIdleFrames = 600;
    c->resources = resources ? strdup(resources) : NULL;
    index_resources(c);
}

void hle_tex_free(HleTexCache *c)
{
    drop_all_entries(c);
    free(c->entries);
    free(c->table);
    free(c->available);
    for (int i = 0; i < c->naliases; i++) free(c->aliases[i].file);
    free(c->aliases);
    free(c->resources);
    memset(c, 0, sizeof *c);
}

/* ---- key -> entry index (open addressing, rebuilt after eviction) ---- */

static uint32_t hash_key(uint64_t k)
{
    k ^= k >> 33; k *= 0xff51afd7ed558ccdull; k ^= k >> 33;
    return (uint32_t)k;
}

static void table_insert(HleTexCache *c, int idx)
{
    uint32_t m = (uint32_t)c->tablecap - 1, h = hash_key(c->entries[idx].key) & m;
    while (c->table[h]) h = (h + 1) & m;
    c->table[h] = idx + 1;
}

static void table_rebuild(HleTexCache *c, int cap)
{
    if (cap != c->tablecap) {
        int *t = calloc((size_t)cap, sizeof *t);
        if (!t) return;
        free(c->table);
        c->table = t;
        c->tablecap = cap;
    } else memset(c->table, 0, sizeof(int) * (size_t)cap);
    for (int i = 0; i < c->nentries; i++) table_insert(c, i);
}

static int table_find(const HleTexCache *c, uint64_t key)
{
    if (!c->tablecap) return -1;
    uint32_t m = (uint32_t)c->tablecap - 1, h = hash_key(key) & m;
    while (c->table[h]) {
        int i = c->table[h] - 1;
        if (c->entries[i].key == key) return i;
        h = (h + 1) & m;
    }
    return -1;
}

static HleTexEntry *add_entry(HleTexCache *c, HleTexEntry e)
{
    if (c->nentries == c->capentries) {
        int cap = c->capentries ? c->capentries * 2 : 512;
        HleTexEntry *n = realloc(c->entries, sizeof *n * (size_t)cap);
        if (!n) return NULL;
        c->entries = n;
        c->capentries = cap;
    }
    c->entries[c->nentries++] = e;
    if ((c->nentries + 1) * 2 > c->tablecap) {
        int cap = c->tablecap ? c->tablecap : 1024;
        while ((c->nentries + 1) * 2 > cap) cap *= 2;
        table_rebuild(c, cap);
    } else table_insert(c, c->nentries - 1);
    return &c->entries[c->nentries - 1];
}

/* ---- frame bookkeeping ---- */

void hle_tex_begin_frame(HleTexCache *c) { c->frame++; }

static int cmp_last(const void *a, const void *b)
{
    const HleTexEntry *x = a, *y = b;
    return x->lastFrame < y->lastFrame ? -1 : x->lastFrame > y->lastFrame;
}

void hle_tex_end_frame(HleTexCache *c)
{
    if (c->nentries > c->maxResident || c->frame % 60 == 0) {
        uint64_t cutoff = c->frame > c->maxIdleFrames ? c->frame - c->maxIdleFrames : 0;
        int kept = 0, dropped = 0;
        for (int i = 0; i < c->nentries; i++) {
            if (c->entries[i].lastFrame < cutoff) { glDeleteTextures(1, &c->entries[i].tex); dropped++; }
            else c->entries[kept++] = c->entries[i];
        }
        c->nentries = kept;
        if (c->nentries > c->maxResident) {
            /* still too many: drop the least recently used */
            qsort(c->entries, (size_t)c->nentries, sizeof *c->entries, cmp_last);
            int extra = c->nentries - c->maxResident;
            for (int i = 0; i < extra; i++) glDeleteTextures(1, &c->entries[i].tex);
            memmove(c->entries, c->entries + extra, sizeof *c->entries * (size_t)c->maxResident);
            c->nentries = c->maxResident;
            dropped += extra;
        }
        if (dropped) table_rebuild(c, c->tablecap ? c->tablecap : 1024);
        c->stats.evicted += dropped;
    }
    c->stats.resident = c->nentries;
}

static GLuint upload(int w, int h, const unsigned char *rgba, int mipmapped)
{
    GLuint t = gl_texture_rgba(w, h, rgba);   /* leaves t bound to GL_TEXTURE_2D */
    if (t && mipmapped) glGenerateMipmap(GL_TEXTURE_2D);
    /* filtering / wrap come from the sampler objects (hle_render.c) */
    return t;
}

const HleTexEntry *hle_tex_get(HleTexCache *c, int i, const HleFrame *f)
{
    if (i < 0 || i >= f->ntex) return NULL;
    const HleTexInfo *info = &f->tex[i];
    int ix = table_find(c, info->key);
    if (ix >= 0) {
        c->entries[ix].lastFrame = c->frame;
        c->stats.hits++;
        return &c->entries[ix];
    }
    c->stats.misses++;
    HleTexEntry e;
    memset(&e, 0, sizeof e);
    e.key = info->key;
    e.lastFrame = c->frame;
    if (c->resources) {
        const char *file = NULL;
        char name[32];
        if (c->navailable && bsearch(&info->key, c->available, (size_t)c->navailable, sizeof *c->available, cmp_u64)) {
            snprintf(name, sizeof name, "%016llX.png", (unsigned long long)info->key);
            file = name;
        } else if (c->naliases) {
            uint64_t k = info->key;
            const void *a = bsearch(&k, c->aliases, (size_t)c->naliases, sizeof *c->aliases, cmp_alias);
            if (a) file = ((const HleTexAlias *)a)->file;
        }
        const char *path = file ? res_file("textures", file) : NULL;
        int w = 0, h = 0;
        unsigned char *img = path ? png_load(path, &w, &h) : NULL;
        if (img && w > 0 && h > 0) {
            int big = w > info->w || h > info->h;
            e.tex = upload(w, h, img, big);
            if (e.tex) { e.substituted = 1; e.mipmapped = big; c->stats.substituted++; }
        }
        free(img);
    }
    if (!e.tex && info->w > 0 && info->h > 0) {
        uint32_t nb = 0;
        const uint8_t *px = hle_frame_pixels(f, i, &nb);
        if (px && nb >= (uint32_t)info->w * (uint32_t)info->h * 4u) {
            e.tex = upload(info->w, info->h, px, 0);
        }
    }
    if (!e.tex) return NULL;
    return add_entry(c, e);
}
