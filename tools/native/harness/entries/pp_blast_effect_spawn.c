/*
 * pp_blast_effect_spawn -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The source argument is an address in the caller's frame: with attach set a halfword (the car index), otherwise three floats (a position). The generated entry
 * cannot give a native pointer to a word of the caller's frame, so the entry reads the words through the address accessors into a local halfword or vector and
 * passes that; the function does not store the pointer or write through it.
 */
#include "../tools/native/harness/n64_thunk.h"

void pp_blast_effect_spawn(const void *src, s32 attach, f32 level, s32 cue);

static PPRet dc_thunk_pp_blast_effect_spawn(const PPArg *a)
{
    PPRet r;
    s16 car = 0;
    f32 pos[3] = { 0.0f, 0.0f, 0.0f };
    const void *src;

    memset(&r, 0, sizeof r);
    if (a[1].v.i != 0) {
        car = (s16)nt_rd16(a[0].v.i);
        src = &car;
    } else {
        u32 k;

        for (k = 0; k < 3; k++) {
            u32 bits = nt_rd32(a[0].v.i + 4u * k);

            memcpy(&pos[k], &bits, 4);
        }
        src = pos;
    }
    pp_blast_effect_spawn(src, (s32)a[1].v.i, a[2].v.f, (s32)a[3].v.i);
    return r;
}
const PPPortInfo dc_info_pp_blast_effect_spawn = { "blast_effect_spawn", 0x800AF06Cu, "iifi", 'v', 32, dc_thunk_pp_blast_effect_spawn, 'g' };
