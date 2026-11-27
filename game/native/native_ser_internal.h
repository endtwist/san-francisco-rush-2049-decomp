/*
 * native_ser_internal.h -- the serializer's internals that its two halves share: native_ser.c (the import / export of a memory image, the
 * address map, heap objects and foreign runs) and the live memory view of the test and export programs (tools/native/harness/nat_live_view.c:
 * the native state as the game's memory, the stack cells and the pseudo addresses of locals). Nothing else includes it.
 */
#ifndef NATIVE_SER_INTERNAL_H
#define NATIVE_SER_INTERNAL_H
#include "native/nat.h"

#define PHYS(a) ((a) & 0x1FFFFFFFu)
#define RDRAM_MAX NAT_RDRAM_BYTES

static inline u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }
static inline u32 be32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static inline u64 be64(const u8 *p) { return (u64)be32(p) << 32 | be32(p + 4); }
static inline void pb16(u8 *p, u16 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }
static inline void pb32(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
static inline void pb64(u8 *p, u64 v) { pb32(p, (u32)(v >> 32)); pb32(p + 4, (u32)v); }
/* the N64 bytes of a member (all its elements) from its first byte to the end of its last */
static inline u32 member_span(const NatMember *m) { return m->kind == NAT_BYTES ? m->count : (m->count - 1) * m->es + m->width; }
static inline int ptrlike(u8 kind) { return kind == NAT_PTR || kind == NAT_FN; }
static inline size_t host_size_of(const NatMember *m) { return ptrlike(m->kind) ? sizeof(void *) : (m->kind == NAT_BYTES ? 1 : m->width); }

/* the root tables: per root the elements inside the console memory, the prefix maximum of the end address (roots are sorted by base), the end of root i */
extern u32 *nat_ser_eff_count;
extern u32 *nat_ser_hi_prefix;
u32 nat_ser_root_end(unsigned i);
void nat_ser_init_tables(void);

/* heap objects, sorted by N64 address; bytes: the bytes the record holds (nat_obj_new_bytes), 0 = its whole span. An object is `count` records of
 * struct sid, `stride` N64 bytes apart (a record array: nat_heap_alloc_records, an array type the import finds at a block's payload), whose native
 * records are contiguous at host; a single record has count 1. owned: the host is the caller's (nat_record_add), not the serializer's arena */
typedef struct { u32 n64; u32 size; s32 sid; void *host; u32 bytes; u32 count; u32 stride; u8 owned; } NatObj;
extern NatObj *nat_ser_obj;
extern u32 nat_ser_nobj;
/* the image: the copy of the last nat_import (harness), or the attached image (the live view's residue) */
extern u8 *nat_ser_snap;

/* foreign runs (nat_foreign_add); map / local: what is "map" / "local". nat_ser_fdata: the indices of the entries that hold bytes, ascending */
typedef struct { u32 n64, size; void *host; u32 host_size, elem_n64, elem_host; const char *what; u8 map, local; } NatForeign;
extern NatForeign *nat_ser_for;
extern u32 nat_ser_nfor;
extern u32 *nat_ser_fdata;
extern u32 nat_ser_nfdata;
const NatForeign *nat_ser_foreign_find_data(u32 phys);
const NatForeign *nat_ser_foreign_find_n64(u32 phys);
int nat_ser_fdata_overlaps(u32 phys, u32 len);

/* the member element that holds byte `pa`: its native storage, N64 start address, kind and width */
typedef struct { u8 *host; const NatMember *m; u32 start; u8 kind, width; u32 count; } NatHome;
int nat_ser_find_home(u32 pa, NatHome *h);
u8 nat_ser_peek_byte(u32 pa);
void nat_ser_patch_byte(u32 pa, u8 val);

/* the host pointer of a pointer-like member's N64 word and back */
void *nat_ser_import_word(const NatMember *m, u32 v, int typed);
void *nat_ser_import_ptr_typed(u32 v, s32 target);
u32 nat_ser_export_word(const NatMember *m, const void *p);
void nat_ser_import_roots(const u8 *img);
extern u32 nat_ser_peek_misses;     /* nat_map_peek: pointers that had no address */

/* The live view's side, called by native_ser.c through this table. NULL where no live view is linked (the game); the live view
 * (tools/native/harness/nat_live_view.c) sets it when a test imports a stack image or attaches the state. nat_ser_attached: the native state is the
 * game's memory, the image its residue. */
typedef struct NatSerLive {
    u32 (*r32)(u32 a);                          /* nat_peek_u32 / nat_poke_u32 on the attached state */
    void (*w32)(u32 a, u32 v);
    int (*cell_n64)(const void *p, u32 *n64);    /* the address of a pointer to a stack cell */
    u32 (*alias_n64)(const void *p);             /* the pseudo address of a host pointer that is no object */
    u32 (*alias_peek)(const void *p);            /* the same in peek mode (nat_map_peek): an alias made earlier, else 0 */
    u8 (*stack_byte)(u32 pa);                    /* a byte of the emulated stack */
    void (*own_mark)(u32 pa, u32 len);           /* an object claims [pa, pa + len) */
    int (*owns)(u32 pa, u32 len);                /* a member or object may hold a word of [pa, pa + len) */
    void (*stack_word_set)(u32 pa, u32 v);       /* nat_patch_words: a word of the emulated stack */
} NatSerLive;
extern const NatSerLive *nat_ser_live;
extern int nat_ser_attached;

#endif
