/*
 * skid_marks_fade — fades out and retires the marks of the skid mark pool
 * at 0x80155220.
 *
 * Counts the nodes on the pool's free list (+20), then walks its active list
 * (+16). Each enabled node ages as (timer_sec - start) / (count * 2 / 100 + 2),
 * so the fewer nodes are free the faster the marks fade. With
 * amount = age * 255 + 63, while amount < 255 the mark's alpha byte (+31) is set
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
#include "rom_calls.h"

void pp_skid_marks_fade(void);

/* Fades the marks of the skid pool: the fewer free nodes, the faster they age; a mark that has faded out frees its polygon record
 * and goes back to the pool. */
void pp_skid_marks_fade(void)
{
    EffectObj *p;
    EffectObj *next;
    s32 count = 0;
    u32 amount;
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
            poly_record_set(p->handle, 4, 0, 0, nat_map_n64(p->bytes), 0, 0);
            p = p->next;
        } else {
            next = p->next;
            poly_record_free(p->handle);
            pool_node_remove(nat_map_n64(&skid_pool), nat_map_n64(p));
            p = next;
        }
    }
}

PPRet pp_thunk_skid_marks_fade(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_skid_marks_fade();
    return r;
}
const PPPortInfo pp_info_skid_marks_fade = { "skid_marks_fade", 0x800B066Cu, "", 'v', 32, pp_thunk_skid_marks_fade, 'g' };
