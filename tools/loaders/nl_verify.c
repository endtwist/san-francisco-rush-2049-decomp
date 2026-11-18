/*
 * nl_verify.c -- native load of a resource the game just loaded, compared byte for byte with RDRAM.
 *
 * Reads the decoded resource file from the resources folder (the same file the game's loader was served),
 * runs the native loader for the base address and flags the game used, serializes the result and
 * compares it with the block in RDRAM. For chunked resources it also compares the per-slot tables the
 * game's fixup wrote (0x801161F4, 0x80151AE8, 0x80138670, 0x801392D0/D4).
 */
#include "pp_rt.h"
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

void nl_verify_load(const NlVerifyIn *in, NlVerifyOut *out)
{
    memset(out, 0, sizeof *out);
    const GcResEntry *e = entry_of((int)in->id);
    if (!e) {
        snprintf(out->detail, sizeof out->detail, "no resource entry");
        return;
    }
    long fs = gc_res_file_size(e);
    if (fs <= 0) {
        snprintf(out->detail, sizeof out->detail, "no file");
        return;
    }
    out->file_size = (uint32_t)fs;
    u8 *file = (u8 *)malloc((size_t)fs);
    if (gc_res_read(e, 0, file, (u32)fs) != fs) {
        free(file);
        snprintf(out->detail, sizeof out->detail, "short read");
        return;
    }
    NlLoadParams p = { .base = in->base, .flags = in->flags, .mirror = in->mirror, .first = 1 };
    const char *err = NULL;
    NlRes *r = nl_res_load((int)in->id, file, (size_t)fs, &p, &err);
    free(file);
    snprintf(out->format, sizeof out->format, "%s", nl_format_name(nl_format_of_id((int)in->id)));
    if (!r) {
        snprintf(out->detail, sizeof out->detail, "load: %s", err ? err : "?");
        return;
    }
    NlCoverage cv;
    nl_res_coverage(r, &cv);
    out->typed = cv.typed;
    out->total = cv.total;
    out->pointers = cv.pointers;
    out->dl_problems = nl_res_dl_problems(r);

    u8 *buf = (u8 *)calloc(1, (size_t)fs + 16);
    size_t n = nl_res_serialize_loaded(r, buf, (size_t)fs);
    const u8 *ram = pp_p(in->base, (u32)fs);
    int ok = 1;
    if (n != (size_t)fs) {
        snprintf(out->detail, sizeof out->detail, "serialize returned %zu of %ld", n, fs);
        ok = 0;
    } else if (memcmp(buf, ram, (size_t)fs) != 0) {
        size_t first = 0, cnt = 0;
        for (size_t i = 0; i < (size_t)fs; i++)
            if (buf[i] != ram[i]) {
                if (!cnt)
                    first = i;
                cnt++;
            }
        snprintf(out->detail, sizeof out->detail, "bytes differ: %zu, first at +0x%zX (native %02X ram %02X)", cnt, first,
                 buf[first], ram[first]);
        ok = 0;
    }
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
    free(buf);
    nl_res_free(r);
}
