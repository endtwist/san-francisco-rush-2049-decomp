/*
 * frontend_platform.h -- the typed platform calls the front-end screens make on the video interface.
 *
 * The signatures are those of the video interface of the native platform (game/native/nat_hw.h of the kernel lane): a display mode is the OSViMode
 * record of the mode table, a special-feature request the function word of libultra. Until that definition is in the program,
 * frontend_platform_pending.c holds weak definitions that stop the program with the name of the missing piece, so that the screens build and link on the
 * typed interface and the platform's strong definition replaces the weak one.
 *
 * ROM: none (C helper)
 */
#ifndef FRONTEND_PLATFORM_H
#define FRONTEND_PLATFORM_H

#include <stdint.h>
#include "native/types.h"

typedef struct OSViMode OSViMode;     /* the mode table record of the platform (nat_hw.h) */

void osViSetMode(const OSViMode *mode);              /* the next VI mode (osViSetMode 0x80006D40) */
void osViSetSpecialFeatures(uint32_t func);          /* gamma / dither / divot feature bits for the next frame (osViSetSpecialFeatures 0x80007D20) */

#endif
