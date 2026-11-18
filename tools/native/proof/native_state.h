/*
 * native_state.h -- SCRATCH proof for tools/native/diffcheck (not part of game/): the native state of the
 * three hand-converted functions, with the serializer of harness/dc_iface.h in native_state.c.
 *
 * Native state here: plain C globals and structs, real pointers for the tree nodes and the counter cell.
 * The native Car is the three fields race_clock_preset uses, not the full 0x808-byte record; the serializer maps
 * exactly those fields and leaves every other byte of the image alone (the dc_iface.h contract).
 */
#ifndef NATIVE_STATE_H
#define NATIVE_STATE_H
#include "pp_rt.h"

typedef struct { s8 enabled; } NOrEnable;                    /* 0x80149B64, 4 x 1 byte */
extern NOrEnable n_or_enable[4];

typedef struct { s32 tick_offset; f32 clock; f32 scale; } NCarClock;   /* Car +0x710 / +0x714 / +0x718 */
extern NCarClock n_car_clock[6];                             /* 0x8014A250, stride 0x808 */
extern s32 n_time_offset;                                    /* 0x80143FF4 */
extern f32 n_race_clock;                                     /* 0x801543CC */
extern f32 n_tick_len;                                       /* 0x8002AFB8 */
extern s32 n_game_mode;                                      /* 0x8014A110 */

typedef struct NTreeNode { u32 n64; struct NTreeNode *child, *next; } NTreeNode;   /* heap node: child +0, next +4 */
NTreeNode *n_tree_node(u32 addr);                            /* native object of the node at this N64 address (NULL for 0) */
u32 n_tree_node_addr(const NTreeNode *n);
s32 *n_cell_s32(u32 addr);                                   /* native word at this N64 address, as a real pointer */
u32 n_cell_addr(const s32 *p);
#endif
