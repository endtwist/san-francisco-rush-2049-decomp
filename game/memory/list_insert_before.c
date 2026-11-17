/*
 * list_insert_before — inserts an object into a list before a given entry.
 *
 * The list header has an indirect byte (+0), a doubly-linked byte (+1), a count
 * (+4), a head (+8) and a tail (+12). Each object's link record holds next
 * (+0) and, for doubly-linked lists, prev (+4); in an indirect list the
 * object's first word points at its link record instead. A null object is
 * ignored. With a non-null "before" the object goes in front of it (a
 * singly-linked list is scanned from the head to find the predecessor);
 * with before = 0 it is appended at the tail. The count is incremented.
 *
 * ROM: 0x80091FBC (352 bytes)
 */
#include "pp_rt.h"

void pp_list_insert_before(u32 list, u32 object, u32 before);

/* list_insert_before @ 0x80091FBC */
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

PPRet pp_thunk_list_insert_before(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_list_insert_before(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_list_insert_before = { "list_insert_before", 0x80091FBCu, "iii", 'v', 32, pp_thunk_list_insert_before, 'g' };
