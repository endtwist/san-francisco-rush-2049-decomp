/*
 * nl_arr.c -- typed arrays, pointer arrays and the blob: the building blocks of the format loaders.
 */
#include "nl_internal.h"
#include <stdlib.h>

void nl_rd_u32(void *dst, const u8 *src) { *(u32 *)dst = nl_be32(src); }
void nl_wr_u32(const void *src, u8 *dst) { nl_put32(dst, *(const u32 *)src); }
void nl_rd_u16(void *dst, const u8 *src) { *(u16 *)dst = nl_be16(src); }
void nl_wr_u16(const void *src, u8 *dst) { nl_put16(dst, *(const u16 *)src); }
void nl_rd_u8(void *dst, const u8 *src) { *(u8 *)dst = src[0]; }
void nl_wr_u8(const void *src, u8 *dst) { dst[0] = *(const u8 *)src; }

int nl_blob_start(NlRes *r, const u8 *file, size_t size)
{
    r->blob = (u8 *)nl_alloc(size + 16);
    memcpy(r->blob, file, size);
    r->size = size;
    return nl_map_add(&r->map, r->p.base, (u32)size, r->blob, "blob");
}

/* the file bytes [off, off+n) become typed: they leave the blob */
int nl_typed_mark(NlRes *r, u32 off, u32 n)
{
    if ((u64)off + n > r->size)
        return -1;
    memset(r->blob + off, 0, n);
    r->typed += n;
    return 0;
}

void *nl_arr_add(NlRes *r, const u8 *file, const char *what, u32 off, u32 count, u32 stride, u32 nstride,
                 void (*rd)(void *dst, const u8 *src), void (*wr)(const void *src, u8 *dst), const char **err)
{
    void *arr;
    if (!count)
        return NULL;
    if ((u64)off + (u64)count * stride > r->size || r->narr >= NL_MAXARR) {
        *err = what;
        return NULL;
    }
    arr = nl_alloc((size_t)count * nstride);
    for (u32 i = 0; i < count; i++)
        rd((u8 *)arr + (size_t)i * nstride, file + off + (size_t)i * stride);
    nl_typed_mark(r, off, count * stride);
    nl_map_add_array(&r->map, r->p.base + off, stride, arr, nstride, count, what);
    r->arrs[r->narr++] = (NlArr){ what, off, stride, count, nstride, arr, wr };
    return arr;
}

void nl_arrs_write(const NlRes *r, u8 *out)
{
    for (int k = 0; k < r->narr; k++) {
        const NlArr *a = &r->arrs[k];
        if (!a->write)
            continue;
        for (u32 i = 0; i < a->count; i++)
            a->write((const u8 *)a->arr + (size_t)i * a->nstride, out + a->off + (size_t)i * a->stride);
    }
}

u8 *nl_ptr_from(NlRes *r, u32 off)
{
    for (int k = 0; k < r->narr; k++) {
        const NlArr *a = &r->arrs[k];
        if (off >= a->off && off < a->off + a->count * a->stride) {
            u32 d = off - a->off;
            if (d % a->stride) {
                r->bad_ptrs++;
                return NULL;
            }
            return (u8 *)a->arr + (size_t)(d / a->stride) * a->nstride;
        }
    }
    if (off > r->size) {
        r->bad_ptrs++;
        return NULL;
    }
    return r->blob + off;
}

u32 nl_ptr_word(const NlRes *r, const void *p, int final)
{
    u32 n = nl_n64_of(r, p);
    return final ? n : n - r->p.base;
}

/* ---- pointer arrays ----------------------------------------------------------------------------------- */
/* An array of 32-bit words that are file offsets: held as host pointers. */

void **nl_parr_add(NlRes *r, const u8 *file, const char *what, u32 off, u32 count, int null_zero, int relocate)
{
    void **arr;
    if (!count)
        return NULL;
    if ((u64)off + (u64)count * 4 > r->size || r->nparr >= NL_MAXPARR)
        return NULL;
    arr = (void **)nl_alloc(count * sizeof(void *));
    for (u32 i = 0; i < count; i++) {
        u32 w = nl_be32(file + off + 4 * i);
        arr[i] = (w == 0 && null_zero) ? NULL : nl_ptr_from(r, w);
    }
    nl_typed_mark(r, off, count * 4);
    nl_map_add_array(&r->map, r->p.base + off, 4, arr, sizeof(void *), count, what);
    r->parr[r->nparr].off = off;
    r->parr[r->nparr].count = count;
    r->parr[r->nparr].null_zero = null_zero;
    r->parr[r->nparr].relocate = relocate;
    r->parr[r->nparr].arr = arr;
    r->nparr++;
    r->nptr += count;
    return arr;
}

void nl_parrs_write(const NlRes *r, u8 *out, int final)
{
    for (int k = 0; k < r->nparr; k++) {
        const NlParr *a = &r->parr[k];
        for (u32 i = 0; i < a->count; i++) {
            const void *p = a->arr[i];
            u32 w = (!p && a->null_zero) ? 0 : nl_ptr_word(r, p, final && a->relocate);
            nl_put32(out + a->off + 4 * i, w);
        }
    }
}

void nl_arrs_release(NlRes *r)
{
    for (int k = 0; k < r->narr; k++)
        free(r->arrs[k].arr);
    for (int k = 0; k < r->nparr; k++)
        free(r->parr[k].arr);
    r->narr = r->nparr = 0;
}
