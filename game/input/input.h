/* ============================================================================
 * gamecore/input/input.h — Rush 2049 controller path (input thread + game-side
 * latch + per-player binding records + car pedal/steer/gear mapping).
 *
 * Every function here is a hand decomp (tier T1) of N64 code in the main
 * segment, operating on the core RDRAM mirror at the ROM's own addresses
 * (gc_r32/gc_w32 ...), so state layout is byte-exact by construction.
 * Validation: gamecore/input/test.sh (RDRAM replay of an m64hi run with a
 * scripted buttons sequence, docs/049-hud-minimap-input.md).
 *
 * Call order per 60 Hz retrace, as on the N64:
 *   input thread (0x800E7808):  in_pad_read(pads)   -> in_pad_process()
 *   game frame:                 in_process_inputs()  (calls in_controller_poll)
 *   physics per-retrace walker: in_car_controls()    (pedals/steer/gear)
 * ==========================================================================*/
#ifndef GAMECORE_INPUT_H
#define GAMECORE_INPUT_H
#include "../core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- RDRAM addresses (all verified in docs/049 by watch/dump) ----------- */
/* boot-segment data */
#define IN_A_TICK          0x8002EB64u /* u32 retrace tick (+2 per VI frame)  = [0x8002E8E8+0x27C] */
#define IN_A_TICKS_PER_SEC 0x8002AFB4u /* f32 60.0 */
/* main-segment globals (flags) */
#define IN_A_SIQ_CREATED   0x8011194Cu /* s8 */
#define IN_A_BITPATTERN    0x80111950u /* u8 osContInit bit pattern */
#define IN_A_INIT_DONE     0x80111954u /* s8 input_init has run */
#define IN_A_LAST_INPUT    0x80111958u /* u32 tick of last non-zero buttons (attract timeout) */
#define IN_A_RESET_LAST    0x8011195Cu /* s8 request: refresh LAST_INPUT */
#define IN_A_SUPPRESS      0x80111960u /* u8 frames of forced-zero game input */
#define IN_A_REQUERY_CNT   0x80111964u /* u8 counts pad reads; re-query status at 30 */
#define IN_A_MUTEX_MADE    0x80111968u /* s8 */
#define IN_A_REMAP         0x8011FAD4u /* u32[19] raw OSContPad bit for game bit i */
#define IN_A_REPEAT_SEC    0x80123F94u /* f32 0.2 auto-repeat delay (seconds) */
#define IN_A_STEER_K       0x80124498u /* f32[5] steering deadzone/hysteresis consts */
#define IN_A_BRAKE_MIN     0x801244ACu /* f32 0.2 analog brake threshold */
/* thread side (written by the input thread) */
#define IN_A_CUR           0x8013FED0u /* u32[4] current game buttons (+stick-dpad bits) */
#define IN_A_EDGE          0x801403C0u /* u32[4] newly pressed this read */
#define IN_A_FSTICK        0x80140620u /* f32[4][2] normalised stick (-1..1) */
#define IN_A_CONT_STATUS   0x80149440u /* OSContStatus[4] {u16 type,u8 status,u8 errno} */
#define IN_A_CALIB         0x80149AF8u /* s8[4][2] adaptive stick range, starts 70, max 127 */
#define IN_A_LATCH         0x80149B10u /* u32[4] presses since last game poll */
#define IN_A_PREV          0x80149B30u /* u32[4] previous read's buttons */
#define IN_A_STICKB        0x80149B50u /* s8[4][2] raw stick bytes */
#define IN_A_OR_ENABLE     0x80149B64u /* s8[4] port contributes to the ANY_* words */
#define IN_A_STICK_DPAD    0x80149B74u /* s8[4] stick also drives d-pad bits */
#define IN_A_REPEAT_TS     0x80149B90u /* u32[4][32] press tick per bit (port*0x80+bit*4) */
#define IN_A_PAD           0x80156CF0u /* PadState[4], stride 0x10 (below) */
/* game side (written by controller_poll) */
#define IN_A_ANY_CUR       0x80156944u /* u32 OR of enabled ports' buttons */
#define IN_A_ANY_EDGE      0x8015694Cu /* u32 */
#define IN_A_ANY_REPEAT    0x80149784u /* u32 */
#define IN_A_G_STICK       0x80156958u /* f32[4][2] */
#define IN_A_G_CUR         0x80156978u /* u32[4] */
#define IN_A_G_EDGE        0x80156998u /* u32[4] */
#define IN_A_G_REPEAT      0x80143A00u /* u32[4] press + auto-repeat pulses */
/* player binding records (gTrackDataA area) */
#define IN_A_NPLAYERS      0x8014A108u /* s16 */
#define IN_A_RACE_KIND     0x8014A110u /* u32 (2 / 6 disable the 0x731 / 0x732 bytes) */
#define IN_A_REC           0x8014A118u /* PlayerRec[], stride 0x4C (below) */
#define IN_REC_STRIDE      0x4Cu
#define IN_A_CARS          0x8014A250u /* car structs, stride 0x808 */
#define IN_CAR_STRIDE      0x808u
#define IN_A_GAME_CAR      0x80152818u /* game_car[], stride 0x3B8 */
#define IN_GAME_CAR_STRIDE 0x3B8u
#define IN_A_FREEZE_CTRL   0x8013FECBu /* s8: zero all car controls */
#define IN_A_NO_BRAKE      0x8013F2FCu /* s8: force brake 0 */
#define IN_A_MIRROR_A      0x80151AD8u /* s8 steering mirror flag */
#define IN_A_MIRROR_B      0x80140A04u /* s8 steering mirror flag */
#define IN_A_MIRROR_C      0x8013F1D9u /* s8 steering mirror flag (both A&B set) */
#define IN_A_WALK_DISABLE  0x801170FCu /* u32 */
#define IN_A_GSTATE        0x801174B4u /* u32 game state bitmask (bit 3 = controls off) */

/* PadState @ IN_A_PAD + port*0x10 */
#define IN_PAD_CONNECTED 0x0  /* s8 */
#define IN_PAD_BUTTONS   0x4  /* u32 remapped game bits */
#define IN_PAD_SX        0x8  /* s8 */
#define IN_PAD_SY        0x9  /* s8 */
#define IN_PAD_PEDAL_C   0xC  /* u8 (always 0 on N64 pads; read by pedal types 0x15) */
#define IN_PAD_PEDAL_D   0xD  /* u8 (type 0x16) */
/* PlayerRec @ IN_A_REC + r*0x4C */
#define IN_REC_CAR       0x00 /* u8 car index */
#define IN_REC_PORT      0x01 /* u8 controller port, 5 = none */
#define IN_REC_EDGE      0x04 /* u32 */
#define IN_REC_CUR       0x08 /* u32 */
#define IN_REC_REPEAT    0x0C /* u32 */
#define IN_REC_SX        0x10 /* f32 */
#define IN_REC_SY        0x14 /* f32 */
#define IN_REC_GAS       0x18 /* u32 gas: button mask, or 0x13/0x19 = stick Y, 0x15/0x16 pedal byte */
#define IN_REC_BRAKE     0x1C /* u32 brake: same encoding (stick: -Y) */
#define IN_REC_STEER     0x20 /* u32 steering curve: 0x19 = linear w/ deadzone, else cubic */
#define IN_REC_GEARUP    0x24 /* u32 mask (edge) */
#define IN_REC_GEARDN    0x28 /* u32 mask (edge) */
#define IN_REC_REVERSE   0x2C /* u32 mask (held): gear -1 and full gas */
#define IN_REC_BTN732    0x30 /* u32 mask (edge) -> car+0x732 */
#define IN_REC_BTN731    0x3C /* u32 mask (held) -> car+0x731 */
/* car fields touched */
#define IN_CAR_STEER     0x720 /* f32 */
#define IN_CAR_BRAKE     0x728 /* f32 */
#define IN_CAR_GAS       0x72C /* f32 */
#define IN_CAR_GEAR      0x730 /* s8: -1 reverse, 1..4 */
#define IN_CAR_731       0x731
#define IN_CAR_732       0x732
#define IN_CAR_640       0x640 /* s8: skip gear logic */
#define IN_CAR_GCAR      0x7C6 /* s16 index into game_car[] */

/* Game button bits (game bit i <- raw OSContPad bit REMAP[i], RDRAM 0x8011FAD4) */
#define IN_B_START 0x00001u
#define IN_B_A     0x00002u
#define IN_B_B     0x00004u
#define IN_B_Z     0x00080u
#define IN_B_L     0x00100u
#define IN_B_R     0x00200u
#define IN_B_DU    0x00400u
#define IN_B_DD    0x00800u
#define IN_B_DL    0x01000u
#define IN_B_DR    0x02000u
#define IN_B_CU    0x04000u
#define IN_B_CD    0x08000u
#define IN_B_CL    0x10000u
#define IN_B_CR    0x20000u
#define IN_B_RST   0x40000u  /* hw reserved bit 0x0080 (L+R+START reset): recalibrates sticks */

/* libultra OSContPad (host struct; N64 layout is u16,s8,s8,u8 + pad) */
typedef struct { u16 button; s8 stick_x; s8 stick_y; u8 errnum; } InContPad;

/* ROM-data constants (values read from RDRAM; test_input verifies them against
 * a full dump). in_seed_rdram() writes them into the mirror for host runs where
 * the compressed main segment's data was never "loaded". */
extern const u32 in_rom_remap[19];
void in_seed_rdram(void);

/* Convert a mupen64plus BUTTONS value (low 16 = m64p button bits, 16..23 X,
 * 24..31 Y) to what osContGetReadData delivers: button = bswap16. Host/test
 * helper for the m64p input plugin convention (not game code). */
InContPad in_pad_from_m64p(u32 v);

/* 0x800C9590 stick_normalize: clamp((f32)raw * scale / range, -scale, scale) */
f32  in_stick_normalize(s32 raw, f32 scale, f32 range);
/* 0x800E73D8 pad_read, post-osContGetReadData part (osCont* I/O done by the
 * host, which passes the four OSContPad records). Also runs the 30-read
 * status re-query counter; `status_errno` (may be NULL) is the host's fresh
 * OSContStatus errno per port, applied when the counter fires. Returns 1. */
s32  in_pad_read(const InContPad pads[4], const u8* status_errno);
/* 0x800E7134 pad_process: stick->dpad, calibration, edges, latch, stick floats */
void in_pad_process(void);
/* 0x800E7038 input_init (first-call init: calibration 70, mutex flag) */
void in_input_init(void);
/* 0x800C95DC controller_poll: game-side snapshot + 12-tick auto-repeat */
void in_controller_poll(void);
/* 0x800C997C process_inputs: controller_poll + copy into player records */
void in_process_inputs(void);
/* 0x800E6460 car_pedals(car, rec)    -> car+0x72C gas, +0x728 brake (1/15 steps) */
void in_car_pedals(u32 car, u32 rec);
/* 0x800E627C car_steer(car, rec)     -> car+0x720 (cubic curve, 1/127 steps, hysteresis) */
void in_car_steer(u32 car, u32 rec);
/* 0x800E681C car_controls: walk player records -> pedals, steer, gear, 0x731/0x732 */
void in_car_controls(void);

#ifdef __cplusplus
}
#endif
#endif
