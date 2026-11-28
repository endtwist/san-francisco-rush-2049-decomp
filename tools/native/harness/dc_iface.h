/*
 * dc_iface.h -- the contract between the differential harness (dc_main.c) and a native state module.
 *
 * A "native state module" is the code that turns the emulated memory image into the native game state (structs,
 * real pointers) and back. Stage 1 generates one from the struct map; a lane that has not got it yet can write a
 * small one by hand for the state its functions touch (the proofs in tools/native/README.md do). The harness links
 * exactly one module with the native function(s) under test (diffcheck --state FILE.c ...); without one it links
 * state_identity.c, where the native state IS the image, which runs the existing (unconverted) ports through the
 * whole harness and is how the harness itself is proven.
 *
 * The image is the pair the game itself uses: the 8 MB big-endian RDRAM mirror (what gc_rdram points to, N64 physical
 * 0x000000..0x7FFFFF, address = 0x80000000 | phys) and the 256 KB shadow-stack scratch above it (pp_scratch,
 * addresses 0x80800000..0x8083FFFF). Words the recording did not touch are zero.
 */
#ifndef DC_IFACE_H
#define DC_IFACE_H
#include "pp_rt.h"
#include "../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

/* Build the native state from the image. Called before every case; must set every native field the module maps (a
 * case must not see the state of the one before). */
void dc_native_import(const u8 *rdram, const u8 *scratch);

/* Write the native state back into the image. The buffers hold the image as it was before the call: write the bytes
 * the module maps, leave every other byte as it is. The harness compares the result with the original function's
 * result word by word and reports a word the native code changed that the original did not touch. */
void dc_native_export(u8 *rdram, u8 *scratch);
/* Optional: called once on the image of the final export of a case (after the call, not for the round trip of the entry image or the exports in the middle of
 * the call): platform state of the native game that the original kept in words of the image (the font lock's count) is put there. */
void dc_native_export_final(u8 *rdram, u8 *scratch);

/* Optional, strong definition in a module that can do it cheaply: set the words at addr[i] (N64 physical address,
 * multiple of 4) to val[i] (as the game reads a u32) in the native state. The harness uses it to replay the effect
 * of a callee that the native function called through the registry. The default exports, patches the image and
 * imports again. */
void dc_native_patch(const u32 *phys, const u32 *val, int n);
/* the native pointer a recorded result word of an answered callee stands for: a pointer to a record of type `type` (a struct name of the model) */
u64 dc_native_answer_ptr(const char *type, u32 w);
/* a word a callee wrote into a local of the converted function (the function passed the local's pseudo address; n64_local_addr): the word at the
 * pseudo address n64 becomes val (the bits of the original's word) */
void dc_native_poke_local(u32 n64, u32 val);
/* the words the recorded call of the real callee now running as a direct child changed (physical address, value pairs), when no switch event of that call
 * writes a word of [lo, hi) (NULL and *n = 0 otherwise, or when no direct child runs): dc_main.c. The harness's PIF read takes the PIF's answer from them when the
 * recording kept the answer as the callee's own words (state_native.c) */
const u32 *dc_real_callee_words(u32 *n, u32 lo, u32 hi);
/* the recorded answer of the PIF to the next read of PIF RAM inside the running direct child (an SI answer event): copied into block (64 bytes), 1; 0 when the
 * recording has none (dc_main.c) */
int dc_si_answer(u8 *block);
/* the native pointer an N64 address stands for (the recorded result of an answered callee that returns a pointer); the identity module has none */
void *dc_native_host(u32 n64);

/* Optional, strong definition in a module that completes the case's image before it is kept as the entry: `rdram` / `scratch` hold the recorded words at their
 * entry values (zero elsewhere), `w` the triples as below. The module adds the words of the game's memory the native code reads and the original did not
 * (the resource file of a font block, whose header the original never read); a word the case holds is not changed. */
void dc_native_complete(u8 *rdram, u8 *scratch, const u32 *w, u32 n);
/* Optional, strong definition in a module whose heaps have arenas: a Heap argument at n64 is about to become a record; the module completes the header words its
 * arena needs that the case does not hold (dc_assume_word: they join the entry image). Default: nothing. */
void dc_native_heap_arg(u32 n64);
/* Optional: the native pointer of a `void *` argument at n64 that is the payload of a heap block whose header the case holds (the game passes the arena
 * place heap_alloc gave; a global block of the address map that lies over the payload, an overlay's statics, is not it), the overlay region's payload
 * (overlay_region()), or an arena byte of a case heap that no member or object holds; the host queue of a platform queue's record. NULL: none. */
void *dc_native_payload_arg(u32 n64);
/* Optional: the native block of a `void *` argument at n64 that is a platform byte block of the original (a PIF block: the controllers' __osContPifRam, the
 * Controller Pak's and the motors' blocks, whose native bytes are the libraries' own). NULL: none. */
void *dc_native_platform_block(u32 n64);
u32 dc_case_running_function(void);
void dc_assume_word(u32 n64, u32 v);
int dc_case_exit_word(u32 n64, u32 *val);
int dc_case_last_named_in(u32 lo, u32 words_hi, u32 values_hi, u32 stride, u32 *last);   /* the highest place from lo the recorded call touches or stores a record pointer to */
int dc_case_entry_word(u32 n64, u32 *val);
void *dc_native_ptr(u32 n64);       /* the native pointer of the object at an N64 address (the result of an answered callee that returns a pointer) */

/* Optional, strong definition in a module that has a step to take between the import and the call. `w` holds the recorded case's touched words as
 * triples (physical address, entry value, exit value), `n` triples; `objects` is the `--objects` list of the function (dc-objects in
 * tools/native/dc_headers.tsv: names of pointer variables and ROOT.MEMBER pointer members). state_native.c makes the heap objects those pointer
 * words stand for (after the import a pointer to a record the loaders make is a token of the address map until n64_obj_at makes the record). */
void dc_native_prepare(const u32 *w, u32 n, const char *objects);
/* a pointer variable of the global state whose target is a record of the model (generated per tree by dc.py from native_layout.c) */
typedef struct { const char *name; void **slot; u32 n64; s32 sid; } DcPtrRoot;

/* Optional, strong definition in a module whose pointers are host pointers: the pointer the native code holds for the RDRAM address a recorded result of an answered
 * callee names (the object of the model at that address; a token where the address is no member boundary). Default (identity state): the word itself. */
void *dc_native_result_ptr(u32 n64);

/* 1 in state_identity.c (the native state is gc_rdram / pp_scratch themselves), 0 in a real module. */
extern const int dc_native_identity;

#endif
