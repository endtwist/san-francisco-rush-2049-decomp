/*
 * fe10_adapters — build anchor of the SELECT TRACK and car-select sources.
 *
 * The screens are plain C functions called by the screen dispatcher and by the callback tables of native/nat_callbacks.c, so the hand-port table
 * for this group is empty. The runtime Makefile still lists this file as the adapter of the group (fe10_adapters.mk names the sources it adds).
 */
#include "pp_rt.h"

const PPPortInfo *const *hand_fe10_register(void)
{
    static const PPPortInfo *const none[] = { NULL };
    return none;
}
