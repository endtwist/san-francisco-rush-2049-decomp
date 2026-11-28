/*
 * lib.h -- the C library, libm and libultra gu routines of the game's boot segment as native code (libc.c, libm.c, gu.c,
 * vsprintf.c). Each is the ROM routine bit for bit (its own sinf / cosf / modf / vsprintf, never the host's) on typed pointers.
 *
 *   lib_memcpy       memcpy   byte loop, front to back (an overlapping copy to a higher address repeats bytes)
 *   lib_memset       memset
 *   lib_memchr       memchr   the byte is compared as an unsigned word: a value above 255 never matches
 *   lib_strlen       strlen
 *   lib_bcopy        bcopy   (src, dst, n) -> dst; the result of a memmove
 *   lib_bcmp         bcmp   0 equal / 1 differ
 *   lib_sp_status    __osSpGetStatus (the inventory's "bzero_alt"): the RSP status the host reports, SP_STATUS_HALT
 *   lib_sinf, lib_cosf     libultra __sinf / __cosf
 *   lib_sqrtf        sqrtf
 *   lib_modf, lib_modff    modf / modff
 *   lib_dbl_is_inf   ROM "__isnan" (the ROM's two names are swapped: this one is true for +-Inf)
 *   lib_dbl_is_nan   ROM "__isinf" (true for a NaN)
 *   lib_guMtxIdentF, lib_guMtxIdent, lib_guMtxF2L, lib_guOrthoF, lib_guOrtho, lib_guPerspectiveF, lib_guPerspective, lib_guLookAtF
 *                    guMtxIdentF, guMtxIdent, guMtxF2L, guOrtho (guOrthoF),
 *                    guPerspective (guPerspectiveF), guLookAtF
 *   lib_vsprintf, lib_sprintf   vsprintf / sprintf (native/vsprintf.h)
 *
 * bzero is lib_bzero of host.h. The earlier names lib_rom_sinf / lib_rom_cosf stay as the same functions.
 */
#ifndef NATIVE_LIB_H
#define NATIVE_LIB_H
#include <stddef.h>
#include "pp_rt.h"
#include "native/gu_types.h"

/* ---- libc (libc.c) */
void *lib_memcpy(void *dst, const void *src, u32 n);
void *lib_memset(void *dst, s32 c, u32 n);
const void *lib_memchr(const void *src, u32 c, u32 count);      /* the first match in the `count` bytes (unsigned), or NULL */
u32 lib_strlen(const char *s);
void *lib_bcopy(const void *src, void *dst, s32 n);             /* n == 0 or src == dst: nothing; n < 0 is a fault */
s32 lib_bcmp(const void *a, const void *b, s32 n);
u32 __osSpGetStatus(void);   /* ROM (the inventory's "bzero_alt"): the RSP status register as the host reports it, SP_STATUS_HALT */
u32 lib_sp_status(void);

/* ---- libm (libm.c) */
float lib_sinf(float x);
float lib_cosf(float x);
float lib_sqrtf(float x);
f64 lib_modf(f64 input, f64 *integer_part);                     /* the fractional part; the integer part to *integer_part, both with the sign of the input */
f32 lib_modff(f32 input, f32 *integer_part);
s32 lib_dbl_is_inf(f64 x);
s32 lib_dbl_is_nan(f64 x);
float lib_rom_sinf(float x);                                    /* = lib_sinf, the name earlier callers use */
float lib_rom_cosf(float x);

/* ---- libultra gu (gu.c): float matrices are f32[4][4], a fixed-point Mtx is a GuMtx (16 words) */
void lib_guMtxIdentF(f32 mf[4][4]);
void lib_guMtxF2L(const f32 mf[4][4], GuMtx *m);
void lib_guMtxIdent(GuMtx *m);
void lib_guOrthoF(f32 mf[4][4], f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void lib_guOrtho(GuMtx *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void lib_guPerspectiveF(f32 mf[4][4], u16 *persp_norm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);   /* persp_norm may be NULL */
void lib_guPerspective(GuMtx *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);
void lib_guLookAtF(f32 mf[4][4], f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);

#endif
