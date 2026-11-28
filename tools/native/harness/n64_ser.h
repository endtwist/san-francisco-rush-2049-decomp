/*
 * n64_ser.h -- the serializer between an RDRAM image and the native state, and its address map (tools/native/harness/n64_ser.c): test and export code.
 *
 *   n64_import(rdram)   image -> native: every mapped field of every global block and of every heap object
 *   n64_export(rdram)   native -> image: writes the bytes of every mapped field and leaves every other byte as it is
 *
 * Pointers: import resolves the N64 address through the address map (n64_map_host): a pointer to a global block or to a heap object at a member boundary
 * becomes a pointer to that member; any other value (zero aside) becomes a token, so export gives the same word back. Linking n64_ser.c sets
 * n64_ser_hooks (native/layout.h): the game's registrations of heap records and arenas then reach the object table here.
 * The live memory view and the stack cells are tools/native/harness/n64_live_view.c.
 */
#ifndef N64_SER_H
#define N64_SER_H
#include "native/layout.h"

/* ---- serializer */
void n64_reset(void);                         /* drop the heap objects and tokens of the last import; zero nothing else */
void n64_import(const u8 *rdram);             /* image -> native (calls n64_reset first) */
void n64_export(u8 *rdram);                   /* native -> image: only mapped bytes are written */
void n64_export_foreign(u8 *img);             /* the plain byte-holding foreign runs of the 8 MB, over an exported image */
/* The image the game would have if its mapped bytes came from the native state only: copy `src`, poison every mapped byte of
 * the copy (xor 0xFF), export. Used by the G-ram adapter and the acceptance test. */
void n64_compose(const u8 *src, u8 *dst);
/* Every N64 byte range the model maps (static blocks and heap objects of the last import), sorted by address, merged. */
typedef void (*N64RangeFn)(u32 phys, u32 len, void *ud);
void n64_each_mapped(N64RangeFn fn, void *ud);

/* Heap objects. n64_obj_at(sid, n64) makes the native object of struct `sid` at N64 address n64, read from the copy of the image
 * taken by the last n64_import (typed pointer members of the object get their target objects the same way), registers it in the
 * address map and takes its bytes over from the global blocks and the raw runs. Calling it again for a live object returns it.
 * n64_obj_new makes an object that did not exist before (zeroed): what the native allocator hands out. n64_reset (and so
 * n64_import) forgets every object. n64_obj_n64 is the N64 address an object was registered at (0: not an object). */
void *n64_obj_at(s32 sid, u32 n64);
void *n64_obj_new(s32 sid, u32 n64);
/* the record array of an array type that holds the record at n64, when no object stands there yet: its extent from the model's arraycount row or the
 * block header (n64_ser.c array_extent); without one, n64_obj_at. Returns the record at n64. */
void *n64_obj_array_at(s32 sid, u32 n64);
/* `count` records of an array type at n64, `stride` N64 bytes apart, that an allocation of the caller makes (its count), when no object stands there yet */
void *n64_obj_records_at(s32 sid, u32 n64, u32 count, u32 stride);
/* n64_obj_new for a record of a variable count: only its first `bytes` bytes (the elements of an array member in them) are the record's */
void *n64_obj_new_bytes(s32 sid, u32 n64, u32 bytes);
/* as n64_obj_new_bytes, but the record's fields start as the bytes the block holds (the original's heap allocator does not clear); scalar record types only */
void *n64_obj_reuse_bytes(s32 sid, u32 n64, u32 bytes);
void n64_obj_free(const void *obj);
void n64_obj_free_range(u32 n64, u32 len);   /* every object that starts in [n64, n64 + len) and every dormant view there goes (the bytes stop holding records) */
u32 n64_obj_n64(const void *obj);
/* The effect of image words that changed behind the native state's back (a callee the harness ran): word i at physical address
 * phys[i] (multiple of 4) now holds val[i] (as the game reads a u32). Updates members, objects and the image copy. */
void n64_patch_words(const u32 *phys, const u32 *val, int n);
/* The bytes such a patch carried that no member of the model covers (padding the model has no name for), as of the last n64_import: fn(phys, value, ud) for each. */
void n64_each_unhomed(void (*fn)(u32 phys, u8 val, void *ud), void *ud);
/* A word of the state as the game would read it (the native member that holds the byte, else the image copy) / write it. */
u32 n64_peek_u32(u32 n64);
void n64_poke_u32(u32 n64, u32 v);
u64 n64_member_bytes(void);                   /* sum of the member sizes of the global blocks (overlap counted twice) */

/* The object table also holds the records the game registers through n64_ser_hooks (native/layout.h: the heap's header, block and payload records and its
 * arenas): the address map resolves an address in them and the export writes their members over the arena bytes. n64_record_n64: the original's
 * address of a byte of a record of the table (1), else 0. n64_records_flush / reload: the records in [n64, n64 + len) of the arena bytes that stand
 * for [base, base + size), their members into the bytes or out of them again. */
int n64_record_n64(const void *p, u32 *n64);
void n64_records_flush(u32 n64, u32 len, u8 *bytes, u32 base, u32 size);
void n64_records_reload(u32 n64, u32 len, u8 *bytes, u32 base, u32 size);

/* Cells of the emulated stack. The shadow stack (physical 0x800000 ..) is not game state: frame slots become locals. A thunk
 * that gets a pointer into a caller's frame (an N64 address in the caller-frame range) makes a cell for the word; n64_ptr gives the native
 * pointer for any N64 address (a cell for the stack, the member or object for RDRAM). Cells are read from the image given to
 * n64_scratch_import and written by n64_scratch_export. */
void n64_scratch_import(const u8 *scratch);
void n64_scratch_export(u8 *scratch);
u32 *n64_cell(u32 n64);
void *n64_ptr(u32 n64);
u32 n64_local_slot(u32 size);      /* a free pseudo address in the stack range ( + k * 0x100) for a local of `size` bytes: one counter for every translation unit */

/* ---- live memory view (tools/native/harness/n64_live_view.c): the native state is the game's memory (the switch; n64_ser.c, "live memory view").
 * n64_attach(rdram, scratch): the image becomes the residue (bytes no member or object holds) and the shadow stack the live scratch;
 * n64_boot_import(): the roots take their first values from the residue (power-on data sections). From then on addresses are read and
 * written through n64_mem_* (the accessors of pp_rt.h / core.c do it when PP_NATIVE_STATE is set). The image the game would see for consumers
 * that still read one (HLE renderer, mixer, hashing) is n64_export(dst) over a copy of the residue. */
void n64_attach(u8 *rdram, u8 *scratch);
void n64_ser_arenas_own_mark(void);   /* the heap arenas' bytes are held (n64_ser.c): n64_attach marks the arenas made before it */
int n64_is_attached(void);
/* The roots that lie entirely inside [n64, n64 + len) leave the model (the block holds byte data that only address-based readers see: the model's members over it
 * are the recorded session's view of the same bytes and nothing refers to them by name): their words become residue, nothing is imported or exported for them. */
void n64_exclude_roots(u32 n64, u32 len);
u8 *n64_residue(u32 n64, u32 len);   /* residue bytes as a host pointer when no member or object holds them, else NULL */
void n64_residue_flush(void);        /* the stores through the residue views to held words go to their holders (n64_residue) */
void n64_boot_import(void);
void n64_attach_enable(void);   /* from here gc_mem_ops routes every accessor to the native state */
u8 n64_mem_r8(u32 a);
u16 n64_mem_r16(u32 a);
u32 n64_mem_r32(u32 a);
void n64_mem_w8(u32 a, u8 v);
void n64_mem_w16(u32 a, u16 v);
void n64_mem_w32(u32 a, u32 v);
void n64_mem_read(u32 a, void *dst, u32 n);
void n64_mem_write(u32 a, const void *src, u32 n);
void n64_mem_zero(u32 a, u32 n);
void n64_mem_copy(u32 d, u32 s, u32 n);
u64 n64_cells_mark(void);
void n64_cells_flush(u64 mark);

/* ---- address map */
void *n64_map_host(u32 n64);                  /* N64 address -> native pointer (a token when the address is no member boundary) */
u32 n64_map(const void *p);               /* native pointer -> N64 address; faults when p is not a native object */
/* Hook for pointers to objects the map does not know (resource loaders, the display-list buffer): return the N64 address
 * of a host object or 0xFFFFFFFF; the default knows nothing. */
extern u32 (*n64_foreign_n64)(const void *p);
/* A permanent hook of the same kind, added once and consulted after n64_foreign_n64 (every hook of every translation unit stays: a single pointer that each
 * installer overwrote lost the earlier ones). Adding a hook that is in the table already does nothing. */
void n64_foreign_hook_add(u32 (*fn)(const void *p));
/* Peek mode (the G-ram image of tools/playable/run.c): while on, the address of a pointer the map cannot place is 0 (a pointer alias already
 * made still answers its address) instead of a new alias or a fault, so composing an image changes nothing the game sees. n64_map_peek_misses
 * returns the number of pointers it could not place since the last call. */
void map_peek(int on);
u32 n64_map_peek_misses(void);

/* ---- statistics of the last import (the acceptance tool prints them) */
typedef struct N64Stats {
    u32 roots, heap_blocks, heap_objects, heap_untyped, ptr_fields, ptr_null, ptr_member, ptr_token;
    u64 mapped_bytes;
} N64Stats;
extern N64Stats n64_stats;

#endif
