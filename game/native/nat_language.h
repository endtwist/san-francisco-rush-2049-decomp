#ifndef NAT_LANGUAGE_H
#define NAT_LANGUAGE_H
/* The language setting (an s16 at 0x8013FEC8, 0..5) lies in the table the car model slots use: it is the first two bytes of the
 * slot with index -1 (car_model_slots[2], flag and the byte after it), and the sessions initialise slots -3 .. 28. */
#include "native/types.h"

static inline s16 nat_language_get(void) { return (s16)((u16)car_model_slots[2].flag << 8 | car_model_slots[2].flag1); }
static inline void nat_language_set(s16 v) { car_model_slots[2].flag = (u8)((u16)v >> 8); car_model_slots[2].flag1 = (u8)v; }
#endif
