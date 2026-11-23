/*
 * playthru_adapters — build anchor of the post-race, records, pause and Controller Pak sources.
 *
 * Those screens are plain C functions called directly or through the callback tables of native/nat_callbacks.c, so the hand-port table for this
 * group is empty. The runtime Makefile still lists this file as the adapter of the group (playthru_adapters.mk names the sources it adds).
 */
#include "pp_rt.h"

const PPPortInfo *const *hand_playthru_register(void)
{
    static const PPPortInfo *const none[] = { NULL };
    return none;
}
