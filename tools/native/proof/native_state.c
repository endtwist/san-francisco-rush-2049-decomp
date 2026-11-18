/*
 * native_state.c -- SCRATCH serializer for the three proof functions (harness/dc_iface.h).
 *
 * Import copies the mapped fields into the native globals and forgets the node and cell objects of the case before.
 * Nodes and cells are made on demand (n_tree_node / n_cell_s32) from the image kept at import, each with its N64
 * address, and written back on export. dc_native_patch (a callee's effect on the state, replayed mid-call) updates the
 * image and re-reads every live object.
 */
#include "dc_iface.h"
#include "native/native_state.h"
#include <stddef.h>
#include <stdlib.h>

NOrEnable n_or_enable[4];
NCarClock n_car_clock[6];
s32 n_time_offset; f32 n_race_clock, n_tick_len; s32 n_game_mode;

static u8 *im_r, *im_s;
static u8 *bytes(u32 a) { u32 p = a & 0x1FFFFFFFu; return p < GC_RDRAM_SIZE ? im_r + p : im_s + (p - GC_RDRAM_SIZE); }
static u32 rd(u32 a) { u8 *b = bytes(a); return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static void wr(u32 a, u32 v) { u8 *b = bytes(a); b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }
static f32 rdf(u32 a) { u32 u = rd(a); f32 f; memcpy(&f, &u, 4); return f; }
static void wrf(u32 a, f32 f) { u32 u; memcpy(&u, &f, 4); wr(a, u); }

#define MAXOBJ 256
static NTreeNode nodes[MAXOBJ]; static int nn;
typedef struct { u32 addr; s32 v; } Cell;
static Cell cells[MAXOBJ]; static int nc;

static void load_globals(void)
{
    for (int i = 0; i < 4; i++) n_or_enable[i].enabled = (s8)*bytes(0x80149B64u + (u32)i);
    n_time_offset = (s32)rd(0x80143FF4u); n_race_clock = rdf(0x801543CCu); n_tick_len = rdf(0x8002AFB8u); n_game_mode = (s32)rd(0x8014A110u);
    for (int i = 0; i < 6; i++) {
        u32 c = 0x8014A250u + (u32)i * 0x808u;
        n_car_clock[i].tick_offset = (s32)rd(c + 0x710); n_car_clock[i].clock = rdf(c + 0x714); n_car_clock[i].scale = rdf(c + 0x718);
    }
}
static void refresh_objects(void)
{
    for (int i = 0; i < nn; i++) { nodes[i].child = n_tree_node(rd(nodes[i].n64)); nodes[i].next = n_tree_node(rd(nodes[i].n64 + 4)); }
    for (int i = 0; i < nc; i++) cells[i].v = (s32)rd(cells[i].addr);
}
void dc_native_import(const u8 *rdram, const u8 *scratch)
{
    im_r = (u8 *)rdram; im_s = (u8 *)scratch; nn = nc = 0;
    load_globals();
}
void dc_native_export(u8 *rdram, u8 *scratch)
{
    u8 *keep_r = im_r, *keep_s = im_s;
    im_r = rdram; im_s = scratch;
    for (int i = 0; i < 4; i++) *bytes(0x80149B64u + (u32)i) = (u8)n_or_enable[i].enabled;
    wr(0x80143FF4u, (u32)n_time_offset); wrf(0x801543CCu, n_race_clock); wr(0x8014A110u, (u32)n_game_mode);
    for (int i = 0; i < 6; i++) {
        u32 c = 0x8014A250u + (u32)i * 0x808u;
        wr(c + 0x710, (u32)n_car_clock[i].tick_offset); wrf(c + 0x714, n_car_clock[i].clock); wrf(c + 0x718, n_car_clock[i].scale);
    }
    for (int i = 0; i < nn; i++) { wr(nodes[i].n64, n_tree_node_addr(nodes[i].child)); wr(nodes[i].n64 + 4, n_tree_node_addr(nodes[i].next)); }
    for (int i = 0; i < nc; i++) wr(cells[i].addr, (u32)cells[i].v);
    im_r = keep_r; im_s = keep_s;
}
const int dc_native_identity = 0;
void dc_native_patch(const u32 *phys, const u32 *val, int n)
{
    dc_native_export(im_r, im_s);                 /* what the function did so far goes to the image first */
    for (int i = 0; i < n; i++) wr(0x80000000u | phys[i], val[i]);
    load_globals(); refresh_objects();
}
NTreeNode *n_tree_node(u32 addr)
{
    if (!addr) return NULL;
    for (int i = 0; i < nn; i++) if (nodes[i].n64 == addr) return &nodes[i];
    if (nn == MAXOBJ) pp_fault("native_state: node table full", addr);
    NTreeNode *n = &nodes[nn++];
    n->n64 = addr;
    n->child = n_tree_node(rd(addr)); n->next = n_tree_node(rd(addr + 4));
    return n;
}
u32 n_tree_node_addr(const NTreeNode *n) { return n ? n->n64 : 0; }
s32 *n_cell_s32(u32 addr)
{
    for (int i = 0; i < nc; i++) if (cells[i].addr == addr) return &cells[i].v;
    if (nc == MAXOBJ) pp_fault("native_state: cell table full", addr);
    cells[nc].addr = addr; cells[nc].v = (s32)rd(addr);
    return &cells[nc++].v;
}
u32 n_cell_addr(const s32 *p) { return ((const Cell *)((const char *)p - offsetof(Cell, v)))->addr; }
