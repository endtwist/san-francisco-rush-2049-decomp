/*
 * frontend_platform_pending -- weak definitions of the video interface calls the front-end screens make on the typed platform.
 *
 * gfx_frame_begin sets the VI special features of a frame and the pak screen's display-mode port sets the VI mode. The definitions are the
 * platform's (game/native/nat_hw.c: the video interface). The emulated kernel of boot_os.c has no object form for them, so a program
 * that links the screens without nat_hw.c has only these weak definitions: each stops the program and names what is missing. A strong
 * definition anywhere in the program replaces it.
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
#include "frontend_platform.h"

#define WEAK __attribute__((weak))

WEAK void osViSetMode(const OSViMode *mode)
{
    (void)mode;
    pp_fault("frontend: osViSetMode needs the native platform (game/native/nat_hw.c) in the program; not linked", 0);
}

WEAK void osViSetSpecialFeatures(uint32_t func)
{
    pp_fault("frontend: osViSetSpecialFeatures needs the native platform (game/native/nat_hw.c) in the program; not linked", func);
}
