# Car physics

How Rush 2049 moves a car: the per-tick call chain, the car record, the drivetrain (engine,
clutch, gears), the force pipeline, the integrator, contacts with the track and other cars,
and crash detection. Driver input is covered in `input-and-controls.md`, AI drivers in
`ai-drivers.md`, and what happens after a crash (wreck timer, respawn) in `race-rules.md`.

Most function names come from the original arcade code (`sym`, `forces1`, `whatslips`...).
Several functions in the ROM carry misleading names from earlier decompilation work; those
are listed at the end.

## Units and axes

- World positions are in feet. The world frame is x, y, z with y up (the old notes wrote
  the same triple as E, U, S). A car that falls below y = -190 is reset by the race code.
- Speeds are in feet per second. 1 mph = 1.4667 ft/s; the game uses that factor (for
  example 0x80124454 for AI path speeds, and in the surface push).
- In the car's local frame +z is forward (the nose), +y is up and x is sideways. The car
  model data uses the same frame.
- The orientation is a 3x3 matrix at car+0x2EC. The local velocity times this matrix gives
  the world velocity.

## Timing

- The sim thread (entry 0x800E7808) calls `race_sim_step` (0x800E6AF8,
  `game/race/sim_step.c`) once per tick. There are 60 ticks a second and the game draws 30
  frames a second, so the tick counter (0x80143FF4) advances by 2 per rendered frame.
- The tick length is read from 0x8002AFB8. The per-frame time (one rendered frame, 1/30 s)
  is at 0x8002EB94.
- Each car has its own step length. The sim step writes car+0x718 = (ticks - car+0x710) x
  tick length, then car+0x710 = ticks and car+0x714 = race clock. Local players are stepped
  every tick, so their step is 1/60 s. AI cars are stepped every other tick (see
  `ai-drivers.md`), so their step is 2/60 s. `controls` copies the step into car+0x634 (dt)
  and 1/dt into car+0x638.
- In ghost races (game mode 2) the step comes from the replay stream instead; a car can be
  stepped twice in one tick or skipped (`stunt-mode-and-ghosts.md`).

## Call chain per car

```
race_sim_step 0x800E6AF8                       game/race/sim_step.c
  car_controls 0x800E681C (local players' pads -> car inputs)
  car_auto_clutch 0x800E5C9C (local players)
  update_model 0x800E56F8 (one car)            game/cars/update_model.c
    crash_wreck_timer 0x800D138C               game/crash/crash_wreck.c
    check_if_finished_resurrecting 0x800D1248
    [respawn flight: update_resurrecting_car 0x800D000C]
    ai_drive 0x800E4B58 (AI cars only)         game/ai/ai_drive.c
    sym 0x800E3724                             game/physics/sym.c
      controls 0x800E3430 (static in sym.c)
      drivetrain 0x800E32CC                    game/physics/drivetrain.c
        autoshift 0x800E31D4 (automatic cars)  game/physics/pa_pre_sub.c
        engine 0x800E2F00                      game/physics/pa_input_smooth.c
          enginetorque 0x800E2D18              game/physics/enginetorque.c
        transmission 0x800E2C70                game/physics/transmission.c
        whatslips 0x800E2AC4                   game/physics/whatslips.c
      car physics pipeline 0x800E2A64          game/physics/car_physics_pipeline.c
        road 0x800CF06C          (phase A)     game/physics/pa_phase_a.c
        forces1 0x800E23A4       (phase B)     game/physics/pa_phase_b.c
        forces2 0x800E1C30       (phase C)     game/physics/pa_phase_c.c
        antispin 0x800E1AA0      (phase D)     game/physics/pa_phase_d.c
        torques 0x800E15A0       (phase E)     game/physics/pa_phase_e.c
        accelerations 0x800E1540 (phase F)     game/physics/pa_phase_f.c
        velocities 0x800E114C    (phase G)     game/physics/pa_phase_g.c
        positions 0x800D0424     (integrator)  game/physics/positions.c
      crash_detect 0x800E0B20                  game/crash/crash_detect.c
    race_car_snapshot 0x800D4D84               game/race/race.c
    car_sound_update 0x800E05F0
```

`update_model` runs `ai_drive` and then `sym` for an AI car, and only `sym` for a human car.
A car whose race record +0x359 is 2 or more (finished or out) is not stepped by `sym`;
instead the sim step calls the car-vs-car contact test `phys_phase_a_tail` (0x800CED3C) on
it, so stationary cars still collide.

`sym` also:
- zeroes steer, clutch, brake and throttle while the crash byte (car+0x640) or the record's
  +0x359 state is set;
- sets the rpm (s16 car+0x7D0) from the engine angular speed x 9.5493 (rad/s to rpm) x 0.9;
- moves the engine-bog state car+0x65C to 1 or 3 for a manual car held at full throttle;
- in game mode 2 tracks the peak centre and body forces;
- saves the centre force as "lastforce" and clears it.

A car's physics state is set up by `syminit` (0x800D11BC, `game/physics/syminit.c`), which
calls `initialize` (0x800D1004) and then `road` and `positions` once. `initialize` zeroes the
dynamic state, builds the identity orientation, calls `carsetup` (0x800D0BA0), `init_road`
and `init_collision`, and sets the race record's health word (+0x386) to 800.

## Car record

The car records are an array at 0x8014A250 with stride 0x808 (2,056 bytes). The game races
at most six cars (the array of six ends at 0x8014D280); some tables are sized for eight. Each
car also has a race record at 0x80152818 + slot x 0x3B8 (see `race-rules.md`).

Fields used by the physics code (offsets from the car record):

| offset | type | meaning |
|---|---|---|
| +0x000 | u32 | pointer to the car-type table (ROCKET ZX: 0x801108D0) |
| +0x004 | u32 | pointer to the second tuning table (0x801116D0) |
| +0x009 | s8 | transmission / drive type: row of the gear-ratio table |
| +0x00A | u8 | automatic transmission flag (gates `autoshift`) |
| +0x00C | u16 | car identity word (0x0211 for car 0, 0x0102 for car 2) |
| +0x010 | f32[3] | centre force sum |
| +0x01C | f32[3] | torque sum |
| +0x028 | f32[3] | linear acceleration (local) |
| +0x034 | f32[3] | angular acceleration (local) |
| +0x040 | f32[3] | velocity (local); +0x048 is the forward speed |
| +0x04C | f32[3] | angular velocity (local); +0x050 is the yaw rate |
| +0x058, +0x05C | f32 | wind terms |
| +0x060 | f32 | drag force |
| +0x064 | f32[4][3] | tire forces |
| +0x0C4 | f32[4][3] | body (corner) forces, zeroed by phase A |
| +0x124, +0x13C | | extra force and torque terms added in phases C and E |
| +0x140 | f32 | yaw accumulator used by phase D |
| +0x208 | f32[3] | gravity in the car's frame |
| +0x214 | f32[3] | acceleration (world) |
| +0x220 | f32[3] | velocity (world); +0x224 is the vertical part |
| +0x22C | f32[3] | position (world) |
| +0x238 | f32[3] | previous position |
| +0x244 | f32[4][3] | tire contact points (world) |
| +0x274 | f32[4][3] | body corners (world) |
| +0x2A4 | f32[4][3] | previous wheel positions (wall test) |
| +0x2E0 | f32[3] | Euler angle sum (stunt mode only) |
| +0x2EC | f32[9] | orientation matrix; +0x2FC is "up y" |
| +0x3A0 | | per-wheel collision grid cell cache |
| +0x3B0 | f32 | front wheel steer angle |
| +0x3C4 | f32 | steering gain (steer angle = gain x wheel input) |
| +0x3D0 | f32 | throttle used by the engine and gear choice |
| +0x3F0 | f32 | speed (length of the velocity) |
| +0x3F4 | s16 | current gear (-1 reverse, 0 neutral, 1..4) |
| +0x3F6 | s16 | commanded gear |
| +0x3F8 | | wing / air state (set from the wings button while airborne) |
| +0x404 | f32 | engine torque |
| +0x408 | f32 | engine angular speed (rad/s) |
| +0x418 | f32 | effective driveline inverse inertia |
| +0x41C | f32 | mean rear wheel spin |
| +0x428 | f32 | gear ratio |
| +0x42C | f32 | total drive ratio (gear ratio x final drive) |
| +0x5A0 | | collision face hint |
| +0x5A8 | u8 | limited-slip flag |
| +0x5A9 | u8 | no-thrust flag |
| +0x5AC | f32 | anti-spin gain |
| +0x5B4 | f32 | slip |
| +0x5BC | f32 | mass used to turn force into acceleration |
| +0x5C0 | f32 | mass used for gravity and contact response |
| +0x5C8 | f32 | wheelbase |
| +0x5CC | f32[4] | suspension compression |
| +0x5DC | f32[4] | tire compression (wheel load) |
| +0x5EC | f32[4] | wheel height above the road (negative compression) |
| +0x5FC | f32[4] | wheel air velocity |
| +0x60C | u32[4] | road code per wheel (8 = airborne) |
| +0x61C | u16[4] | visual code per wheel (8 = airborne) |
| +0x624 | | slope |
| +0x62C | | surface attribute |
| +0x634 | f32 | dt for this step |
| +0x638 | f32 | 1/dt |
| +0x63C | f32 | crash speed limit |
| +0x640 | u8 | crash byte (also set by battle damage) |
| +0x641 | u8 | roof crash flag |
| +0x642 | s8 | wheel load level reached (0..3) |
| +0x644 | s16 | mask of wheels that raised the load level |
| +0x648 | | surface push record |
| +0x650 | f32 | length of the summed body forces |
| +0x654 | f32 | bounding sphere radius |
| +0x658 | f32 | gear shift lockout time |
| +0x65C | | engine bog state |
| +0x6C4 | s16 | respawn state: -1 driving, 0 and up during the respawn flight, -2 flight over |
| +0x710 | s32 | tick of the last step |
| +0x714 | f32 | car clock |
| +0x718 | f32 | step length set by the sim step |
| +0x720 | f32 | steering input, -1..1 |
| +0x724 | f32 | clutch input (1 = clutch in) |
| +0x728 | f32 | brake input, 0..1 |
| +0x72C | f32 | gas input, 0..1 |
| +0x730 | s8 | gear input |
| +0x731 | u8 | wings button held |
| +0x732 | u8 | reset button pressed this frame (reset request) |
| +0x7C6 | s16 | slot |
| +0x7CA | u8 | drone (AI) flag |
| +0x7CC | u8 | kind: 2 human, 1 AI |
| +0x7D0 | s16 | rpm |
| +0x7D4 | u32 | flags word (bit 0x10 disables phase D and the wing logic) |
| +0x7EC | f32 | catch-up speed scale |

The race fields at +0x7C8 and +0x7DC..+0x7F0 are listed in `race-rules.md`.

## Car setup

`carsetup` (0x800D0BA0, `game/cars/carsetup.c`) fills the physics part of a car from its
type: mass and mass scale, spring and damping rates, drag, rolling resistance (table
0x8011121C by traction type), the torque curve, wheelbase, the four body corners and the
collision radius (size table 0x8011F844, 16 bytes per type). For each tire it copies the
tire description and computes its constants with `tire_constants` (0x800D08E4: static load,
friction curve coefficients in the arcade tire model, m1 = 4.16 / Cfmax). It sets the brake
gains and drive inertia, calls `steer_constants` (0x800D0894), and sets gravity to -mass
along y.

- `steer_constants`: steering gain car+0x3C4 = 540 / params[+0x50] x a constant
  (0x80124134).
- `antispin_gain_get` (0x800D0A34): the anti-spin gain car+0x5AC from table 0x801111E0.
- `tire_slip_factor_get` (0x800D0AA0): tire type byte 4 gives 0.75, 3 gives 0.5, 1 gives
  -0.25, 2 gives -0.5, others 0.

## Controls (inside `sym`)

`controls` (0x800E3430) copies the inputs into the physics fields:
- dt and 1/dt from the step length;
- steer angle = steering gain x wheel input (car+0x720);
- clutch, and throttle (zero while the car's place is locked after the finish);
- brake: 0.7 with the clutch in and no throttle while the place is locked or the flag
  0x80152718 is set; 0.33 the same way while 0x8013FECB (controls frozen) is set; a brake
  above 0.99 becomes 1.0;
- the commanded gear (also the current gear for a manual car); a negative flags word forces
  neutral, clutch in and full brake;
- per tire, a brake torque of -brake gain x brake x a roll-off factor. The factor is 0 below
  a wheel angular speed of 2, grows by 0.05 per unit and reaches +/-1 at 10.

`car_auto_clutch` (0x800E5C9C, `game/physics/car_auto_clutch.c`) runs for local players
before their step. With m = |rpm|: below 1000 rpm and with little gas the clutch is in
(1.0). With the brake above a constant, the clutch is in below 4000 rpm, out from 5000 rpm
and falls linearly in between. Otherwise it is out.

## Drivetrain

`drivetrain` (0x800E32CC) runs, in order: `autoshift` (when car+0xA is set), `engine`,
`transmission` and `whatslips`. It then sets the driveshaft speed from the two rear tires
and adds the drive torque to the rear tires: evenly when the limited-slip flag is off or the
rear load is below 500, all to one tire when the other has no load, otherwise in proportion
to the loads. The rear tires' inverse inertia is set to twice the effective driveline value.
Drive torque only ever goes to the rear tires.

### Engine torque

`engine` (0x800E2F00) turns the engine speed into an rpm and passes it with the throttle
(car+0x3D0 x 128, or 0 when crashed) to `enginetorque`. The rpm scale constant differs for a
crashed car, reverse and forward (0x801243E0, 0x801243E4, 0x801243E8). The torque is
multiplied by 1.5 when both rear road codes are 1 or 2, and by the constant at 0x801243EC
for an automatic car not in 4th gear. The result goes to car+0x404.

`enginetorque` (0x800E2D18) reads the car's torque curve: s16 rows with 12 entries per
throttle step. The rpm is split into steps of 1150 (clamped to 0..10) and the throttle into
steps of 14 (0..8), and the value is interpolated in both directions. It is then multiplied
by the car type's factor (+8 of the tuning table) and a value from table 0x801110C4.

### Gear ratios

`transmission` (0x800E2C70): gear ratio car+0x428 = params[+0xC] x the entry of the
gear-ratio table at 0x80110EC0 for the current gear and the transmission type (+9).
Total ratio car+0x42C = params[+0xA4] (the final drive) x gear ratio.

The table has rows of six floats, one row per transmission type. The first row read from a
race dump is {0, 3.1, 1.78, 1.29, 1.0, -3.1}: neutral, gears 1 to 4, and reverse. For the
ROCKET ZX in 1st gear the dump gives ratio 3.1 x 1.1 = 3.41 and total ratio 3.41 x 3.3 =
11.253.

### Clutch and engine speed

`whatslips` (0x800E2AC4):
- The clutch torque limit is 0 when the clutch input is above 0.8, otherwise
  (0.8 - clutch) x 1.25 x the car's maximum clutch torque (type +0xA8, 1000 for the ROCKET
  ZX), scaled by the tuning clutch gain.
- The clutch speed is the driveshaft speed x total ratio. If the engine turns faster it is
  slipping against the driveline.
- With the clutch out fully or in neutral, the engine runs free: its speed is integrated
  from the engine torque alone.
- Otherwise the clutch torque is applied (positive while slipping, negative when not), and
  the engine speed locks to the clutch speed when one step would cross it.
- The engine speed never drops below 1000 rpm (104.72 rad/s, the constant at 0x801243D8).
  The idle engine speed seen in a race dump is about 103.6.

### Gear changes

Manual gears are changed by the player's gear buttons (`input-and-controls.md`). Automatic
gear choice is `autoshift` (0x800E31D4):
- factor = (throttle + 3) / 4;
- the upshift speed is tune+0x14 x params+0xAC x factor, and the downshift speed uses
  params+0xB0 the same way;
- a commanded gear of 0 or -1 is copied directly;
- from neutral or reverse it picks a gear with `find_best_gear` (0x800E313C: the lowest gear
  1..4 whose ratio keeps the scaled driveshaft speed below a limit, using table 0x80110EBC);
- above the upshift speed it calls `upshift` (0x800E30F4), below the downshift speed
  `downshift` (0x800E30AC).

Both shift functions change the gear by one within 1..4 and only when the shift lockout time
car+0x658 is earlier than the car clock. They then set the lockout to the clock + 1.0 s.

## The force pipeline

The pipeline 0x800E2A64 runs seven phases and the integrator.

**Phase A, `road`** (0x800CF06C): wheels and suspension.
- Zeroes the four body forces, then runs the wheel pre-pass (walls, below).
- For each wheel, `phys_wheel_force` (0x800C6AA0) finds the road point under the tire's
  world position.
- Compression = tire compression - road height. The wheel height car+0x5EC is
  -compression. Compression is clamped to [-3, 3]; the tire compression is stored as
  max(0, compression).
- A negative compression marks the wheel airborne: visual code 8 and road code 8.
- The wheel's air velocity is the height change x 1/dt, clamped to [-40, 40].
- Phase A ends with the car-vs-car contact test.

**Phase B, `forces1`** (0x800E23A4): tire forces and drag.
- For each wheel it builds a contact frame with `wheel_contact_frame_build` (0x800BCEE4), using
  the steer angle for the front wheels and 0 for the rear.
- It then computes the tire force. The two front forces' z part is scaled by
  1 - throttle when negative.
- Poor traction for the rear wheels comes from their road codes. If car+0x648 is set it
  calls `surface_push_apply`.
- Wind is applied only when all four road codes are 8 (fully airborne).
- Drag = +/-(base + k x s x s), with s the forward speed less a wind term. It is scaled by a
  per-car table while the wings are out (car+0x3F8), and a road-code term with the slip is
  added.

**Phase C, `forces2`** (0x800E1C30): total force.
- If the no-thrust flag is set and the rear tire forces push forward, the rear forces are
  blended toward their mean.
- Centre force = the four tire forces + gravity + drag + the summed body forces (whose
  length goes to car+0x650) + car+0x124.
- Gravity is mass x force_scale (0x80142764) down the world y axis, taken into the car's
  frame at car+0x208.

**Phase D, `antispin`** (0x800E1AA0): steering yaw and anti-spin. Skipped when car+0x7D4 bit
0x10 is set.
- Unless both front wheels are airborne, the yaw accumulator car+0x140 is reduced by the
  steering input x a speed term x min(1, anti-spin gain + throttle x 0.5). The speed term is
  a constant above speed 100 and speed x 120 below.
- When driving forward it also subtracts lateral velocity x 100 when the sideways velocity
  and yaw rate agree in sign (for drones), or the same scaled by tune +0x24 for other cars
  at throttle below 0.5.

**Phase E, `torques`** (0x800E15A0): torque sum.
- Torque = force x arm for each tire force (arm y raised by the suspension compression) and
  each body force (arm y = 0). The arms are the table at params+0x70.
- Wings: when the car is fully airborne (all wheel heights above 5) and not in battle, the
  wing state car+0x3F8 follows the wings button car+0x731. While set, a pitch and roll term
  from the car's model is added, so the player steers the car in the air. Otherwise
  car+0x3F8 is cleared.
- car+0x13C is added last.

**Phase F, `accelerations`** (0x800E1540): acceleration = force x (force_scale / mass), and
`calcaa` (0x800E1500) turns the torque into angular acceleration with the per-axis inverse
inertia of the car type.

**Phase G, `velocities`** (0x800E114C): velocity update, cap and damping.
- Local velocity += acceleration x dt. At low throttle tiny x and z components are zeroed.
- Speed car+0x3F0 = length of the velocity.
- Speed cap: over 300 ft/s the velocity is scaled back to 300 and the phase ends.
- Otherwise the angular velocity gains angular acceleration x dt, minus damping
  (0x801243BC) while there is body contact. With all four wheels in the air, or after a
  crash, it is also reduced by |w|^2 x a drag constant.
- Below speed 3 the car is stopped when throttle is above 0.5 or the car is upside down,
  and its spin is zeroed when upside down (up y < -0.75).

**Integrator, `positions`** (0x800D0424, `game/physics/positions.c`):
- saves the position;
- takes the local velocity and acceleration into world space;
- position += world velocity x dt;
- rotates the orientation by angular velocity x dt (`rotateuv`, 0x800D03DC; each axis
  skipped inside a +/-1e-4 dead zone);
- in stunt mode (game mode 4) also adds to the Euler angle sum car+0x2E0;
- re-normalises the matrix every 1,024th step (frame counter & 1023 == 1023), with the
  three factors at 0x80124118 (`car_orientation_renormalize`, 0x800CF290) or by 1/|row|;
- takes the world velocity back into the car's frame;
- turns the largest tire compression excess over 0.5 into a lift of the car along its up
  axis, and resets the four entries to 0.5;
- rebuilds the world positions of the four tire contact points and the four body corners.

All of this is single precision with no fused multiply-add. A port that wants identical
results must keep the ROM's operation order and must not let the compiler contract
multiplies and adds.

## Contact with the track

The track's collision data is a grid of cells, each holding a list of faces (see
`tracks-and-roads.md`). A face's type is `flags & 15`. Flag 0x2000 marks a wall, 0x1000 a
path face, 0x8000 negates the slope.

`phys_wheel_force` (0x800C6AA0) finds the road under one wheel:
- the wheel's x and z select a grid cell (cached per wheel at car+0x3A0);
- each face whose type is not 5, 6 or 15 is tested with `trk_poly_test` (0x800C3AD0);
- the nearest hit deeper than -5 (search starts at depth 250) gives the road point, the face
  basis and the face hint;
- the face fills the road code (its type), the visual code, the slope and the surface
  attribute;
- with no face the codes are 0, the point is 200 units below the wheel and the basis is the
  identity (0x8011418C);
- faces of type 3, 4 and 7 under 0.25 are triggers (below).

`wheel_pre_pass` (0x800C6404, `game/physics/pa_wheel_pre_pass.c`) is the body-vs-track
pre-pass of phase A:
- the four wheel positions pick grid cells, and each face in them (not a wall, not type 15)
  is tested with `phys_face_contact` (0x800C5644);
- a pending contact is applied with `phys_contact_apply` (0x800C36A0);
- each wall face is tested against every wheel's movement since the last tick; a wheel that
  crossed into the wall produces a contact that is applied.

`phys_face_contact` takes the four body corners and the same corners pushed along the car's
up axis (by -3 for face types 5 and 6, else -4.5 or -0.5) as an 8-corner box. Each box edge
that crosses the face plane is clipped against the face outline, and the deepest corner
moving into the face wins. If a contact is already pending, the shallower of the two is
applied and the function calls itself for the other, so at most one face stays pending.

`phys_contact_apply` moves the car and all its corners out of the face along the face normal
and sets bit 0x100000 in car+0x7D4. The corner's velocity, in face space, gets a response of
-v x k. k depends on the face type, the mass and the corner's alignment with the normal.
The result is added to that corner's body force.

### Trigger faces

| face type | effect (only when the race record's +0x358 and +0x359 are clear and car+0x6C4 is -1) |
|---|---|
| 4 | water: sets the crash byte car+0x640; in stunt and battle modes also calls the overlay hit function 0x803914B4 |
| 7 | respawn: sets car+0x6CD and starts a respawn |
| 3 | respawn with a sound (sound 21 for a local player) |

Road codes 1 and 2 under both rear wheels raise the engine torque by 1.5 (see Engine
torque). What surfaces those codes stand for is not named in the code.

### Surface push

`surface_push_apply` (0x800E1F80) handles boost and wind strips. The push record at
car+0x648 holds a magnitude (flag bits 11..15) and a direction.
- With flag 0x10 and a magnitude x 8 above 50, it adds a mass-scaled force that drives the
  car's speed along the direction toward magnitude x 1.4667 ft/s.
- Otherwise it counts unloaded wheels on a surface flagged 0x30. Three or more add torque;
  fewer add a 30 x mass force to each such wheel.

## Car against car

`phys_phase_a_tail` (0x800CED3C) runs at the end of phase A, and from the sim step for cars
that are not stepped this tick.
- It returns at once in game mode 2, when car+0x7EA is 0, or when the lock byte 0x8017A4D8
  is set outside game mode 1.
- For every later car with car+0x7C8 and car+0x7EA set, whose bounding spheres (radius
  car+0x654) overlap, it takes each of this car's body corners into the other car's frame and
  tests it with `PointInBody`.
- The first corner inside calls `setFBCollisionForce` (0x800CE358) and ends the test. The
  same is then tried with the roles swapped.

`setFBCollisionForce` builds a force from the relative velocity (x and z clamped to
+/-4000), a 20,000 x overlap spring term at the box edge and y = 100 x velocity. It splits
the force by the mass ratio and applies it to the two cars in opposite directions. A hard hit
sets both cars' crash byte. If the contact is inside the other body both ways, `ForceApart`
pushes them apart instead. The battle ram weapon also acts here (`battle-mode.md`).

## Crash detection

`crash_detect` (0x800E0B20, `game/crash/crash_detect.c`) runs after the pipeline for every
car. It does nothing while the record's +0x359 is set.

1. Wheel load levels. Each tire compression is compared with three tuning values
   (0x80124394, 0x80124398, 0x8012439C). car+0x642 gets the highest level reached (0..3)
   and car+0x644 the mask of wheels that reached it.
2. Body impact. The centre force length is reduced when 3 or 4 of the corner force
   vectors are long (tuning values 0x801243A0..0x801243A8).
3. Crash. Outside battle mode the crash byte car+0x640 is set to 1 when that value
   exceeds car+0x63C, the speed car+0x3F0 exceeds 400, or the yaw rate car+0x50 is beyond
   +/-10. A human car is exempt while 0x80142B00 is set.
4. Roof. car+0x641 is cleared. When one of four corner heights is below -700, a roof
   score of 1..3 is built from the wheel heights. A slow, nearly stopped or upside-down car
   (thresholds 5, 40, 100 and the tuning values 0x801243AC, 0x801243B0) then crashes, and
   car+0x641 may be set.

In stunt and battle modes the first crash also calls the overlay function 0x803914B4. Other
code that sets the crash byte: the car-vs-car force above, the water face, and battle damage.
The wreck timer, the explosion and the respawn that follow a crash are described in
`race-rules.md`.

## Misleading names

These names in the ROM's function list do not describe what the function does:

| address | name | what it is |
|---|---|---|
| 0x800AB70C | `scene_node_create_for_views` | creates a scene node and returns its handle (car-select stat bars) |
| 0x800AB7D8 | `venue_object_node_activate` | initialises a level object node from its metadata |
| 0x800ABCC8 | `venue_object_spawn_node` | spawns one level object from a placement record |
| 0x8010C6C8 | `car_proximity_test` | tests whether a car is within reach of a point |
| 0x800B9A0C | `road_node_section_find` | finds the route section that contains a position |
| 0x800A9390 / 0x800A99C8 | `build_tree` / `_tr_flush_block` | zlib deflate, not crash code |
| 0x800A51E0 | `heap_compact` | heap compaction, not damage visuals |

## Not known

- What the road codes 1 and 2 (the torque bonus surfaces) are called in the original data.
- The meaning of the second tuning table's fields beyond those named above.
- car+0x731 and car+0x3F8 are called the wings button and wing state here because of how
  they are used (held button, active only in the air, adds pitch and roll control, changes
  drag, and the stunt scoring's "wings" bonuses). The code itself has no name for them.
