/*
 * voices_init — sets up the voice system for a number of voices.
 *
 * Initialises the request lists 0x80146160 and 0x80146138 (both doubly
 * linked), stores the count at 0x801460F4 and 0x80144DB8, allocates and
 * clears the voice table (count entries of 24 bytes, pointer at
 * 0x80144C48) and a pool of 3 * count 32-byte request nodes (pointer at
 * 0x80146100) from the heap, and links every pool node into the free list
 * 0x80146138. Also clears five words at 0x801460C8 and the stop-pending
 * byte 0x8011028C, and sets the voice-system-running byte 0x80110284.
 * The static helpers are list_init (set indirect/doubly bytes, then clear)
 * and list_head_clear (ROM 0x800A370C: head, tail and count to 0).
 *
 * ROM: 0x800A4CB8 (408 bytes)
 */
#include "pp_rt.h"

static void pp_list_head_clear(u32 list);
static void pp_list_init(u32 list, s8 indirect, s8 doubly);
void pp_voices_init(s32 count);

static
void pp_list_head_clear(u32 list)
{
    {
        pp_st_u32(list + 8 /*List.head*/, 0);
        pp_st_u32(list + 12 /*List.tail*/, 0);
        pp_st_u32(list + 4 /*List.count*/, 0);
    }
}

static
void pp_list_init(u32 list, s8 indirect, s8 doubly)
{
    {
        pp_st_u8(list + 0 /*List.indirect*/, (u8)indirect);
        pp_st_u8(list + 1 /*List.doubly*/, (u8)doubly);
        pp_list_head_clear(list);
    }
}

void pp_voices_init(s32 count)
{
    {
        s32 i;
        s32 n;
        pp_list_init(0x80146160u, 0, 1);
        if (count == 0)
            {
            }
        pp_st_s32(0x801460F4u, count);
        pp_list_init(0x80146138u, 0, 1);
        pp_st_u32(0x80144C48u, pp_call_i(0x80097470u, "ii", "heap_alloc", 2, pp_ai(0), pp_ai((u32)(s32)((u32)pp_ld_s32(0x801460F4u) * 24u))));
        pp_call_v(0x800962D4u, "ii", "heap_block_use_count_adjust", 2, pp_ai(pp_ld_u32(0x80144C48u)), pp_ai(0));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(pp_ld_u32(0x80144C48u)), pp_ai(0), pp_ai((u32)pp_ld_s32(0x801460F4u) * 24u));
        n = count * 3;
        pp_st_u32(0x80146100u, pp_call_i(0x80097470u, "ii", "heap_alloc", 2, pp_ai(0), pp_ai((u32)(s32)((u32)n * 32u))));
        pp_call_v(0x800962D4u, "ii", "heap_block_use_count_adjust", 2, pp_ai(pp_ld_u32(0x80146100u)), pp_ai(0));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(pp_ld_u32(0x80146100u)), pp_ai(0), pp_ai((u32)n * 32u));
        for (i = 0; i < n; i++)
            {
                pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80146138u), pp_ai(pp_ld_u32(0x80146100u) + (u32)i * 32u + 0 /*.link*/), pp_ai(pp_ld_u32(0x80146138u + 8 /*List.head*/)));
            }
        pp_st_s32(0x80144DB8u, count);
        for (i = 0; i < 5; i++)
            {
                pp_st_s32(0x801460C8u + (u32)i * 4u, 0);
            }
        pp_st_s8(0x8011028Cu, 0);
        pp_st_s8(0x80110284u, 1);
    }
}

PPRet pp_thunk_voices_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voices_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voices_init = { "voices_init", 0x800A4CB8u, "i", 'v', 32, pp_thunk_voices_init, 'g' };
