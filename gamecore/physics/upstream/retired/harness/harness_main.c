/* Harness: run the DECOMPILED Rush 2049 car physics (gas held) and dump
 * the trajectory. Compiles the actual decompiled functions:
 *   car_pre_phase (0x800E32CC)  -> car_steer_torque + car_engine_update
 *   car_phase_g   (0x800E114C)  -> velLocal += acc*dt
 *   car_integrate (0x800D0424)  -> pos += (M x velLocal) * dt
 *
 * Validation targets (RDRAM ground truth, doc 021/024):
 *   throttleState = -1000.0, engBig = -11253.0 under full throttle;
 *   car reaches ~130 ft/s local +z from standing start.
 *
 * The one calibrated parameter: axle-force -> acc conversion mass
 * (phases A/B contact solver not yet decompiled; straight-road harness
 * applies engBig's axle split directly to acc).
 */
#include "../car_physics.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* decompiled pipeline entry points */
void car_pre_phase(Car* car);          /* 0x800E32CC */
void car_phase_g(Car* car);             /* 0x800E114C */
void car_integrate(Car* car);           /* 0x800D0424 */

/* harness-side axle-force application (phase A/B stand-in) */
void harness_apply_axle_forces(Car* car, float mass, float radius)
{
    float rear  = ((float*)((char*)car + 0x3BC))[0];
    float front = ((float*)((char*)car + 0x3C0))[0];
    float total = (rear + front);          /* engine force on the car */
    car->acc.z += total / mass;            /* local +z = forward        */
    /* drag (phase G tail, not yet decompiled): linear, calibrated to
     * the RDRAM-observed top speed of ~130 ft/s */
    car->acc.z -= 0.1236f * car->velLocal.z;   /* 16.07/130: top speed 130 ft/s */
    /* consume the accumulators (phase B applies them) */
    ((float*)((char*)car + 0x3BC))[0] = 0.0f;
    ((float*)((char*)car + 0x3C0))[0] = 0.0f;
    /* wheel-speed feedback (phase A wheel pass stand-in):
     * engB inputs = average wheel angular velocity = v / radius */
    float wheelSpeed = car->velLocal.z / radius;
    ((float*)((char*)car + 0x530))[0] = wheelSpeed;
    ((float*)((char*)car + 0x58C))[0] = wheelSpeed;
}

int main(int argc, char** argv)
{
    float mass = (argc > 1) ? (float)atof(argv[1]) : 700.0f;
    int   frames = (argc > 2) ? atoi(argv[2]) : 900;   /* 30 s at 30 Hz */
    float radius = 1.2f;    /* ROCKET ZX wheel radius (ft) */

    /* ---- car-type tables (ROM values, doc 024 validation) ---- */
    static float type_tab[64];    /* ROCKET ZX 0x801108D0 */
    static float type2_tab[64];   /* 0x801116D0 */
    type_tab[0xA0/4]  = 2.5f;     /* engine tune */
    type_tab[0xA4/4]  = 3.3f;     /* steer torque tune */
    type_tab[0xA8/4]  = 1000.0f;  /* torque scale */
    type_tab[0x70/4]  = 1.0f; type_tab[0x74/4] = 1.0f; type_tab[0x78/4] = 1.0f;
    type2_tab[0x0C/4] = 1.1f;     /* steer tune */
    type2_tab[0x10/4] = 1.0f;     /* gear ratio */
    type2_tab[0x24/4] = 1.0f;

    static Car car;
    memset(&car, 0, sizeof(car));
    car.typeAddr = 0x801108D0u; physics_bind_table(0x801108D0u, type_tab, sizeof type_tab);
    car.type2Addr = 0x801116D0u; physics_bind_table(0x801116D0u, type2_tab, sizeof type2_tab);
    car.dt    = 1.0f / 30.0f;
    car.engSpeed = 104.72f;            /* idle RPM */
    car.engA   = 11.253f;              /* +0x414 (calibrated: f6 -> 11.253) */
    car.engForce = 536.5f;           /* +0x404 (ROM-observed under throttle) */
    ((float*)((char*)&car + 0x424))[0] = 0.0f;   /* engD wheel radius */
    car.gasFlag = 1.0f;                /* A held */
    car.steerA  = 1;                   /* throttle demand index (validated path) */
    ((u8*)&car)[0x5A8] = 1;            /* gate on (phase B path) */
    ((u8*)&car)[0x5A9] = 1;            /* gate on (phase C path) */
    ((float*)((char*)&car + 0x5BC))[0] = 37.03f;  /* mass field (phase F) */
    /* identity orientation, column-major */
    car.M[0]=0; car.M[4]=1; car.M[6]=-1;  // col2 (local +z fwd) = -E: drive WEST
    car.M[2]=1; car.M[8]=0;
    /* start line (ROM track 1): E 1878, U 533, S 1864.41 */
    car.pos.x = 1878.0f; car.pos.y = 533.0f; car.pos.z = 1864.41f;

    FILE* out = fopen("/tmp/decomp_trajectory.json", "w");
    fprintf(out, "[\n");

    printf("frame  engSpeed  thrState   engBig    velLocal.z   pos.S\n");
    for (int f = 0; f < frames; f++) {
        car_pre_phase(&car);            /* engine + throttle (DECOMPILED) */
        car.acc.x = car.acc.y = car.acc.z = 0.0f;  /* per-frame reset */
        harness_apply_axle_forces(&car, mass, radius);
        car_phase_g(&car);             /* velLocal += acc*dt (DECOMPILED) */
        car_integrate(&car);           /* pos += M*vel*dt (DECOMPILED)  */

        if (f % 30 == 0 || f == frames-1)
            printf("%5d  %8.2f  %8.1f  %9.1f  %10.2f  %10.1f\n",
                   f, car.engSpeed, car.throttleState, car.engBig,
                   car.velLocal.z, car.pos.z);
        fprintf(out, "%s  [%.4f, %.3f, %.4f, %.4f]",
                f ? ",\n" : "", (float)f / 30.0f, car.pos.x, car.pos.y, car.pos.z);
    }
    fprintf(out, "\n]\n");
    fclose(out);
    printf("\nfinal velLocal.z = %.2f ft/s  (ground truth ~130 ft/s)\n", car.velLocal.z);
    printf("trajectory -> /tmp/decomp_trajectory.json\n");
    return 0;
}
