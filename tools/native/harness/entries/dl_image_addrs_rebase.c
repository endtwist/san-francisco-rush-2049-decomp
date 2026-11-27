/*
 * dl_image_addrs_rebase -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The list is a run of display-list commands inside a loaded resource block (the words of a heap block of the image, which is no native array of
 * commands). The entry copies the commands from `start` to `end` and the one after them (the function reads one command ahead) through the address
 * accessors into a local array, runs the function on it, and writes back the second word of every command it changed.
 */
#include "../tools/native/harness/nat_thunk.h"

typedef struct DcDlCmd {
    u32 w0, w1;
} DcDlCmd;

void dl_image_addrs_rebase(DcDlCmd *start, DcDlCmd *end, s32 base);

static PPRet dc_thunk_dl_image_addrs_rebase(const PPArg *a)
{
    PPRet r;
    u32 first = a[0].v.i;
    u32 n = a[1].v.i > first ? (a[1].v.i - first) / 8u : 0u;
    DcDlCmd *list;
    u32 k;

    memset(&r, 0, sizeof r);
    list = (DcDlCmd *)calloc((size_t)n + 1u, sizeof *list);
    for (k = 0; k <= n; k++) {
        list[k].w0 = nt_rd32(first + 8u * k);
        list[k].w1 = nt_rd32(first + 8u * k + 4u);
    }
    dl_image_addrs_rebase(list, list + n, (s32)a[2].v.i);
    for (k = 0; k <= n; k++)
        if (list[k].w1 != nt_rd32(first + 8u * k + 4u))
            nt_wr32(first + 8u * k + 4u, list[k].w1);
    free(list);
    return r;
}
const PPPortInfo dc_info_dl_image_addrs_rebase = { "dl_image_addrs_rebase", 0x80096A00u, "iii", 'v', 32, dc_thunk_dl_image_addrs_rebase, 'g' };
