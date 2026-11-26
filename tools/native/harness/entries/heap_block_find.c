/*
 * heap_block_find -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The heap argument is the record at that address; its handle tables are made records before the payload argument is read (a payload that is a handle
 * is then the slot: native/nat_heap.h), as the game's heap has them from heap_init on.
 */
#include "native/nat_heap.h"

Block *heap_block_find(Heap *heap, const void *payload, s32 tag);
void dc_heap_tables_make(Heap *h);   /* state_native.c */

static PPRet dc_thunk_heap_block_find(const PPArg *a)
{
    PPRet r;
    Heap *heap;

    memset(&r, 0, sizeof r);
    dc_begin();
    heap = (Heap *)dc_arg_struct(NAT_SID_Heap, a[0].v.i);
    if (heap != NULL)
        dc_heap_tables_make(heap);
    r.i = dc_ret_ptr(heap_block_find(heap, dc_arg_struct(-1, a[1].v.i), (s32)a[2].v.i));
    dc_end();
    return r;
}
const PPPortInfo dc_info_heap_block_find = { "heap_block_find", 0x80095EF4u, "iii", 'i', 32, dc_thunk_heap_block_find, 'g' };
