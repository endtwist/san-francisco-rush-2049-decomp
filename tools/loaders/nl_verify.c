/*
 * nl_verify.c -- native load of a resource the game just loaded, compared byte for byte with RDRAM.
 *
 * Reads the decoded resource file from the resources folder (the same file the game's loader was served),
 * runs the native loader for the base address and flags the game used, serializes the result and
 * compares it with the block in RDRAM. For chunked resources it also compares the per-slot tables the
 * game's fixup wrote (0x801161F4, 0x80151AE8, 0x80138670, 0x801392D0/D4).
 *
 * Two comparison points (nl_formats.h "file form" and "final form"): right after res_load (the loaded form)
 * and after a format's second-stage loader (the final form).
 */
#include "pp_rt.h"
#if __has_include("pp_mem.h")
#include "pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nl_verify.h"
#include "../../game/native/loaders/nl_core.h"

static const GcResEntry *entry_of(int id)
{
    int n = 0;
    const GcResEntry *e = gc_res_entries(&n);
    for (int i = 0; i < n; i++)
        if (e[i].id == id && (!strcmp(e[i].kind, "deflate") || !strcmp(e[i].kind, "lzss") || !strcmp(e[i].kind, "raw")))
            return &e[i];
    return NULL;
}

/* the decoded file of a resource, malloc'ed (caller frees); NULL with detail set */
u8 *nl_verify_file(int id, uint32_t *size, char *detail, size_t dn)
{
    const GcResEntry *e = entry_of(id);
    long fs;
    u8 *file;
    if (!e) { snprintf(detail, dn, "no resource entry"); return NULL; }
    fs = gc_res_file_size(e);
    if (fs <= 0) { snprintf(detail, dn, "no file"); return NULL; }
    file = (u8 *)malloc((size_t)fs);
    if (gc_res_read(e, 0, file, (u32)fs) != fs) { free(file); snprintf(detail, dn, "short read"); return NULL; }
    *size = (uint32_t)fs;
    return file;
}

/* native load for the parameters the game used; NULL with detail set */
NlRes *nl_verify_native(const NlVerifyIn *in, uint32_t *fsize, char *detail, size_t dn)
{
    u8 *file = nl_verify_file((int)in->id, fsize, detail, dn);
    const char *err = NULL;
    NlRes *r;
    NlLoadParams p = { .base = in->base, .flags = in->flags, .mirror = in->mirror, .first = 1 };
    if (!file) return NULL;
    r = nl_res_load((int)in->id, file, *fsize, &p, &err);
    free(file);
    if (!r) snprintf(detail, dn, "load: %s", err ? err : "?");
    return r;
}

/* compare the serialized native result with the block in RDRAM; 1 equal, else detail says where */
int nl_verify_block(const NlRes *r, uint32_t base, uint32_t fsize, int final, const uint32_t *ignore, int nignore,
                    char *detail, size_t dn)
{
    u8 *buf = (u8 *)calloc(1, (size_t)fsize + 16);
    size_t n = final ? nl_res_serialize(r, buf, fsize) : nl_res_serialize_loaded(r, buf, fsize);
    const u8 *ram = pp_p(base, fsize);
    int ok = 1;
    if (nignore && n == fsize) {   /* the ignored bytes take the game's value */
        for (int i = 0; i < nignore; i++)
            for (uint32_t k = 0; k < ignore[2 * i + 1] && ignore[2 * i] + k < fsize; k++)
                buf[ignore[2 * i] + k] = ram[ignore[2 * i] + k];
    }
    if (n != fsize) {
        snprintf(detail, dn, "serialize returned %zu of %u", n, fsize);
        ok = 0;
    } else if (memcmp(buf, ram, fsize) != 0) {
        size_t cnt = 0, nr = 0;
        int len = snprintf(detail, dn, "bytes differ:");
        for (size_t i = 0; i < fsize; i++) {
            if (buf[i] == ram[i]) continue;
            size_t s = i, e = i;
            while (e + 1 < fsize && (buf[e + 1] != ram[e + 1] || (e + 1 - i < 4 && 0))) e++;
            cnt += e - s + 1;
            if (nr < 4 && len < (int)dn - 60) {
                len += snprintf(detail + len, dn - len, " +0x%zX(%zu)n=", s, e - s + 1);
                for (size_t q = s; q <= e && q < s + 6; q++) len += snprintf(detail + len, dn - len, "%02X", buf[q]);
                len += snprintf(detail + len, dn - len, "/r=");
                for (size_t q = s; q <= e && q < s + 6; q++) len += snprintf(detail + len, dn - len, "%02X", ram[q]);
            }
            nr++;
            i = e;
        }
        if (len < (int)dn - 30) snprintf(detail + len, dn - len, " (%zu bytes in %zu runs)", cnt, nr);
        ok = 0;
    }
    free(buf);
    return ok;
}

void nl_verify_load(const NlVerifyIn *in, NlVerifyOut *out)
{
    uint32_t fs = 0;
    NlRes *r;
    NlCoverage cv;
    int ok;
    memset(out, 0, sizeof *out);
    r = nl_verify_native(in, &fs, out->detail, sizeof out->detail);
    out->file_size = fs;
    snprintf(out->format, sizeof out->format, "%s", nl_format_name(nl_format_of_id((int)in->id)));
    if (!r) return;
    nl_res_coverage(r, &cv);
    out->typed = cv.typed;
    out->total = cv.total;
    out->pointers = cv.pointers;
    out->dl_problems = nl_res_dl_problems(r);
    ok = nl_verify_block(r, in->base, fs, 0, NULL, 0, out->detail, sizeof out->detail);
    if (ok && in->f3) {
        NlSlotTables t;
        if (nl_res_slot_tables(r, &t)) {
            u32 o = in->slot * 8u;
            u32 want[8] = { t.objs_ptr, t.objs_count, t.texs_ptr, t.texs_count, t.pals_ptr, t.pals_count, 0, 0 };
            u32 got[8] = { pp_ld_u32(0x801161F4u + o), pp_ld_u32(0x801161F4u + o + 4), pp_ld_u32(0x80151AE8u + o),
                           pp_ld_u32(0x80151AE8u + o + 4), pp_ld_u32(0x80138670u + o), pp_ld_u32(0x80138670u + o + 4), 0, 0 };
            int nt = 6;
            if (in->id >= 101 && in->id <= 119) {
                want[6] = t.pthd_ptr;
                want[7] = t.pthd_count;
                got[6] = pp_ld_u32(0x801392D0u);
                got[7] = pp_ld_u32(0x801392D4u);
                nt = 8;
            }
            for (int i = 0; i < nt; i++)
                if (want[i] != got[i]) {
                    snprintf(out->detail, sizeof out->detail, "slot table word %d: native 0x%08X ram 0x%08X", i, want[i], got[i]);
                    ok = 0;
                    break;
                }
        }
    }
    if (ok && out->dl_problems)
        snprintf(out->detail, sizeof out->detail, "dl-problems=%d", out->dl_problems);
    if (ok && nl_res_bad_pointers(r))
        snprintf(out->detail, sizeof out->detail, "bad-pointers=%d", nl_res_bad_pointers(r));
    out->ok = ok;
    if (ok && !out->detail[0])
        snprintf(out->detail, sizeof out->detail, "typed=%zu/%zu ptrs=%zu", cv.typed, cv.total, cv.pointers);
    nl_res_free(r);
}
