/*
 * physai_adapters — registers the physics and AI hand ports for pp_call dispatch.
 *
 * Covers the car physics phases A to G and their callees (pa_*.c) and the AI
 * driver with its steering target and path search (game/ai). Each adapter unpacks
 * the PPArg values and calls the C function; hand_physai_register() returns the
 * NULL-terminated PPPortInfo table (origin 'h'), which the auto-discovery merges
 * into the hand table. The four AI functions are called with ROM-internal
 * (IPA) register arguments (0x800E398C: slot in s7; 0x800E451C: flag a0, car s5,
 * nav s6; 0x800E4300: a2, t2, t5, a1, t0); their only callers pass them as plain
 * arguments in that order, so the adapters take them as o32 arguments.
 * phys_face_contact (0x800C5644) takes a0..a2 as its caller passes them and
 * recurses through this table. 0x8008B3C8 is not registered here because it is
 * already registered as race_vec_mag.
 *
 * ROM: none (C adapters; the registered ROM addresses are in the table below)
 */
#include "pp_rt.h"
#include "physics/physai.h"
#include "ai/ai.h"
#include "native/types.h"
#include "native/nat.h"
#include <stddef.h>
#include <string.h>

#define RET0 PPRet r; memset(&r, 0, sizeof r)
#define AI(k) (a[k].v.i)

#define V1(fn) static PPRet hp_##fn(const PPArg *a) { RET0; fn(AI(0)); return r; }
/* the AI callees take their registers as o32 arguments: the slot, and the car and the navigation record (the block of its game record from nav_along) as addresses */
static PPRet hp_ai_steer_target(const PPArg *a) { RET0; pp_ai_steer_target((s16)AI(0)); return r; }
static PPRet hp_ai_path_search(const PPArg *a)
{
    RET0;
    pp_ai_path_search((s32)AI(0), (Car *)nat_ptr(AI(1)), (CarData *)((u8 *)nat_ptr(AI(2)) - offsetof(CarData, nav_along)));
    return r;
}
static PPRet hp_ai_path_nearest(const PPArg *a)
{
    /* the position is the address of the caller's s16 triple */
    u32 pos = AI(0);
    u32 w0 = nat_peek_u32(pos & ~3u), w1 = nat_peek_u32((pos & ~3u) + 4u);
    s16 p[3];

    RET0;
    if (pos & 2u) {
        p[0] = (s16)(w0 & 0xFFFFu);
        p[1] = (s16)(w1 >> 16);
        p[2] = (s16)(w1 & 0xFFFFu);
    } else {
        p[0] = (s16)(w0 >> 16);
        p[1] = (s16)(w0 & 0xFFFFu);
        p[2] = (s16)(w1 >> 16);
    }
    r.i = (u32)pp_ai_path_nearest(p, (s32)AI(1), (s32)AI(2), (s32)AI(3), (s32)AI(4));
    return r;
}

#define HI(id, nm, ad, sg, rt, fn) static const PPPortInfo hpi_##id = { nm, ad, sg, rt, 32, fn, 'h' };
/* road: native, its registry entry (pp_info, thunk) is in pa_phase_a.c */
extern const PPPortInfo pp_info_road;
/* forces1, accelerations, wheel_pre_pass, phys_wheel_force, phys_phase_a_tail, phys_face_contact: native, registry entries in pa_phase_b.c, pa_phase_f.c, pa_wheel_pre_pass.c,
 * pa_wheel_force.c, pa_phase_a_tail.c, pa_face_contact.c */
extern const PPPortInfo pp_info_phys_phase_b, pp_info_phys_phase_f, pp_info_phys_wheel_pre_pass, pp_info_phys_wheel_force, pp_info_phys_phase_a_tail, pp_info_phys_face_contact;
/* forces2, antispin, torques, velocities, wheel_contact_frame_build: native, registry entries in pa_phase_c.c, pa_phase_d.c, pa_phase_e.c, pa_phase_g.c, pa_contact_impulse.c */
extern const PPPortInfo pp_info_phys_phase_c, pp_info_phys_phase_d, pp_info_phys_phase_e, pp_info_phys_phase_g, pp_info_wheel_contact_frame_build;
/* engine, autoshift, car_orientation_renormalize: native, registry entries in pa_input_smooth.c, pa_pre_sub.c, pa_flag_reset.c */
extern const PPPortInfo pp_info_engine, pp_info_autoshift, pp_info_car_orientation_renormalize;
/* ai_drive: native, its registry entry (pp_info, thunk) is in ai/ai_drive.c */
extern const PPPortInfo pp_info_ai_drive;
HI(E398C, "ai_steer_target",     0x800E398Cu, "i",        'v', hp_ai_steer_target)
HI(E451C, "ai_path_search",      0x800E451Cu, "iii",      'v', hp_ai_path_search)
HI(E4300, "ai_path_nearest",     0x800E4300u, "iiiii",    'i', hp_ai_path_nearest)

static const PPPortInfo *const pp_hand_physai_registry[] = {
    &pp_info_road, &pp_info_phys_phase_b, &pp_info_phys_phase_c, &pp_info_phys_phase_d, &pp_info_phys_phase_e, &pp_info_phys_phase_f, &pp_info_phys_phase_g, &pp_info_phys_wheel_pre_pass,
    &pp_info_phys_wheel_force, &pp_info_wheel_contact_frame_build, &pp_info_engine, &pp_info_autoshift, &pp_info_car_orientation_renormalize, &pp_info_phys_phase_a_tail, &pp_info_ai_drive, &hpi_E398C,
    &hpi_E451C, &hpi_E4300, &pp_info_phys_face_contact,
    0 };

/* Auto-discovery entry point. */
const PPPortInfo *const *hand_physai_register(void) { return pp_hand_physai_registry; }
