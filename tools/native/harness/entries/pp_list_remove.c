/*
 * pp_list_remove -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The routine works on any list of the game: a header (flag bytes, count, head, tail) and records that begin with their two link words. The state
 * those addresses name is not typed that way for every list (heap blocks, pools of records without a model type), so the entry builds a graph of link
 * shadows for the call (native/nat_links.h): every record reachable through the link words from the head, the tail and the object is read into a
 * shadow whose two pointers point to other shadows, the routine runs on the shadows, and the link words that changed are written back.
 */
#include "native/types.h"
#include "native/nat_list.h"
#include "native/nat_links.h"

static PPRet dc_thunk_pp_list_remove(const PPArg *a)
{
    PPRet r;
    u32 la = a[0].v.i, w0 = nb_get_u32(la);
    NatList list;
    u32 head, tail;
    s32 count0;
    void *object;

    memset(&r, 0, sizeof r);
    list.indirect = (u8)(w0 >> 24);
    list.doubly = (u8)(w0 >> 16);
    count0 = list.count = (s32)nb_get_u32(la + 4);
    head = nb_get_u32(la + 8);
    tail = nb_get_u32(la + 12);
    list.head = lk_load(head, list.indirect != 0, list.indirect != 0);
    list.tail = lk_load(tail, list.indirect != 0, list.indirect != 0);
    object = lk_load(a[1].v.i, list.indirect != 0, list.indirect != 0);
    pp_list_remove(&list, object);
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
const PPPortInfo dc_info_pp_list_remove = { "list_remove", 0x8009211Cu, "ii", 'v', 32, dc_thunk_pp_list_remove, 'g' };
