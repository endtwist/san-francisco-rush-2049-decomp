/*
 * snd_listener_add — adds a 3D-sound listener and returns its node.
 *
 * Returns -1 if the word at 0x8011025C is zero. Otherwise, under the command
 * lock 0x80142728, it takes the first node of the free list 0x80146170, sets its
 * type (+8) to 0, copies the four 3-float vectors a, b, c, d into +12, +24, +36
 * and +48, links it before the head of the listener list 0x80146188, sets its
 * ready flag (+9) and returns the node.
 *
 * ROM: 0x800D63EC (324 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

u32 pp_snd_listener_add(u32 a, u32 b, u32 c, u32 d);

u32 pp_snd_listener_add(u32 a, u32 b, u32 c, u32 d)
{
    {
        u32 packet;
        u32 result;
        if (!LD(snd_buffers.listener))
            return (u32)-1;
        rom_osRecvMesg(0x80142728u, 0, 1);
        packet = LD(snd_listener_free_list.head);
        list_remove(0x80146170u, packet + 0 /*Packet.link*/);
        STR(heap_800C84FC_320, packet, type, 0);
        result = packet;
        STR(heap_800C84FC_320, packet, a_x, LDR(unk_801141B0, a, x));
        STR(heap_800C84FC_320, packet, a_y, LDR(unk_801141B0, a, y));
        STR(heap_800C84FC_320, packet, a_z, LDR(unk_801141B0, a, z));
        pp_st_f32(packet + 24 /*Packet.b*/ + 0 /*Vec3.x*/, LDR(unk_801141B0, b, x));
        STR(heap_800C84FC_320, packet, b_y, LDR(unk_801141B0, b, y));
        STR(heap_800C84FC_320, packet, b_z, LDR(unk_801141B0, b, z));
        STR(heap_800C84FC_320, packet, c_x, LDR(unk_801141A4, c, x));
        STR(heap_800C84FC_320, packet, c_y, LDR(unk_801141A4, c, y));
        STR(heap_800C84FC_320, packet, c_z, LDR(unk_801141A4, c, z));
        STR(heap_800C84FC_320, packet, d_x, pp_ld_f32(d + 0 /*Vec3.x*/));
        STR(heap_800C84FC_320, packet, d_y, pp_ld_f32(d + 4 /*Vec3.y*/));
        STR(heap_800C84FC_320, packet, d_z, pp_ld_f32(d + 8 /*Vec3.z*/));
        list_insert_before(0x80146188u, packet + 0 /*Packet.link*/, LD(snd_listener_list.head));
        STR(heap_800C84FC_320, packet, ready, 1);
        rom_osSendMesg(0x80142728u, 0, 0);
        return result;
    }
}

PPRet pp_thunk_snd_listener_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_listener_add(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_snd_listener_add = { "snd_listener_add", 0x800D63ECu, "iiii", 'i', 32, pp_thunk_snd_listener_add, 'g' };
