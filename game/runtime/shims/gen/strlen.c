/*
 * strlen — C library strlen.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80007C40.
 *
 * ROM: 0x80007C40  strlen (libc)
 * Native: a byte pointer; the thunk copies the string into a buffer (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

u32 pp_strlen(const u8 *str);

/* Length of the NUL-terminated string `str`, not counting the NUL. */
u32 pp_strlen(const u8 *str)
{
    const u8 *p = str;
    while (*p != 0)
        p++;
    return (u32)(p - str);
}

PPRet pp_thunk_strlen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u8 *str = nb_load(a[0].v.i, nb_strlen(a[0].v.i) + 1, NULL);
    r.i = pp_strlen(str);
    nb_free(str);
    return r;
}
const PPPortInfo pp_info_strlen = { "strlen", 0x80007C40u, "i", 'i', 32, pp_thunk_strlen, 'g' };
