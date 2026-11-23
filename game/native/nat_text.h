/*
 * nat_text.h -- the text command queue flag of the converted text functions.
 *
 * The queue is active when the byte at 0x8011474C is not 0 (text_style_reset clears it, text_draw_string sets it on first use). The model has a float word there
 * (text_queue_on[0], the generator saw no byte access); the flag is the top byte of its big-endian word, as text_style_reset clears it.
 */
#ifndef NAT_TEXT_H
#define NAT_TEXT_H
#include "pp_rt.h"
#include "native/types.h"

static inline s8 nat_text_q_on_get(void)
{
    u32 bits;

    memcpy(&bits, &text_queue_on[0], sizeof bits);
    return (s8)(bits >> 24);
}

static inline void nat_text_q_on_set(s8 v)
{
    u32 bits;

    memcpy(&bits, &text_queue_on[0], sizeof bits);
    bits = (bits & 0x00FFFFFFu) | ((u32)(u8)v << 24);
    memcpy(&text_queue_on[0], &bits, sizeof bits);
}
#endif
