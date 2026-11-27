/*
 * rdl_text_sprintf -- sprintf(dst, fmt, ...) of the text renderer: formats into a buffer with the library vsprintf.
 *
 * The ROM routine spills its argument registers to the caller's home slots and calls vsprintf with ap = &a2, so the
 * variadic arguments are the slots after the format. Native: the arguments are a typed list (rdl_text.h), one per conversion of the
 * format; rdl_format (nat_format over the list) reads them in order. dst, fmt and the "%s" strings are native pointers formatted from and into directly.
 *
 * ROM: 0x800B4360 (size not recorded)
 */
#include "native/types.h"
#include "rdl_text.h"


s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args)
{
    return rdl_format(dst, fmt, args);
}
