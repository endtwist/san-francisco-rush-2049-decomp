/*
 * blit_native.h -- the HUD blit functions (game/hud, game/race/stat_race_update.c) with their typed interfaces. A blit is a Blit record
 * (native/types.h) passed by pointer; the registry names of these functions (UpdateBlit(), InitBlit() ...) are not used.
 *
 * ROM: none (declarations)
 */
#ifndef BLIT_NATIVE_H
#define BLIT_NATIVE_H
#include "native/types.h"

/* the registry macros of rom_calls.h share these names: the declarations below are the native functions */
#undef InitBlit
#undef RemoveBlit
#undef ZOID_AddBlit
#undef stat_race_update

Blit *pp_NewBlit(u32 owner, s32 x, s32 y);                                          /* hud/NewBlit.c */
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);   /* hud/NewMultiBlit.c */
void pp_UpdateBlit(Blit *spr);                                                      /* hud/UpdateBlit.c */
void pp_RenameBlit(Blit *blit, u32 name, s32 preserve);                             /* hud/RenameBlit.c: `name` is the address of the texture name */
void InitBlit(Blit *blit);                                                          /* hud/InitBlit.c */
void RemoveBlit(Blit *blit);                                                        /* hud/RemoveBlit.c: the blit and the blits chained after it */
s32 blit_anim_run(Blit *blit);                                                      /* hud/NewMultiBlit.c: runs the blit's callback; 0 when the blit is to be removed */
s32 ZOID_AddBlit(s16 model, u32 tex, u32 pal, s16 x, s32 y, s32 w, s32 h);          /* hud/ZOID_AddBlit.c */
void stat_race_update(Blit *blt, s32 index, s32 hSize, s32 vSize);                  /* race/stat_race_update.c */

#endif
