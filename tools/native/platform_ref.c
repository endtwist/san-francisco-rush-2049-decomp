/*
 * platform_ref.c -- the game's own code that platform_test.c compares the native layer with, in a translation unit of its own:
 * the emulated runtime's state.h and the native types.h declare the same type names, so they cannot share one. The file-local
 * helpers of the game's files (list_init, pool_init, guOrthoF, guPerspectiveF) are reached by including the files; each wrapper
 * has the game's arguments (N64 addresses on the mirror, gc_rdram). Also here: the runtime stubs the game's code calls.
 */
#include "pp_rt.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

u8 *pp_scratch;
u32 pp_sp;
u8 *pp_p_slow(u32 a, u32 n) { fprintf(stderr, "pp_p_slow 0x%08X +%u\n", a, n); abort(); }
void pp_fault(const char *what, u32 addr) { fprintf(stderr, "FAULT %s 0x%08X\n", what, addr); abort(); }

float gc_rom_sinf(float x);
float gc_rom_cosf(float x);
u32 pp_heap_find(u32);
u32 pp_heap_block_find(u32, u32, s32);
void pp_heap_poison(u32, u32);
void pp_pool_linked_list_init(u32 p);
void pp_pool_header_init(u32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4);
u32 pp_obj_pool_alloc(u32 pool);
void pp_pool_node_remove(u32 pool, u32 node);
u32 pp_heap_alloc(u32 heap, u32 size);
void pp_heap_free(u32 address, s32 tag);
void pp_heap_init(u32 heap, u16 count, u16 a);

static u32 callee(u32 addr, int n, PPArg *a)
{
    (void)n;
    switch (addr) {
    case 0x80007270u: case 0x800075E0u: return 0;                       /* osRecvMesg / osSendMesg (the heap lock) */
    case 0x80095F8Cu: return pp_heap_find(a[0].v.i);
    case 0x80095EF4u: return pp_heap_block_find(a[0].v.i, a[1].v.i, (s32)a[2].v.i);
    case 0x80095EC0u: pp_heap_poison(a[0].v.i, a[1].v.i); return 0;
    case 0x80002790u: memset(gc_rdram + (a[0].v.i & 0x1FFFFFFFu), (int)a[1].v.i, a[2].v.i); return a[0].v.i;   /* memset */
    case 0x800B04D0u: pp_pool_linked_list_init(a[0].v.i); return 0;     /* pool_linked_list_init */
    case 0x80009394u: {                                                 /* guMtxIdentF */
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++) pp_st_f32(a[0].v.i + (u32)i * 16u + (u32)j * 4u, i == j ? 1.0f : 0.0f);
        return 0;
    }
    default: fprintf(stderr, "unexpected call 0x%08X\n", addr); abort();
    }
}
u32 pp_call_i(u32 addr, const char *sig, const char *label, int n, ...)
{
    (void)sig; (void)label;
    PPArg a[8]; va_list ap;
    va_start(ap, n);
    for (int i = 0; i < n && i < 8; i++) a[i] = va_arg(ap, PPArg);
    va_end(ap);
    return callee(addr, n, a);
}
void pp_call_v(u32 addr, const char *sig, const char *label, int n, ...)
{
    (void)sig; (void)label;
    PPArg a[8]; va_list ap;
    va_start(ap, n);
    for (int i = 0; i < n && i < 8; i++) a[i] = va_arg(ap, PPArg);
    va_end(ap);
    callee(addr, n, a);
}
f32 pp_call_f(u32 addr, const char *sig, const char *label, int n, ...)
{
    (void)sig; (void)label;
    PPArg a[8]; va_list ap;
    va_start(ap, n);
    for (int i = 0; i < n && i < 8; i++) a[i] = va_arg(ap, PPArg);
    va_end(ap);
    if (addr == 0x80008730u) return gc_rom_sinf(a[0].v.f);
    if (addr == 0x800088F0u) return gc_rom_cosf(a[0].v.f);
    fprintf(stderr, "unexpected float call 0x%08X\n", addr); abort();
}

/* the game's own pieces, included so that their file-local helpers can be called */
#define pp_list_head_clear ref_voices_head_clear
#define pp_list_init ref_list_init
#define pp_voices_init ref_voices_init_unused
#define pp_thunk_voices_init ref_thunk_voices_init
#define pp_info_voices_init ref_info_voices_init
#include "state.h"
#include "audio/voices_init.c"
#undef pp_list_head_clear
#undef pp_list_init
#undef pp_voices_init
#undef pp_thunk_voices_init
#undef pp_info_voices_init
#define pp_list_head_clear ref_profile_head_clear
#define pp_list_head_init ref_list_head_init
#define pp_profile_slots_init ref_profile_slots_init_unused
#define pp_thunk_profile_slots_init ref_thunk_profile_slots_init
#define pp_info_profile_slots_init ref_info_profile_slots_init
#include "frontend/profile_slots_init.c"
#undef pp_list_head_clear
#undef pp_list_head_init
#undef pp_profile_slots_init
#undef pp_thunk_profile_slots_init
#undef pp_info_profile_slots_init
#define pp_pool_init ref_pool_init
#define pp_level_object_pools_init ref_level_object_pools_init_unused
#define pp_thunk_level_object_pools_init ref_thunk_level_object_pools_init
#define pp_info_level_object_pools_init ref_info_level_object_pools_init
#include "camera/level_object_pools_init.c"
#undef pp_pool_init
#undef pp_level_object_pools_init
#undef pp_thunk_level_object_pools_init
#undef pp_info_level_object_pools_init
#define pp_guOrthoF ref_guOrthoF
#define pp_guOrtho ref_guOrtho_unused
#define pp_thunk_guOrtho ref_thunk_guOrtho
#define pp_info_guOrtho ref_info_guOrtho
#include "runtime/shims/gen/guOrtho.c"
#undef pp_guOrthoF
#undef pp_guOrtho
#undef pp_thunk_guOrtho
#undef pp_info_guOrtho
#define pp_guPerspectiveF ref_guPerspectiveF
#define pp_guPerspective ref_guPerspective_unused
#define pp_thunk_guPerspective ref_thunk_guPerspective
#define pp_info_guPerspective ref_info_guPerspective
#include "runtime/shims/gen/guPerspective.c"
#undef pp_guPerspectiveF
#undef pp_guPerspective
#undef pp_thunk_guPerspective
#undef pp_info_guPerspective


#define pp_rand_r ref_rand_r
#define pp_irand ref_irand
#define pp_circuit_session_rebuild ref_circuit_session_rebuild_unused
#define pp_thunk_circuit_session_rebuild ref_thunk_circuit_session_rebuild
#define pp_info_circuit_session_rebuild ref_info_circuit_session_rebuild
#include "modes/circuit_session_rebuild.c"
#undef pp_rand_r
#undef pp_irand

/* wrappers */
void refw_list_init(u32 list, int ind, int dbl) { ref_list_init(list, (s8)ind, (s8)dbl); }
void refw_list_head_init(u32 list, int a, int b) { ref_list_head_init(list, (s8)a, (s8)b); }
void refw_list_head_clear(u32 list) { ref_voices_head_clear(list); }
void refw_pool_init(u32 p, u32 mem, s32 count, s32 size) { ref_pool_init(p, mem, count, size); }
void refw_guOrthoF(u32 mf, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale) { ref_guOrthoF(mf, l, r, b, t, n, f, scale); }
void refw_guPerspectiveF(u32 mf, u32 norm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale) { ref_guPerspectiveF(mf, norm, fovy, aspect, near, far, scale); }

/* game/physics/helpers.c is linked for its libultra sinf / cosf only; the car helpers it also holds reach these */
void phys_flag_reset(void) { abort(); }
void phys_input_smooth(void) { abort(); }
void phys_pre_sub(void) { abort(); }
void physics_car_addr(void) { abort(); }
void physics_car_from_rdram(void) { abort(); }
void physics_car_to_rdram(void) { abort(); }
u32 pp_frame_rom_sp, pp_frame_top;

s32 refw_rand_r(u32 seed) { return ref_rand_r(seed); }
u16 refw_irand(u32 seedaddr, u16 max) { (void)seedaddr; return ref_irand(max); }
