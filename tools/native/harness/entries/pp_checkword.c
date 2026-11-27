/*
 * pp_checkword -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The function keeps pointers into the word and the string in the state (checkword_word, checkword_match) and moves them past the last character it read, so the
 * strings are given as byte buffers that cover the characters the recording touched with a few bytes to spare, registered in the address map so that those
 * pointers map back to their N64 addresses. The bytes the function changed are written back through the address accessors.
 */
#include "../tools/native/harness/nat_thunk.h"

s32 pp_checkword(const u8 *op, u8 *wp);

#define DC_CHECKWORD_SPAN 512u

typedef struct DcBuf { u32 n64; u8 *host, *orig; } DcBuf;

static DcBuf dc_checkword_buf(u32 n64)
{
    DcBuf b = { n64, (u8 *)calloc(DC_CHECKWORD_SPAN + 8, 1), (u8 *)calloc(DC_CHECKWORD_SPAN + 8, 1) };
    u32 i;

    for (i = 0; i < DC_CHECKWORD_SPAN + 8; i++)
        b.host[i] = b.orig[i] = nt_rd8(n64 + i);
    nat_foreign_add(n64, DC_CHECKWORD_SPAN + 8, b.host, DC_CHECKWORD_SPAN + 8, 0, 0, "map");
    return b;
}

static void dc_checkword_commit(const DcBuf *b)
{
    u32 i;

    for (i = 0; i < DC_CHECKWORD_SPAN + 8; i++)
        if (b->host[i] != b->orig[i])
            nt_wr8(b->n64 + i, b->host[i]);
}

static PPRet dc_thunk_pp_checkword(const PPArg *a)
{
    PPRet r;
    DcBuf word = dc_checkword_buf(a[0].v.i), text = dc_checkword_buf(a[1].v.i);

    memset(&r, 0, sizeof r);
    r.i = (u32)pp_checkword(word.host, text.host);
    dc_checkword_commit(&word);
    dc_checkword_commit(&text);
    return r;
}
const PPPortInfo dc_info_pp_checkword = { "checkword", 0x800F0674u, "ii", 'i', 8, dc_thunk_pp_checkword, 'g' };
