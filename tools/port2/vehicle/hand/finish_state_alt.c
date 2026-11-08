/* finish_state_alt @ 0x800F8B70 (556 B) — hand decompilation from the ROM
 * disassembly. Pause/finish screen state: one-time menu init (first valid of
 * 7 entries via func_800F84B0), then either the race-reset teardown (when
 * gRaceResetFlag) or the per-mode follow-up. IPA callee: func_800F857C ($s0). */
#include "types.h"

extern void func_800F857C(s32 a);              /* IPA $s0 */
extern s32 func_800F84B0(s32 i);
extern s32 sound_control(s32 a, s32 b, void *c, s32 d);
extern void func_800CFCA8(void);
extern s32 osRecvMesg(void *mq, void *msg, s32 flags);
extern s32 osJamMesg(void *mq, void *msg, s32 flags);
extern u8 *func_80091B00(void);
extern void func_800B912C(s32 a);
extern void entity_transform_apply(u32 e, s32 b);
extern void func_800B0580(void);
extern void wheel_render_full(s32 a);
extern void sound_stop(s32 h);
extern void func_800F7448(s32 a);
extern void audio_update_d(void);
extern void func_800F87A0(void);
extern void resource_type_select(s32 a);

extern s8 D_80114728;
extern s32 D_801391E0;
extern u8 gPauseState[];
extern s32 D_8011472C;
extern s8 gRaceResetFlag;
extern u8 gRaceControlData[], gRenderSync[];
extern s8 D_8014978C;
extern u32 D_801391F0;
extern s16 D_80151AD0;
extern s32 D_801541A4;
extern s32 D_801174BC;
extern s32 gstate_requested;
extern s32 D_80138870;
extern u32 D_8015694C;

void finish_state_alt(void)
{
    s32 i;
    u8 *msg;
    u32 e;

    if (D_80114728 == 0) {
        func_800F857C(1);
        D_801391E0 = 0;
        if (func_800F84B0(0) == 0) {
            for (;;) {
                i = D_801391E0 + 1;
                D_801391E0 = i;
                if (i >= 7) {
                    D_801391E0 = 0;
                    break;
                }
                if (func_800F84B0(i) != 0) {
                    break;
                }
            }
        }
        D_8011472C = sound_control(0, 0, gPauseState, 1);
        D_80114728 = 1;
    }
    func_800CFCA8();
    if (gRaceResetFlag != 0) {
        osRecvMesg(gRaceControlData, 0, 1);
        msg = func_80091B00();
        msg[2] = 1;
        osJamMesg(gRaceControlData, 0, 0);
        osJamMesg(gRenderSync, msg, 0);
        func_800B912C(D_8014978C);
        while ((e = D_801391F0) != 0) {
            entity_transform_apply(e, 1);
        }
        func_800B0580();
        D_80151AD0 = 1;
        wheel_render_full(1);
        if (D_801541A4 != 0) {
            sound_stop(D_801541A4);
            D_801541A4 = 0;
        }
        func_800F7448(1);
        D_801174BC = 1;
        audio_update_d();
        gstate_requested = 4;
    } else if (D_80138870 == 1) {
        func_800F87A0();
    } else if (D_80138870 == 2) {
        if (D_8015694C & 7) {
            resource_type_select(4);
            func_800F857C(1);
        }
    }
}
