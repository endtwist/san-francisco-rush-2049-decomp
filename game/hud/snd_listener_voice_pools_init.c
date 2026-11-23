/*
 * snd_listener_voice_pools_init — sets up the two record pools behind the HUD lists.
 *
 * Initialises four list heads (0x80146170, 0x80146188, 0x801461B0, 0x801461E8). With numA and numB both positive it allocates numA records of 60
 * bytes and numB of 44 bytes from the heap, marks each as free, links them into the lists at 0x80146170 and 0x801461B0, and stores the counts,
 * 1100 * arg2 (0x80139318), arg3 (0x8013C090) and the byte arg4 (0x801497E8).
 *
 * ROM: 0x800C84FC (572 bytes)
 * Native: the four list heads are the model's snd_listener_free_list, snd_listener_list, voice_entity_free_list and voice_entity_active_list; the listener records
 * (60 bytes, heap_800C84FC_320) and the voice records (44 bytes, heap_800C84FC_2816) are heap objects made over the block heap_alloc returns, and the list
 * routine still takes the head, the node and the head's first node as N64 addresses (registry call).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_sndnode.h"
#include "rom_calls.h"
u32 pp_heap_alloc(Heap *heap, u32 size);
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);

void pp_snd_listener_voice_pools_init(s32 numA, s32 numB, f32 arg2, f32 arg3, s32 arg4);

#define LIST_INIT(l) do { (l).indirect = 0; (l).doubly = 1; (l).head = 0; (l).tail = 0; (l).count = 0; } while (0)

void pp_snd_listener_voice_pools_init(s32 numA, s32 numB, f32 arg2, f32 arg3, s32 arg4)
{
    s32 i;
    u32 block;

    LIST_INIT(snd_listener_free_list);
    LIST_INIT(snd_listener_list);
    LIST_INIT(voice_entity_free_list);
    LIST_INIT(voice_entity_active_list);
    if (numA > 0 && numB > 0) {
        snd_buffers.listener_count = numA;
        block = (u32)pp_heap_alloc(NULL, (s32)((u32)snd_buffers.listener_count * 60u));
        snd_buffers.listener = (heap_800C84FC_320 *)nat_obj_at(NAT_SID_heap_800C84FC_320, block);
        pp_heap_block_use_count_adjust(nat_map_host(block), 0);
        for (i = 0; i < snd_buffers.listener_count; i++) {
            heap_800C84FC_320 *rec = (heap_800C84FC_320 *)nat_obj_at(NAT_SID_heap_800C84FC_320, block + (u32)i * 60u);

            rec->type = 1;
            rec->ready = 0;
            list_insert_before(nat_map_n64(&snd_listener_free_list), nat_map_n64(rec), snd_listener_free_list.head != NULL ? nat_map_n64(snd_listener_free_list.head) : 0);
        }
        snd_buffers.voice_manager_count = numB;
        block = (u32)pp_heap_alloc(NULL, (s32)((u32)snd_buffers.voice_manager_count * 44u));
        snd_buffers.voice_manager = (heap_800C84FC_2816 *)nat_obj_at(NAT_SID_heap_800C84FC_2816, block);
        pp_heap_block_use_count_adjust(nat_map_host(block), 0);
        for (i = 0; i < snd_buffers.voice_manager_count; i++) {
            heap_800C84FC_2816 *rec = (heap_800C84FC_2816 *)nat_obj_at(NAT_SID_heap_800C84FC_2816, block + (u32)i * 44u);

            rec->active = 1;
            rec->queued = 0;
            pp_list_insert_before((NatList *)&voice_entity_free_list, rec, voice_entity_free_list.head);
        }
        unk_80139318 = 1.1e3f * arg2;
        unk_8013C090 = arg3;
        unk_801497E8 = (u8)arg4;
    }
}

PPRet pp_thunk_snd_listener_voice_pools_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_listener_voice_pools_init((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.f, a[3].v.f, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_snd_listener_voice_pools_init = { "snd_listener_voice_pools_init", 0x800C84FCu, "iiffi", 'v', 32, pp_thunk_snd_listener_voice_pools_init, 'g' };
