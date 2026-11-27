/* tools/native/gfx_origins_stub.c -- the GPU boundary's origins (game/native/nat_res_typed.c gfx_origin_of / gfx_object_at) for the core tests (core_tests.sh)
 * that link the record codec (game/native/nat_records.c) without the resource loaders and the frame blocks: a place of the layout table or of a foreign
 * run has its origin, nothing else does. */
#include "native/nat.h"
#include "native/nat_gbi.h"

int gfx_origin_of(const void *p, u32 *word)
{
    if (p == NULL) {
        *word = 0;
        return 1;
    }
    return nat_root_origin(p, word) || nat_foreign_origin(p, word);
}

void *gfx_object_at(u32 word)
{
    void *p = nat_root_place(word);
    return p != NULL ? p : nat_foreign_host(word);
}
