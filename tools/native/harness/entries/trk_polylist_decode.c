/*
 * trk_polylist_decode -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The stream starts at any byte address and the output is a halfword array in the caller's frame or in memory: the entry reads the stream bytes and the
 * output halfwords through the address accessors into local buffers (the stream has at most two bytes per output entry, plus one run), runs the function on
 * them and writes the halfwords it changed back.
 */
#include "../tools/native/harness/nat_thunk.h"

void trk_polylist_decode(const u8 *input, s32 count, u16 *front, u32 marker);

static PPRet dc_thunk_trk_polylist_decode(const PPArg *a)
{
    PPRet r;
    s32 count = (s32)a[1].v.i, n = count > 0 ? count : 0, i;
    u8 *in;
    u16 *out, *orig;

    memset(&r, 0, sizeof r);
    if (n > 0x10000)
        pp_fault("trk_polylist_decode: count", (u32)count);
    in = (u8 *)malloc((size_t)(2 * n + 4));
    out = (u16 *)calloc((size_t)n + 1, sizeof *out);
    orig = (u16 *)calloc((size_t)n + 1, sizeof *orig);
    for (i = 0; i < 2 * n + 4; i++)
        in[i] = nt_rd8(a[0].v.i + (u32)i);
    for (i = 0; i < n; i++)
        out[i] = orig[i] = nt_rd16(a[2].v.i + 2u * (u32)i);
    trk_polylist_decode(in, count, out, a[3].v.i);
    for (i = 0; i < n; i++)
        if (out[i] != orig[i])
            nt_wr16(a[2].v.i + 2u * (u32)i, out[i]);
    free(in);
    free(out);
    free(orig);
    return r;
}
const PPPortInfo dc_info_trk_polylist_decode = { "trk_polylist_decode", 0x800ADCE0u, "iiii", 'v', 32, dc_thunk_trk_polylist_decode, 'g' };
