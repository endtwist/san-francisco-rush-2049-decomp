/*
 * snd_node_free — returns a sound-source entity to its free list.
 *
 * Masks the entity's word at +12 with the u32 at 0x80146104 and clears +16. If
 * the word at +20 is 1 and an owner entity is stored at +64, the owner is taken
 * off list 0x801461E8 if its byte +9 is set (and that byte cleared), pushed on
 * the front of list 0x801461B0 with byte +8 = 1, and +64 is cleared. If the
 * byte at +26 is 0, the entity is unlinked from the list recorded at +8 and
 * pushed on the front of list 0x80143FF8, which is recorded there.
 *
 * list_insert_before and list_remove (static copies) are the game's list
 * primitives: lists have an indirect flag (byte 0), a doubly-linked flag (byte
 * 1), a count (+4), a head (+8) and a tail (+12). Insert places an object
 * before a given one, or appends it when none is given.
 *
 * ROM: 0x80095800 (184 bytes)
 * ROM: 0x80091FBC (352 bytes)  list_insert_before
 * ROM: 0x8009211C (348 bytes)  list_remove
 */
#include "pp_rt.h"
#include "state.h"
#include "records.h"

static void pp_list_insert_before(u32 list, u32 object, u32 before);
static void pp_list_remove(u32 list, u32 object);
void pp_snd_node_free(u32 effect);

static void pp_list_insert_before(u32 list, u32 object, u32 before)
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

static void pp_list_remove(u32 list, u32 object)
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

void pp_snd_node_free(u32 effect)
{
    {
        u32 owner;
        ({ u32 _t1 = effect + 12 * 1u; STR(heap_800992AC_5440, _t1, next_node, LDR(heap_800992AC_5440, _t1, next_node) & pp_ld_u32(0x80146104u)); });
        pp_st_s32(effect + 16 * 1u, 0);
        if (pp_ld_s32(effect + 20 * 1u) == 1)
            {
                owner = pp_ld_u32(effect + 64 * 1u);
                if (owner)
                    {
                        if (pp_ld_s8(owner + 9 * 1u))
                            {
                                pp_list_remove(0x801461E8u, owner);
                                pp_st_s8(owner + 9 * 1u, 0);
                            }
                        pp_list_insert_before(0x801461B0u, owner, LD(voice_entity_free_list.head));
                        pp_st_s8(owner + 8 * 1u, 1);
                        pp_st_u32(effect + 64 * 1u, 0);
                    }
            }
        if (!pp_ld_u8(effect + 26 * 1u))
            {
                pp_list_remove(pp_ld_u32(effect + 8 * 1u), effect);
                pp_list_insert_before(0x80143FF8u, effect, LD(snd_free_list.head));
                pp_st_u32(effect + 8 * 1u, 0x80143FF8u);
            }
    }
}

PPRet pp_thunk_snd_node_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_node_free(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_node_free = { "snd_node_free", 0x80095800u, "i", 'v', 32, pp_thunk_snd_node_free, 'g' };
