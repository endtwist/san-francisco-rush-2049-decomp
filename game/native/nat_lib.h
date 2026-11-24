/*
 * nat_lib.h -- the C library, libm and libultra gu routines of the game's boot segment as native code (nat_libc.c, nat_libm.c, nat_gu.c,
 * nat_vsprintf.c). Each is the ROM routine bit for bit (its own sinf / cosf / modf / vsprintf, never the host's) on typed pointers.
 *
 *   nat_memcpy       memcpy   byte loop, front to back (an overlapping copy to a higher address repeats bytes)
 *   nat_memset       memset
 *   nat_memchr       memchr   the byte is compared as an unsigned word: a value above 255 never matches
 *   nat_strlen       strlen
 *   nat_bcopy        bcopy   (src, dst, n) -> dst; the result of a memmove
 *   nat_bcmp         bcmp   0 equal / 1 differ
 *   nat_sp_status    __osSpGetStatus (the inventory's "bzero_alt"): the RSP status the host reports, SP_STATUS_HALT
 *   nat_sinf, nat_cosf     libultra __sinf / __cosf
 *   nat_sqrtf        sqrtf
 *   nat_modf, nat_modff    modf / modff
 *   nat_dbl_is_inf   ROM "__isnan" (the ROM's two names are swapped: this one is true for +-Inf)
 *   nat_dbl_is_nan   ROM "__isinf" (true for a NaN)
 *   nat_guMtxIdentF, nat_guMtxIdent, nat_guMtxF2L, nat_guOrthoF, nat_guOrtho, nat_guPerspectiveF, nat_guPerspective, nat_guLookAtF
 *                    guMtxIdentF, guMtxIdent, guMtxF2L, guOrtho (guOrthoF),
 *                    guPerspective (guPerspectiveF), guLookAtF
 *   nat_vsprintf, nat_sprintf   vsprintf / sprintf (native/nat_vsprintf.h)
 *
 * bzero is nat_bzero of nat_host.h. The earlier names nat_rom_sinf / nat_rom_cosf stay as the same functions.
 */
#ifndef NAT_LIB_H
#define NAT_LIB_H
#include <stddef.h>
#include "pp_rt.h"
#include "native/gu_types.h"

/* ---- libc (nat_libc.c) */
void *nat_memcpy(void *dst, const void *src, u32 n);
void *nat_memset(void *dst, s32 c, u32 n);
const void *nat_memchr(const void *src, u32 c, s32 count);      /* the first match in the `count` bytes, or NULL; a negative count is a fault */
u32 nat_strlen(const char *s);
void *nat_bcopy(const void *src, void *dst, s32 n);             /* n == 0 or src == dst: nothing; n < 0 is a fault */
s32 nat_bcmp(const void *a, const void *b, s32 n);
u32 __osSpGetStatus(void);   /* ROM (the inventory's "bzero_alt"): the RSP status register as the host reports it, SP_STATUS_HALT */
u32 nat_sp_status(void);

/* ---- libm (nat_libm.c) */
float nat_sinf(float x);
float nat_cosf(float x);
float nat_sqrtf(float x);
f64 nat_modf(f64 input, f64 *integer_part);                     /* the fractional part; the integer part to *integer_part, both with the sign of the input */
f32 nat_modff(f32 input, f32 *integer_part);
s32 nat_dbl_is_inf(f64 x);
s32 nat_dbl_is_nan(f64 x);
float nat_rom_sinf(float x);                                    /* = nat_sinf, the name earlier callers use */
float nat_rom_cosf(float x);

/* ---- libultra gu (nat_gu.c): float matrices are f32[4][4], a fixed-point Mtx is a GuMtx (16 words) */
void nat_guMtxIdentF(f32 mf[4][4]);
void nat_guMtxF2L(const f32 mf[4][4], GuMtx *m);
void nat_guMtxIdent(GuMtx *m);
void nat_guOrthoF(f32 mf[4][4], f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void nat_guOrtho(GuMtx *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void nat_guPerspectiveF(f32 mf[4][4], u16 *persp_norm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);   /* persp_norm may be NULL */
void nat_guPerspective(GuMtx *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);
void nat_guLookAtF(f32 mf[4][4], f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);

#endif
