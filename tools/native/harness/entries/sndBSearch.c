/*
 * sndBSearch -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function takes the native element size and a comparator function; the original took the table's N64 element size and the ROM code address of the
 * comparator, called it through the registry (every call is in the recorded log) and returned the address of the element. The entry gives the search a host
 * array of `count` elements of one native size and a comparator that makes the registry call of the original, element addresses as the original passed them:
 * the harness checks the call against the log and answers with the recorded result (dc_unported_call), so a variant's table words, which a perturbed case does
 * not carry, are not read. The element returned maps back to the address of its N64 record.
 */
#include "../tools/native/harness/n64_thunk.h"
#include "musyx_search.h"

PPRet dc_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);

static u32 dc_bs_rom_, dc_bs_key_, dc_bs_base_, dc_bs_size_;
static const u8 *dc_bs_host_;

static s32 dc_bs_compare(const void *key, const void *element)
{
    PPArg args[2];
    PPRet r;

    (void)key;
    memset(args, 0, sizeof args);
    args[0].k = 'i'; args[0].v.i = dc_bs_key_;
    args[1].k = 'i'; args[1].v.i = dc_bs_base_ + (u32)((s32)(((const u8 *)element - dc_bs_host_) / 8) * (s32)dc_bs_size_);
    r = dc_unported_call(dc_bs_rom_, "ii", "sndBSearch comparator", 2, args);
    return (s32)r.i;
}

static PPRet dc_thunk_sndBSearch(const PPArg *a)
{
    PPRet r;
    s32 count = (s32)a[2].v.i;
    u8 *host;
    u16 want = 0;
    const u8 *found;
    s32 before;

    memset(&r, 0, sizeof r);
    if (count < -0x4000 || count > 0x4000)
        pp_fault("dc_thunk: sndBSearch count out of range", (u32)count);
    /* a negative count: the original compares one element, index ((1 + count) >> 1) - 1, before base (the host array has room for it) */
    before = count < 0 ? (1 - count) / 2 + 1 : 0;
    dc_bs_key_ = a[0].v.i;
    dc_bs_base_ = a[1].v.i;
    dc_bs_size_ = a[3].v.i;
    dc_bs_rom_ = a[4].v.i;
    host = (u8 *)calloc((size_t)before + (size_t)(count > 0 ? count : 0) + 1, 8);
    dc_bs_host_ = host + (size_t)before * 8;
    found = (const u8 *)sndBSearch(&want, dc_bs_host_, count, 8, dc_bs_compare);
    r.i = found ? dc_bs_base_ + (u32)((s32)((found - dc_bs_host_) / 8) * (s32)dc_bs_size_) : 0;
    free(host);
    return r;
}
const PPPortInfo dc_info_sndBSearch = { "sndBSearch", 0x8001E864u, "iiiii", 'i', 32, dc_thunk_sndBSearch, 'g' };
