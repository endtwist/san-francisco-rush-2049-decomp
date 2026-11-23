/*
 * gate_table_load — copies the checkpoint header, resets section state.
 *
 * Copies the checkpoint header of the track blob (a short header and ten checkpoint sections) into cp_hdr and the checkpoints. The three
 * selected section fields (loop, finish, arming) start at -1 and start_time is set to 90. Over the sections (count in the header) the first one
 * with flag bit 4 becomes the loop checkpoint, bit 1 the finish and bit 2 the arming one. Every section's crossing cells are cleared and both
 * of its timers are set to 45. A selection still negative afterwards becomes 0.
 *
 * ROM: 0x800BADE0 (388 bytes)
 * The copy decodes each member of the header and of the ten sections from the blob (track_blob.h); the first four header halfwords are
 * overwritten right after the copy, so only the count is read from them.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "track_blob.h"

void pp_gate_table_load(void);

#define CHECKPOINT_HEADER_SIZE 12
#define CHECKPOINT_SIZE 80
#define CHECKPOINT_COUNT 10

/* one section of the blob (CHECKPOINT_SIZE bytes of big-endian fields) into checkpoints[i] and its cells */
static void checkpoint_load(s32 i, u32 at)
{
    Checkpoint *c = &checkpoints[i];
    s32 j;

    for (j = 0; j < 3; j++) {
        c->pos[j] = track_blob_f32(at + 0x00 + (u32)j * 4u);
        c->normal[j] = track_blob_f32(at + 0x0C + (u32)j * 4u);
    }
    c->radius2 = (s32)track_blob_u32(at + 0x18);
    c->flags = track_blob_s16(at + 0x1C);
    c->timer_a = track_blob_s16(at + 0x1E);
    c->timer_b = track_blob_s16(at + 0x20);
    c->node = track_blob_s16(at + 0x22);
    c->first_point_24_ = track_blob_s16(at + 0x24);
    for (j = 0; j < 3; j++)
        c->first_point_alt[j] = track_blob_s16(at + 0x26 + (u32)j * 2u);
    c->second_point = track_blob_s16(at + 0x2C);
    for (j = 0; j < 4; j++)
        c->second_point_rest[j] = track_blob_s16(at + 0x2E + (u32)j * 2u);
    c->index = track_blob_s16(at + 0x36);
    for (j = 0; j < 9; j++)
        checkpoint_cells_tail[i].cell[j] = track_blob_s16(at + 0x38 + (u32)j * 2u);
    c->tail_bytes[0] = track_blob_u8(at + 0x4A);
    c->tail_bytes[1] = track_blob_u8(at + 0x4B);
    c->seglen = track_blob_f32(at + 0x4C);
}

/* The 20 s16 crossing cells of a section: the model holds the first eleven as Checkpoint members and the rest in checkpoint_cells_tail. */
static void checkpoint_cells_clear(s32 i)
{
    Checkpoint *c = &NAT_AT(checkpoints, i);
    s32 j;
    c->node = 0;
    c->first_point_24_ = 0;
    for (j = 0; j < 3; j++)
        c->first_point_alt[j] = 0;
    c->second_point = 0;
    for (j = 0; j < 4; j++)
        c->second_point_rest[j] = 0;
    c->index = 0;
    for (j = 0; j < 9; j++)
        checkpoint_cells_tail[i].cell[j] = 0;
}

void pp_gate_table_load(void)
{
    s16 i;
    cp_hdr.count = track_blob_s16(track_blob + 8);
    checkpoint_header_bytes.first_byte = track_blob_u8(track_blob + 10);
    checkpoint_header_bytes.second_byte = track_blob_u8(track_blob + 11);
    for (i = 0; i < CHECKPOINT_COUNT; i++)
        checkpoint_load(i, track_blob + CHECKPOINT_HEADER_SIZE + (u32)i * CHECKPOINT_SIZE);
    cp_hdr.arming_checkpoint = -1;
    cp_hdr.loop_checkpoint = cp_hdr.arming_checkpoint;
    cp_hdr.finish_checkpoint = cp_hdr.loop_checkpoint;
    cp_hdr.start_time = 90;
    for (i = 0; i < cp_hdr.count; i++) {
        if (cp_hdr.finish_checkpoint < 0 && (checkpoints[i].flags & 1))
            cp_hdr.finish_checkpoint = i;
        if (cp_hdr.loop_checkpoint < 0 && (checkpoints[i].flags & 4))
            cp_hdr.loop_checkpoint = i;
        if (cp_hdr.arming_checkpoint < 0 && (checkpoints[i].flags & 2))
            cp_hdr.arming_checkpoint = i;
        checkpoint_cells_clear(i);
        checkpoints[i].timer_b = 45;
        checkpoints[i].timer_a = checkpoints[i].timer_b;
    }
    if (cp_hdr.finish_checkpoint < 0)
        cp_hdr.finish_checkpoint = 0;
    if (cp_hdr.loop_checkpoint < 0)
        cp_hdr.loop_checkpoint = 0;
    if (cp_hdr.arming_checkpoint < 0)
        cp_hdr.arming_checkpoint = 0;
}
