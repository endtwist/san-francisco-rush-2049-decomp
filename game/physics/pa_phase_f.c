/*
 * phys_phase_f — pipeline phase F: linear and angular acceleration.
 *
 * Acceleration (car+0x28) = force sum (car+0x10) * (force_scale 0x80142764 / mass
 * car+0x5BC); then calcaa turns the torque (car+0x1C) into the angular acceleration
 * (car+0x34) using per-axis factors of the car type.
 *
 * ROM: 0x800E1540 (96 bytes)
 */
#include "physics/physai.h"
#include "rom_calls.h"
#include "state.h"
#include "records.h"

#define G_FORCE_SCALE  0x80142764u

void phys_phase_f(u32 car)
{
    f32 s = LD(g_force_scale) / LDR(Car, car, mass);
    STF(car + 0x28, LDF(car + 0x10) * s);
    STF(car + 0x2C, LDF(car + 0x14) * s);
    STF(car + 0x30, LDF(car + 0x18) * s);
    calcaa(car, car + 0x1C, car + 0x34);
}
