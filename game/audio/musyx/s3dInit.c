/*
 * s3dInit — MusyX 3D sound: clears the emitter list (s3d.emitter_list) and
 * the listener list (s3d.listeners).
 *
 * ROM: 0x8001E0C0 (20 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_s3dInit(void);

void pp_s3dInit(void)
{
    s3d.emitter_list = NULL;
    s3d.listeners = NULL;
}
