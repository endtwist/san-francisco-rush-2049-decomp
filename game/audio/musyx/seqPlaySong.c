/*
 * seqPlaySong — MusyX sequencer: starts a song from a loaded sound group.
 *
 * Returns -1 unless the engine is running. Looks in the group stack for the
 * group named by `id` (it has to be a type 0 song group), finds the program
 * with `program_id` in its program list (132-byte records up to id 0xFFFF)
 * and starts the song data `stream` with that program and the two banks of
 * the group through seqStartPlay(), under the engine's interrupt lock unless
 * the caller holds it (`unlocked`). Returns the new sequence id.
 *
 * ROM: 0x8001558C (260 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "musyx_native.h"
#include "native/nat_seq.h"
#include "rom_calls.h"
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
u32 pp_seqStartPlay(const u8 *bank_a, const u8 *bank_b, const u8 *program, const u8 *data, const SequenceOptions *options);

s32 pp_seqPlaySong(u16 id, u16 program_id, const u8 *stream, const SequenceOptions *options, u8 unlocked);

/* seqPlaySong @ 0x8001558C. A group of the stack is the resource record sndPushGroup stored (id at +4, type at +6, the offsets of the two
 * banks and of the programs at +0x1C / +0x20 / +0x24, each counted from the end of the 8-byte head), read through the window of its
 * address. The song is started through seqStartPlay's registry entry with the addresses of the bank records, the program, the data
 * and the options. */
s32 pp_seqPlaySong(u16 id, u16 program_id, const u8 *stream, const SequenceOptions *options, u8 unlocked)
{
    s32 i;
    const u8 *resource;
    const u8 *bank_a;
    const u8 *bank_b;
    const u8 *program;
    s32 result;
    if (snd_engine.initialized) {
        for (i = 0; i < snd_group_stack.count; i++) {
            resource = mxr_from(nat_map_n64(NAT_AT(snd_group_slots, i).group));
            if (mxr_be16(resource + 4) == id) {
                if (mxr_be16(resource + 6) == 0) {
                    bank_a = resource + mxr_be32(resource + 0x1C) + 8;
                    bank_b = resource + mxr_be32(resource + 0x20) + 8;
                    program = resource + mxr_be32(resource + 0x24) + 8;
                    for (; mxr_be16(program) != 65535; program += 132) {
                        if (mxr_be16(program) == program_id) {
                            if (unlocked) {
                                result = pp_seqStartPlay(bank_a, bank_b, program, stream, options);
                            } else {
                                pp_hwDisableIrq();
                                result = pp_seqStartPlay(bank_a, bank_b, program, stream, options);
                                pp_hwEnableIrq();
                            }
                            return result;
                        }
                    }
                }
                return -1;
            }
        }
    }
    return -1;
}

PPRet pp_thunk_seqPlaySong(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_seqPlaySong((u16)a[0].v.i, (u16)a[1].v.i, mxr_ptr(a[2].v.i), nat_seq_options_view(a[3].v.i), (u8)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_seqPlaySong = { "seqPlaySong", 0x8001558Cu, "iiiii", 'i', 32, pp_thunk_seqPlaySong, 'g' };
