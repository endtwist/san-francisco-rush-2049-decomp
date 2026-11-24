/*
 * nat_strlen -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The string is read through the address accessors up to its terminator (the recording covers the words the original read, whatever their alignment
 * and however long the string is) into a buffer registered in the address map; the function runs on the buffer.
 */
#include "native/types.h"
#include "native/nat_nb.h"

u32 nat_strlen(const char *s);

static PPRet dc_thunk_nat_strlen(const PPArg *a)
{
    PPRet r;
    u32 n = 0;
    u8 *text;

    memset(&r, 0, sizeof r);
    while (n < 0x200000u && nb_get8(a[0].v.i + n) != 0)
        n++;
    text = nb_load(a[0].v.i, n + 1, NULL);
    r.i = nat_strlen((const char *)text);
    nb_free(text);
    return r;
}
const PPPortInfo dc_info_nat_strlen = { "strlen", 0x80007C40u, "i", 'i', 32, dc_thunk_nat_strlen, 'g' };
