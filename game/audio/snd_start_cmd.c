/*
 * snd_start_cmd — starts a sound effect with explicit parameters and returns its
 * handle.
 *
 * Same as snd_play except for the start parameters: x is clamped to 0..1
 * (volume), y and z to -1..1 (y is the pan; the sound thread copies x, y and z
 * to the node as +36, +40, +44). Under the command lock 0x80142728 it allocates
 * a node and a command block with opcode 2, fills them (see snd_play: index and
 * other keys, mode, value, state, byte table 0x8011F5CC), sends the block to the
 * queue 0x801427A8 and returns the node's handle.
 *
 * ROM: 0x800D5C90 (468 bytes)
 */
#include "pp_rt.h"

static u32 pp_snd_node_alloc(void);
u32 pp_snd_start_cmd(u32 index, u32 other, u32 value, u8 mode, f32 x, f32 y, f32 z);
static void pp_list_remove(u32 list, u32 object);
static void pp_list_insert_before(u32 list, u32 object, u32 before);

/* Takes a sound node from the free list and puts it at the head of the waiting list (ROM 0x80092278). */
static
u32 pp_snd_node_alloc(void)
{
    {
        u32 node = pp_ld_u32(0x80143FF8u + 8 /*List.head*/);
        if (node == 0)
            {
            }
        pp_st_u32(node + 12 /*Node68.tag*/, (pp_ld_u32(0x80110254u) << (pp_ld_u32(0x801460F8u) & 31)) | (pp_ld_u32(node + 12 /*Node68.tag*/) & pp_ld_u32(0x80146104u)));
        if (pp_ld_u32(0x80110254u) >= (~pp_ld_u32(0x80146104u) >> ((pp_ld_u32(0x801460F8u) + 1) & 31)))
            pp_st_u32(0x80110254u, 1);
        else
            ({ u32 _t1 = 0x80110254u; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 1; pp_st_u32(_t1, _n); _o; });
        pp_st_u32(node + 64 /*Node68.p64*/, 0);
        pp_st_f32(node + 36 /*Node68.f36*/, 0.0f);
        pp_st_f32(node + 40 /*Node68.f40*/, 0.0f);
        pp_st_f32(node + 44 /*Node68.f44*/, 0.0f);
        pp_st_f32(node + 32 /*Node68.f32*/, -1.0f);
        pp_st_f32(node + 48 /*Node68.f48*/, 1.0f);
        pp_list_remove(0x80143FF8u, node);
        pp_list_insert_before(0x80144C50u, node, pp_ld_u32(0x80144C50u + 8 /*List.head*/));
        pp_st_u32(node + 8 /*Node68.list*/, 0x80144C50u);
        return node;
    }
}

u32 pp_snd_start_cmd(u32 index, u32 other, u32 value, u8 mode, f32 x, f32 y, f32 z)
{
    {
        u32 object;
        u32 result;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        object = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
        pp_st_u8(object + 2 /*Object24.kind*/, 2);
        pp_st_u32(object + 4 /*Object24.value*/, value);
        pp_st_u32(object + 20 /*Object24.node*/, pp_snd_node_alloc());
        pp_st_s32(pp_ld_u32(object + 20 /*Object24.node*/) + 20 /*Node68.p20*/, 0);
        pp_st_u32(pp_ld_u32(object + 20 /*Object24.node*/) + 52 /*Node68.index*/, index);
        pp_st_u32(pp_ld_u32(object + 20 /*Object24.node*/) + 56 /*Node68.value*/, other);
        pp_st_u8(pp_ld_u32(object + 20 /*Object24.node*/) + 27 /*Node68.mode*/, mode);
        pp_st_s32(pp_ld_u32(object + 20 /*Object24.node*/) + 16 /*Node68.state*/, 1);
        pp_st_u8(pp_ld_u32(object + 20 /*Object24.node*/) + 24 /*Node68.flag*/, 0);
        pp_st_u8(pp_ld_u32(object + 20 /*Object24.node*/) + 26 /*Node68.live*/, 1);
        pp_st_u8(pp_ld_u32(object + 20 /*Object24.node*/) + 25 /*Node68.code*/, pp_ld_u8(0x8011F5CCu + index * 1u));
        pp_st_f32(object + 8 /*Object24.f8*/, x < 0.0f ? 0.0f : (1.0f < x ? 1.0f : x));
        pp_st_f32(object + 12 /*Object24.f12*/, y < -1.0f ? -1.0f : (1.0f < y ? 1.0f : y));
        pp_st_f32(object + 16 /*Object24.f16*/, z < -1.0f ? -1.0f : (1.0f < z ? 1.0f : z));
        result = pp_ld_u32(pp_ld_u32(object + 20 /*Object24.node*/) + 12 /*Node68.tag*/);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(object), pp_ai(0));
        return result;
    }
}

PPRet pp_thunk_snd_start_cmd(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_start_cmd(a[0].v.i, a[1].v.i, a[2].v.i, (u8)a[3].v.i, a[4].v.f, a[5].v.f, a[6].v.f);
    return r;
}
const PPPortInfo pp_info_snd_start_cmd = { "snd_start_cmd", 0x800D5C90u, "iiiifff", 'i', 32, pp_thunk_snd_start_cmd, 'g' };

/* Unlinks `object` from the list header `list` (head +8, tail +12, count +4, flag bytes +0 indirect and +1 doubly linked) and decrements the count (ROM 0x8009211C). */
static
void pp_list_remove(u32 list, u32 object)
{
    {
        u32 node;
        u32 current;
        u32 header;
        u32 next;
        if (object == 0)
            return;
        if (pp_ld_u8(list + 0 /*List.indirect*/))
            node = pp_ld_u32(object + 0 /*Link.next*/);
        else
            node = object;
        if (pp_ld_u8(list + 1 /*List.doubly*/))
            {
                if (pp_ld_u32(node + 0 /*Link.next*/))
                    {
                        if (pp_ld_u8(list + 0 /*List.indirect*/))
                            pp_st_u32(pp_ld_u32(pp_ld_u32(node + 0 /*Link.next*/) + 0 /*Link.next*/) + 4 /*Link.prev*/, pp_ld_u32(node + 4 /*Link.prev*/));
                        else
                            pp_st_u32(pp_ld_u32(node + 0 /*Link.next*/) + 4 /*Link.prev*/, pp_ld_u32(node + 4 /*Link.prev*/));
                    }
                else
                    pp_st_u32(list + 12 /*List.tail*/, pp_ld_u32(node + 4 /*Link.prev*/));
                if (pp_ld_u32(node + 4 /*Link.prev*/))
                    {
                        if (pp_ld_u8(list + 0 /*List.indirect*/))
                            pp_st_u32(pp_ld_u32(pp_ld_u32(node + 4 /*Link.prev*/) + 0 /*Link.next*/) + 0 /*Link.next*/, pp_ld_u32(node + 0 /*Link.next*/));
                        else
                            pp_st_u32(pp_ld_u32(node + 4 /*Link.prev*/) + 0 /*Link.next*/, pp_ld_u32(node + 0 /*Link.next*/));
                    }
                else
                    pp_st_u32(list + 8 /*List.head*/, pp_ld_u32(node + 0 /*Link.next*/));
            }
        else
            if (object == pp_ld_u32(list + 8 /*List.head*/))
                {
                    pp_st_u32(list + 8 /*List.head*/, pp_ld_u32(node + 0 /*Link.next*/));
                    if (pp_ld_u32(list + 8 /*List.head*/) == 0)
                        pp_st_u32(list + 12 /*List.tail*/, 0);
                }
            else
                if (pp_ld_u8(list + 0 /*List.indirect*/))
                    {
                        current = pp_ld_u32(list + 8 /*List.head*/);
                        while (current)
                            {
                                header = pp_ld_u32(current + 0 /*Link.next*/);
                                next = pp_ld_u32(header + 0 /*Link.next*/);
                                if (object == next)
                                    {
                                        pp_st_u32(header + 0 /*Link.next*/, pp_ld_u32(node + 0 /*Link.next*/));
                                        if (pp_ld_u32(node + 0 /*Link.next*/) == 0)
                                            pp_st_u32(list + 12 /*List.tail*/, current);
                                        break;
                                    }
                                current = next;
                            }
                    }
                else
                    {
                        current = pp_ld_u32(list + 8 /*List.head*/);
                        while (current)
                            {
                                header = pp_ld_u32(current + 0 /*Link.next*/);
                                if (object == header)
                                    {
                                        pp_st_u32(current + 0 /*Link.next*/, pp_ld_u32(node + 0 /*Link.next*/));
                                        if (pp_ld_u32(node + 0 /*Link.next*/) == 0)
                                            pp_st_u32(list + 12 /*List.tail*/, current);
                                        break;
                                    }
                                current = header;
                            }
                    }
        ({ u32 _t1 = list + 4 /*List.count*/; u32 _o = pp_ld_u32(_t1); u32 _n = _o - 1; pp_st_u32(_t1, _n); _o; });
    }
}

/* Links `object` into the list header `list` before node `before` and increments the count (ROM 0x80091FBC). */
static
void pp_list_insert_before(u32 list, u32 object, u32 before)
{
    {
        u32 node;
        u32 at;
        u32 current;
        u32 header;
        u32 next;
        if (object == 0)
            return;
        if (pp_ld_u8(list + 0 /*List.indirect*/))
            {
                node = pp_ld_u32(object + 0 /*Link.next*/);
                if (before)
                    at = pp_ld_u32(before + 0 /*Link.next*/);
                else
                    at = 0;
            }
        else
            {
                node = object;
                at = before;
            }
        if (before)
            {
                if (pp_ld_u8(list + 1 /*List.doubly*/))
                    {
                        if (pp_ld_u32(at + 4 /*Link.prev*/))
                            {
                                if (pp_ld_u8(list + 0 /*List.indirect*/))
                                    pp_st_u32(pp_ld_u32(pp_ld_u32(at + 4 /*Link.prev*/) + 0 /*Link.next*/) + 0 /*Link.next*/, object);
                                else
                                    pp_st_u32(pp_ld_u32(at + 4 /*Link.prev*/) + 0 /*Link.next*/, object);
                            }
                        else
                            pp_st_u32(list + 8 /*List.head*/, object);
                        pp_st_u32(node + 4 /*Link.prev*/, pp_ld_u32(at + 4 /*Link.prev*/));
                        pp_st_u32(at + 4 /*Link.prev*/, object);
                    }
                else
                    if (before == pp_ld_u32(list + 8 /*List.head*/))
                        pp_st_u32(list + 8 /*List.head*/, object);
                    else
                        if (pp_ld_u8(list + 0 /*List.indirect*/))
                            {
                                current = pp_ld_u32(list + 8 /*List.head*/);
                                while (current)
                                    {
                                        header = pp_ld_u32(current + 0 /*Link.next*/);
                                        next = pp_ld_u32(header + 0 /*Link.next*/);
                                        if (before == next)
                                            {
                                                pp_st_u32(header + 0 /*Link.next*/, object);
                                                next = pp_ld_u32(pp_ld_u32(current + 0 /*Link.next*/) + 0 /*Link.next*/);
                                            }
                                        current = next;
                                    }
                            }
                        else
                            {
                                current = pp_ld_u32(list + 8 /*List.head*/);
                                while (current)
                                    {
                                        header = pp_ld_u32(current + 0 /*Link.next*/);
                                        if (before == header)
                                            {
                                                pp_st_u32(current + 0 /*Link.next*/, object);
                                                header = object;
                                            }
                                        current = header;
                                    }
                            }
            }
        else
            {
                if (pp_ld_u8(list + 1 /*List.doubly*/))
                    pp_st_u32(node + 4 /*Link.prev*/, pp_ld_u32(list + 12 /*List.tail*/));
                if (pp_ld_u32(list + 12 /*List.tail*/))
                    {
                        if (pp_ld_u8(list + 0 /*List.indirect*/))
                            pp_st_u32(pp_ld_u32(pp_ld_u32(list + 12 /*List.tail*/) + 0 /*Link.next*/) + 0 /*Link.next*/, object);
                        else
                            pp_st_u32(pp_ld_u32(list + 12 /*List.tail*/) + 0 /*Link.next*/, object);
                    }
                else
                    pp_st_u32(list + 8 /*List.head*/, object);
                pp_st_u32(list + 12 /*List.tail*/, object);
            }
        pp_st_u32(node + 0 /*Link.next*/, before);
        ({ u32 _t1 = list + 4 /*List.count*/; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 1; pp_st_u32(_t1, _n); _o; });
    }
}
