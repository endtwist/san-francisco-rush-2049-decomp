/*
 * snd_listener_voice_pools_init — sets up the two record pools behind the HUD lists.
 *
 * Initialises four list heads (0x80146170, 0x80146188, 0x801461B0, 0x801461E8). With numA and numB both positive it allocates numA records of 60
 * bytes and numB of 44 bytes from the heap, marks each as free, links them into the lists at 0x80146170 and 0x801461B0, and stores the counts,
 * 1100 * arg2 (0x80139318), arg3 (0x8013C090) and the byte arg4 (0x801497E8).
 *
 * ROM: 0x800C84FC (572 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void pp_list_head_clear(u32 list);
static void pp_list_init(u32 list, s8 indirect, s8 doubly);
void pp_snd_listener_voice_pools_init(s32 numA, s32 numB, f32 arg2, f32 arg3, s32 arg4);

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

void pp_snd_listener_voice_pools_init(s32 numA, s32 numB, f32 arg2, f32 arg3, s32 arg4)
{
    {
        s32 i;
        pp_list_init(0x80146170u, 0, 1);
        pp_list_init(0x80146188u, 0, 1);
        pp_list_init(0x801461B0u, 0, 1);
        pp_list_init(0x801461E8u, 0, 1);
        if (numA > 0 && numB > 0)
            {
                ST(snd_buffers.listener_count, numA);
                pp_st_u32(0x8011025Cu, heap_alloc(0, (s32)((u32)LD(snd_buffers.listener_count) * 60u)));
                heap_block_use_count_adjust(LD(snd_buffers.listener), 0);
                for (i = 0; i < LD(snd_buffers.listener_count); i++)
                    {
                        pp_st_s8(LD(snd_buffers.listener) + (u32)i * 60u + 8 /*.unk8*/, 1);
                        pp_st_s8(LD(snd_buffers.listener) + (u32)i * 60u + 9 /*.unk9*/, 0);
                        list_insert_before(0x80146170u, LD(snd_buffers.listener) + (u32)i * 60u + 0 /*.link*/, LD(snd_listener_free_list.head));
                    }
                ST(snd_buffers.voice_manager_count, numB);
                pp_st_u32(0x80110260u, heap_alloc(0, (s32)((u32)LD(snd_buffers.voice_manager_count) * 44u)));
                heap_block_use_count_adjust(LD(snd_buffers.voice_manager), 0);
                for (i = 0; i < LD(snd_buffers.voice_manager_count); i++)
                    {
                        pp_st_s8(LD(snd_buffers.voice_manager) + (u32)i * 44u + 8 /*.unk8*/, 1);
                        pp_st_s8(LD(snd_buffers.voice_manager) + (u32)i * 44u + 9 /*.unk9*/, 0);
                        list_insert_before(0x801461B0u, LD(snd_buffers.voice_manager) + (u32)i * 44u + 0 /*.link*/, LD(voice_entity_free_list.head));
                    }
                pp_st_f32(0x80139318u, 1.1e3f * arg2);
                pp_st_f32(0x8013C090u, arg3);
                pp_st_u8(0x801497E8u, (u8)arg4);
            }
    }
}

PPRet pp_thunk_snd_listener_voice_pools_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_listener_voice_pools_init((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.f, a[3].v.f, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_snd_listener_voice_pools_init = { "snd_listener_voice_pools_init", 0x800C84FCu, "iiffi", 'v', 32, pp_thunk_snd_listener_voice_pools_init, 'g' };
