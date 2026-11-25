/*
 * pp_list_insert_before -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The routine works on any list of the game: a header (flag bytes, count, head, tail) and records that begin with their two link words. The entry
 * builds a graph of link shadows for the call (native/nat_links.h) from the head, the tail, the object and the record it goes before, runs the
 * routine on the shadows and writes back the link words that changed (see pp_list_remove).
 */
#include "native/types.h"
#include "native/nat_list.h"
#include "native/nat_links.h"

static PPRet dc_thunk_pp_list_insert_before(const PPArg *a)
{
    PPRet r;
    u32 la = a[0].v.i, w0 = nb_get_u32(la);
    NatList list;
    u32 head, tail;
    s32 count0;
    void *object, *before;

    memset(&r, 0, sizeof r);
    list.indirect = (u8)(w0 >> 24);
    list.doubly = (u8)(w0 >> 16);
    count0 = list.count = (s32)nb_get_u32(la + 4);
    head = nb_get_u32(la + 8);
    tail = nb_get_u32(la + 12);
    list.head = lk_load(head, list.indirect != 0, list.indirect != 0);
    list.tail = lk_load(tail, list.indirect != 0, list.indirect != 0);
    object = lk_load(a[1].v.i, list.indirect != 0, list.indirect != 0);
    before = lk_load(a[2].v.i, list.indirect != 0, list.indirect != 0);
    pp_list_insert_before(&list, object, before);
    lk_store();
    if (lk_n64(list.head) != head)
        nb_put_u32(la + 8, lk_n64(list.head));
    if (lk_n64(list.tail) != tail)
        nb_put_u32(la + 12, lk_n64(list.tail));
    if (list.count != count0)
        nb_put_u32(la + 4, (u32)list.count);
    lk_free();
    return r;
}
const PPPortInfo dc_info_pp_list_insert_before = { "list_insert_before", 0x80091FBCu, "iii", 'v', 32, dc_thunk_pp_list_insert_before, 'g' };
