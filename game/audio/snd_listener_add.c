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

u32 pp_snd_listener_add(u32 a, u32 b, u32 c, u32 d);

u32 pp_snd_listener_add(u32 a, u32 b, u32 c, u32 d)
{
    {
        u32 packet;
        u32 result;
        if (!pp_ld_u32(0x8011025Cu))
            return (u32)-1;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        packet = pp_ld_u32(0x80146170u + 8 /*List.head*/);
        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80146170u), pp_ai(packet + 0 /*Packet.link*/));
        pp_st_u8(packet + 8 /*Packet.type*/, 0);
        result = packet;
        pp_st_f32(packet + 12 /*Packet.a*/ + 0 /*Vec3.x*/, pp_ld_f32(a + 0 /*Vec3.x*/));
        pp_st_f32(packet + 12 /*Packet.a*/ + 4 /*Vec3.y*/, pp_ld_f32(a + 4 /*Vec3.y*/));
        pp_st_f32(packet + 12 /*Packet.a*/ + 8 /*Vec3.z*/, pp_ld_f32(a + 8 /*Vec3.z*/));
        pp_st_f32(packet + 24 /*Packet.b*/ + 0 /*Vec3.x*/, pp_ld_f32(b + 0 /*Vec3.x*/));
        pp_st_f32(packet + 24 /*Packet.b*/ + 4 /*Vec3.y*/, pp_ld_f32(b + 4 /*Vec3.y*/));
        pp_st_f32(packet + 24 /*Packet.b*/ + 8 /*Vec3.z*/, pp_ld_f32(b + 8 /*Vec3.z*/));
        pp_st_f32(packet + 36 /*Packet.c*/ + 0 /*Vec3.x*/, pp_ld_f32(c + 0 /*Vec3.x*/));
        pp_st_f32(packet + 36 /*Packet.c*/ + 4 /*Vec3.y*/, pp_ld_f32(c + 4 /*Vec3.y*/));
        pp_st_f32(packet + 36 /*Packet.c*/ + 8 /*Vec3.z*/, pp_ld_f32(c + 8 /*Vec3.z*/));
        pp_st_f32(packet + 48 /*Packet.d*/ + 0 /*Vec3.x*/, pp_ld_f32(d + 0 /*Vec3.x*/));
        pp_st_f32(packet + 48 /*Packet.d*/ + 4 /*Vec3.y*/, pp_ld_f32(d + 4 /*Vec3.y*/));
        pp_st_f32(packet + 48 /*Packet.d*/ + 8 /*Vec3.z*/, pp_ld_f32(d + 8 /*Vec3.z*/));
        pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80146188u), pp_ai(packet + 0 /*Packet.link*/), pp_ai(pp_ld_u32(0x80146188u + 8 /*List.head*/)));
        pp_st_u8(packet + 9 /*Packet.ready*/, 1);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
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
