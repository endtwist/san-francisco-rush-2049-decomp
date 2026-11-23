/*
 * skid_marks_fade — fades out and retires the marks of the skid mark pool.
 *
 * Counts the nodes on the pool's free list, then walks its active list.
 * Each enabled node ages as (timer_sec - start) / (count * 2 / 100 + 2),
 * so the fewer nodes are free the faster the marks fade. With
 * amount = age * 255 + 63, while amount < 255 the mark's alpha byte is set
 * to 255 - amount (capped at 192) and its poly record is rewritten through
 * poly_record_set. Once amount reaches 255 the poly record is freed with
 * poly_record_free and the node is unlinked with pool_node_remove. Nodes with
 * enabled == 0 are skipped.
 *
 * ROM: 0x800B066C (508 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_pool.h"
#include "native/ptr_placeholders.h"
#include "render/poly_native.h"

void poly_record_set(s32 record, s32 count, const Vec3 *positions, u16 parameter, const u32 *color, u16 flags, s32 indexed);   /* render/poly_record_set.c */
void poly_record_free(s32 record);   /* render/poly_record_free.c */

void pp_skid_marks_fade(void);

/* Fades the marks of the skid pool: the fewer free nodes, the faster they age; a mark that has faded out frees its polygon record
 * and goes back to the pool. */
void pp_skid_marks_fade(void)
{
    EffectObj *p;
    EffectObj *next;
    s32 count = 0;
    u32 amount;
    u32 color;
    f32 rate;
    for (p = skid_pool.free; p; p = p->next)
        count++;
    p = skid_pool.active;
    while (p) {
        if (!p->enabled) {
            p = p->next;
            continue;
        }
        rate = (timer_sec - p->start) / (((f32)count + (f32)count) / 1.0e2f + 2.0f);
        amount = pp_f2i_u32(rate * 255.0f + 63.0f);
        if (amount < 255) {
            p->bytes[3] = (u8)(255 - amount);
            if (p->bytes[3] > 192)
                p->bytes[3] = 192;
            color = ((u32)p->bytes[0] << 24) | ((u32)p->bytes[1] << 16) | ((u32)p->bytes[2] << 8) | p->bytes[3];
            poly_record_set(poly_record_of((u32)p->handle), 4, NULL, 0, &color, 0, 0);
            p = p->next;
        } else {
            next = p->next;
            poly_record_free(poly_record_of((u32)p->handle));
            pp_pool_node_remove((PoolHdr *)&skid_pool, (PoolNode *)p);
            p = next;
        }
    }
}
