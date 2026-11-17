/*
 * list_remove — removes an object from a list.
 *
 * Uses the same list layout as list_insert_before (indirect and doubly-linked
 * bytes, count, head, tail). A null object is ignored. A doubly-linked list is
 * unlinked through the neighbours' prev and next words; a singly-linked list
 * is scanned from the head to find the predecessor. Head and tail are fixed up
 * and the count is decremented (even if a singly-linked scan did not find the
 * object).
 *
 * ROM: 0x8009211C (348 bytes)
 */
#include "pp_rt.h"

void pp_list_remove(u32 list, u32 object);

/* list_remove @ 0x8009211C */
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
        pp_st_u32(list + 4 /*List.count*/, pp_ld_u32(list + 4 /*List.count*/) - 1);
    }
}

PPRet pp_thunk_list_remove(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_list_remove(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_list_remove = { "list_remove", 0x8009211Cu, "ii", 'v', 32, pp_thunk_list_remove, 'g' };
