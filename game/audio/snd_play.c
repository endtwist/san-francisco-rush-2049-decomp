/*
 * snd_play — starts a sound effect and returns its handle.
 *
 * Under the command lock 0x80142728 it allocates a sound node (snd_node_alloc)
 * and a command block with opcode 2 (start sound), then fills in the node: index
 * (+52) and other (+56) are the two keys used to find a duplicate, mode is the
 * byte at +27 that snd_priority_calc uses as the base priority, state is 1,
 * and the byte at +25 is copied from the per-sound table at 0x8011F5CC[index].
 * The command carries `value` at +4; the sound thread uses it to decide what
 * happens if a sound with the same index and other is already playing: 0 starts
 * regardless, 1 stops the old one first, 2 drops the new request. Volume is 1.0
 * and the second and third parameters 0.0 and -2.0. The block is sent to the
 * queue 0x801427A8 and the node's handle (its +12 tag) is returned.
 *
 * ROM: 0x80092360 (292 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

static u32 pp_snd_node_alloc(void);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
static void pp_list_remove(u32 list, u32 object);
static void pp_list_insert_before(u32 list, u32 object, u32 before);

/* Takes a sound node from the free list and puts it at the head of the waiting list (ROM 0x80092278). */
static
u32 pp_snd_node_alloc(void)
{
    {
        u32 node = LD(snd_free_list.head);
        if (node == 0)
            {
            }
        STR(heap_800992AC_5440, node, tag, (LD(snd_handle.source_serial) << (pp_ld_u32(0x801460F8u) & 31)) | (LDR(heap_800992AC_5440, node, tag) & pp_ld_u32(0x80146104u)));
        if (LD(snd_handle.source_serial) >= (~pp_ld_u32(0x80146104u) >> ((pp_ld_u32(0x801460F8u) + 1) & 31)))
            ST(snd_handle.source_serial, 1);
        else
            ({ u32 _t1 = 0x80110254u; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 1; pp_st_u32(_t1, _n); _o; });
        STR(heap_800992AC_5440, node, camera, 0);
        STR(heap_800992AC_5440, node, pos_x, 0.0f);
        STR(heap_800992AC_5440, node, pos_y, 0.0f);
        STR(heap_800992AC_5440, node, pos_z, 0.0f);
        STR(heap_800992AC_5440, node, start, -1.0f);
        STR(heap_800992AC_5440, node, pos_w, 1.0f);
        pp_list_remove(0x80143FF8u, node);
        pp_list_insert_before(0x80144C50u, node, LD(list2));
        STR(heap_800992AC_5440, node, owner_list, 0x80144C50u);
        return node;
    }
}

u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode)
{
    {
        u32 object;
        u32 result;
        rom_osRecvMesg(0x80142728u, 0, 1);
        object = snd_cmd_alloc();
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
        pp_st_f32(object + 8 /*Object24.f8*/, 1.0f);
        pp_st_f32(object + 12 /*Object24.f12*/, 0.0f);
        pp_st_f32(object + 16 /*Object24.f16*/, -2.0f);
        result = pp_ld_u32(pp_ld_u32(object + 20 /*Object24.node*/) + 12 /*Node68.tag*/);
        rom_osSendMesg(0x80142728u, 0, 0);
        rom_osSendMesg(0x801427A8u, object, 0);
        return result;
    }
}

PPRet pp_thunk_snd_play(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_play(a[0].v.i, a[1].v.i, a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_snd_play = { "snd_play", 0x80092360u, "iiii", 'i', 32, pp_thunk_snd_play, 'g' };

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
                if (LDR(heap_800992AC_5440, node, next_node))
                    {
                        if (pp_ld_u8(list + 0 /*List.indirect*/))
                            pp_st_u32(pp_ld_u32(LDR(heap_800992AC_5440, node, next_node) + 0 /*Link.next*/) + 4 /*Link.prev*/, LDR(heap_800992AC_5440, node, prev_node));
                        else
                            pp_st_u32(LDR(heap_800992AC_5440, node, next_node) + 4 /*Link.prev*/, LDR(heap_800992AC_5440, node, prev_node));
                    }
                else
                    pp_st_u32(list + 12 /*List.tail*/, LDR(heap_800992AC_5440, node, prev_node));
                if (LDR(heap_800992AC_5440, node, prev_node))
                    {
                        if (pp_ld_u8(list + 0 /*List.indirect*/))
                            pp_st_u32(pp_ld_u32(LDR(heap_800992AC_5440, node, prev_node) + 0 /*Link.next*/) + 0 /*Link.next*/, LDR(heap_800992AC_5440, node, next_node));
                        else
                            pp_st_u32(LDR(heap_800992AC_5440, node, prev_node) + 0 /*Link.next*/, LDR(heap_800992AC_5440, node, next_node));
                    }
                else
                    pp_st_u32(list + 8 /*List.head*/, LDR(heap_800992AC_5440, node, next_node));
            }
        else
            if (object == pp_ld_u32(list + 8 /*List.head*/))
                {
                    pp_st_u32(list + 8 /*List.head*/, LDR(heap_800992AC_5440, node, next_node));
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
                                        pp_st_u32(header + 0 /*Link.next*/, LDR(heap_800992AC_5440, node, next_node));
                                        if (LDR(heap_800992AC_5440, node, next_node) == 0)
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
                                        pp_st_u32(current + 0 /*Link.next*/, LDR(heap_800992AC_5440, node, next_node));
                                        if (LDR(heap_800992AC_5440, node, next_node) == 0)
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
                        if (LDR(heap_800992AC_5440, at, prev_node))
                            {
                                if (pp_ld_u8(list + 0 /*List.indirect*/))
                                    pp_st_u32(pp_ld_u32(LDR(heap_800992AC_5440, at, prev_node) + 0 /*Link.next*/) + 0 /*Link.next*/, object);
                                else
                                    pp_st_u32(LDR(heap_800992AC_5440, at, prev_node) + 0 /*Link.next*/, object);
                            }
                        else
                            pp_st_u32(list + 8 /*List.head*/, object);
                        pp_st_u32(node + 4 /*Link.prev*/, LDR(heap_800992AC_5440, at, prev_node));
                        STR(heap_800992AC_5440, at, prev_node, object);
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
