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

void pp_skid_marks_fade(void);

void pp_skid_marks_fade(void)
{
    {
        u32 p;
        u32 next;
        s32 count = 0;
        u32 amount;
        f32 rate;
        for (p = pp_ld_u32(0x80155220u + 20 /*VoiceLists.other*/); p; p = pp_ld_u32(p + 0 /*Voice.next*/))
            count++;
        p = pp_ld_u32(0x80155220u + 16 /*VoiceLists.active*/);
        while (p)
            {
                if (!pp_ld_s32(p + 32 /*Voice.enabled*/))
                    {
                        p = pp_ld_u32(p + 0 /*Voice.next*/);
                        continue;
                    }
                {
                    rate = (pp_ld_f32(0x8002EB90u) - pp_ld_f32(p + 8 /*Voice.start*/)) / (((f32)count + (f32)count) / 1.0e2f + 2.0f);
                    amount = pp_f2i_u32(rate * 255.0f + 63.0f);
                    if (amount < 255)
                        {
                            pp_st_u8(p + 28 /*Voice.bytes*/ + 3 * 1u, (u8)(255 - amount));
                            if (pp_ld_u8(p + 28 /*Voice.bytes*/ + 3 * 1u) > 192)
                                pp_st_u8(p + 28 /*Voice.bytes*/ + 3 * 1u, 192);
                            pp_call_v(0x8008C074u, "iiiiiii", "poly_record_set", 7, pp_ai((u32)pp_ld_s32(p + 12 /*Voice.handle*/)), pp_ai(4), pp_ai(0), pp_ai(0), pp_ai(p + 28 /*Voice.bytes*/), pp_ai(0), pp_ai(0));
                            p = pp_ld_u32(p + 0 /*Voice.next*/);
                        }
                    else
                        {
                            next = pp_ld_u32(p + 0 /*Voice.next*/);
                            pp_call_v(0x8008D0C0u, "i", "poly_record_free", 1, pp_ai((u32)pp_ld_s32(p + 12 /*Voice.handle*/)));
                            pp_call_v(0x800AFA84u, "ii", "pool_node_remove", 2, pp_ai(0x80155220u), pp_ai(p));
                            p = next;
                        }
                }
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
