/* gamecore/ported/hand/physai_adapters.c — the physai hand ports (docs/067)
 * registered for pp_call dispatch (hand ports are primary, docs/058 sec. 5):
 * the car physics pipeline phases A-G and their callees
 * (gamecore/physics/pa_*.c) and the AI driver with its steering target and
 * path search (gamecore/ai/ai_*.c). All of them run on the RDRAM mirror and
 * take the ROM's arguments as N64 values; their own callees go through
 * pp_call.
 *
 * Registration: hand_physai_register() returns this file's NULL-terminated
 * PPPortInfo table (origin 'h'); the gatefix owner's auto-discovery merges
 * it into pp_hand_table. Nothing here edits hand_adapters.c. Sources:
 * hand/physai_adapters.mk (HAND_SRCS).
 *
 * Signatures are those of the generated twins where one exists. The four
 * AI functions are IPA in the ROM (0x800E398C: slot in s7; 0x800E451C:
 * flag a0, car s5, nav s6; 0x800E4300: a2,t2,t5,a1,t0 — see
 * gamecore/physics/test/ipa_maps_physai.txt); their only callers are the
 * AI driver 0x800E4B58 and the path search, which pass them as plain
 * arguments in that order (as do the wave2/vehicle generated callers), so
 * the adapters take them as o32 arguments.
 * 0x800C5644 (car body vs one collision face, recursive; the decomp's
 * "camera_play_script" label is wrong) takes o32 a0..a2 as its caller
 * 0x800C6404 passes them; its recursion goes through pp_call, i.e. back
 * through this table.
 * Not registered: 0x8008B3C8 (|v|): already registered as race_vec_mag by
 * hand_adapters.c; phys_ground_speed is the same function.
 *
 * Validation of every function: gamecore/physics/test.sh ->
 * test/run_physai.sh (ROM-vs-C oracle on real RDRAM dumps + designed
 * perturbations, ROM branch coverage) and test/mutate_physai.py. */
#include "pp_rt.h"
#include "physics/physai.h"
#include "ai/ai.h"
#include <string.h>

#define RET0 PPRet r; memset(&r, 0, sizeof r)
#define AI(k) (a[k].v.i)

#define V1(fn) static PPRet hp_##fn(const PPArg *a) { RET0; fn(AI(0)); return r; }
V1(phys_phase_a) V1(phys_phase_b) V1(phys_phase_c) V1(phys_phase_d) V1(phys_phase_e) V1(phys_phase_f)
V1(phys_phase_g) V1(phys_wheel_pre_pass) V1(phys_input_smooth) V1(phys_pre_sub) V1(phys_flag_reset)
V1(phys_phase_a_tail) V1(ai_drive) V1(ai_steer_target)

static PPRet hp_phys_wheel_force(const PPArg *a)
{
    RET0; phys_wheel_force(AI(0), AI(1), AI(2), AI(3), AI(4), (s32)AI(5)); return r;
}
static PPRet hp_phys_contact_impulse(const PPArg *a)
{
    RET0; phys_contact_impulse(AI(0), AI(1), AI(2), a[3].v.f, AI(4), AI(5), AI(6), AI(7)); return r;
}
static PPRet hp_phys_face_contact(const PPArg *a) { RET0; phys_face_contact(AI(0), AI(1), AI(2)); return r; }
static PPRet hp_ai_path_search(const PPArg *a) { RET0; ai_path_search(AI(0), AI(1), AI(2)); return r; }
static PPRet hp_ai_path_nearest(const PPArg *a)
{
    RET0; r.i = (u32)ai_path_nearest(AI(0), AI(1), AI(2), AI(3), AI(4)); return r;
}

#define HI(id, nm, ad, sg, rt, fn) static const PPPortInfo hpi_##id = { nm, ad, sg, rt, 32, fn, 'h' };
HI(CF06C, "phys_phase_a",        0x800CF06Cu, "i",        'v', hp_phys_phase_a)
HI(E23A4, "phys_phase_b",        0x800E23A4u, "i",        'v', hp_phys_phase_b)
HI(E1C30, "phys_phase_c",        0x800E1C30u, "i",        'v', hp_phys_phase_c)
HI(E1AA0, "phys_phase_d",        0x800E1AA0u, "i",        'v', hp_phys_phase_d)
HI(E15A0, "phys_phase_e",        0x800E15A0u, "i",        'v', hp_phys_phase_e)
HI(E1540, "phys_phase_f",        0x800E1540u, "i",        'v', hp_phys_phase_f)
HI(E114C, "phys_phase_g",        0x800E114Cu, "i",        'v', hp_phys_phase_g)
HI(C6404, "phys_wheel_pre_pass", 0x800C6404u, "i",        'v', hp_phys_wheel_pre_pass)
HI(C6AA0, "phys_wheel_force",    0x800C6AA0u, "iiiiii",   'v', hp_phys_wheel_force)
HI(BCEE4, "phys_contact_impulse",0x800BCEE4u, "iiifiiii", 'v', hp_phys_contact_impulse)
HI(E2F00, "phys_input_smooth",   0x800E2F00u, "i",        'v', hp_phys_input_smooth)
HI(E31D4, "phys_pre_sub",        0x800E31D4u, "i",        'v', hp_phys_pre_sub)
HI(CF290, "phys_flag_reset",     0x800CF290u, "i",        'v', hp_phys_flag_reset)
HI(CED3C, "phys_phase_a_tail",   0x800CED3Cu, "i",        'v', hp_phys_phase_a_tail)
HI(C5644, "phys_face_contact",   0x800C5644u, "iii",      'v', hp_phys_face_contact)
HI(E4B58, "ai_drive",            0x800E4B58u, "i",        'v', hp_ai_drive)
HI(E398C, "ai_steer_target",     0x800E398Cu, "i",        'v', hp_ai_steer_target)
HI(E451C, "ai_path_search",      0x800E451Cu, "iii",      'v', hp_ai_path_search)
HI(E4300, "ai_path_nearest",     0x800E4300u, "iiiii",    'i', hp_ai_path_nearest)

static const PPPortInfo *const pp_hand_physai_registry[] = {
    &hpi_CF06C, &hpi_E23A4, &hpi_E1C30, &hpi_E1AA0, &hpi_E15A0, &hpi_E1540, &hpi_E114C, &hpi_C6404,
    &hpi_C6AA0, &hpi_BCEE4, &hpi_E2F00, &hpi_E31D4, &hpi_CF290, &hpi_CED3C, &hpi_E4B58, &hpi_E398C,
    &hpi_E451C, &hpi_E4300, &hpi_C5644,
    0 };

/* Auto-discovery entry point (docs/059 sec. 12). */
const PPPortInfo *const *hand_physai_register(void) { return pp_hand_physai_registry; }
