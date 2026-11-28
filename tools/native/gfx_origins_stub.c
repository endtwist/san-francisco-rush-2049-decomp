/* tools/native/gfx_origins_stub.c -- the GPU boundary's origins (game/native/res_typed.c gfx_origin_of / gfx_object_at) for the core tests (core_tests.sh)
 * that link the record codec (game/native/records.c) without the resource loaders and the frame blocks: a place of the layout table or of a foreign
 * run has its origin, nothing else does. */
#include "native/layout.h"
#include "native/gbi.h"

int gfx_origin_of(const void *p, u32 *word)
{
    if (p == NULL) {
        *word = 0;
        return 1;
    }
    return n64_root_origin(p, word) || n64_foreign_origin(p, word);
}

void *gfx_object_at(u32 word)
{
    void *p = root_place(word);
    return p != NULL ? p : foreign_host(word);
}
