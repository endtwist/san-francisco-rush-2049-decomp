/* game/audio/sound_cmd_thread.c — HAND decompilation (game-side sound-command thread).
 *   function : sound_cmd_thread   ROM addr 0x800992AC   size 2180
 *   why      : the second audio stub of the decompiled boot (docs/072 sec. 6): thread id 10, pri 10,
 *              created by the graphics start-up 0x800C8B8C. The vehicle batch lists the address as
 *              "entity_ai_pathfind" (UNTESTED, no usable candidate). Written from the disassembly
 *              (tools/playable/mdis.py 0x800992AC fn).
 *   what     : osCreateMesgQueue(0x801427A8, 0x80142B70, 128); osScAddClient(0x8002E8E8 scheduler,
 *              client node at sp+0xC8, 0x801427A8). Then for ever: receive a message pointer into
 *              sp+0xC4 (blocking). A scheduler retrace message (s16 type == 1) runs the per-frame
 *              sound update sound_frame_update. Anything else is a command block (s16 -1, u8 opcode at
 *              +2, u8 busy flag at +3, operands from +4): take the command lock 0x80142728
 *              (blocking receive, message discarded), dispatch the opcode through the 12-entry
 *              table 0x80123A8C, then clear the busy byte and give the lock back (osSendMesg,
 *              NOBLOCK). Opcodes (current song 0x80110240, active sound list head *(0x80144028),
 *              second list head *(0x80144C58), node: +0 next, +0x10 state, +0x14 / +0x34 / +0x38
 *              match keys, +0x18 paused, +0x19 pitch flag, +0x1A refcount, +0x20 / +0x24 / +0x28 /
 *              +0x2C / +0x30 parameters, +0x3C voice handle):
 *                0  start song +4 (when it differs from the current one and none is playing):
 *                   music_start(song, (s8)+8)
 *                1  stop music (when one is playing): music_stop(), current = -1
 *                2  start sound +0x14 (refcount -1; parameters from +8/+0xC/+0x10; restarts or
 *                   frees a matching node of either list first)
 *                3  sound +4 voice start (audio_state_save -> handle; relink into the active list;
 *                   priority / bus route when not default; state 2)
 *                4  update sound +0x14 parameters (+4 / +8 / +0xC / +0x10, -2.0 = unchanged)
 *                5  stop sound +4 (timing sync, then pitch-release or free)
 *                6  free sound +4 (timing sync when playing)
 *                7  stop everything: mark every node of 0x80149868 (+0xE = 1), voices_stop_all,
 *                   free both lists
 *                8  pause all (bus route 0.0 on playing nodes, +0x18 = 1)
 *                9  resume all (bus route +0x30 on paused playing nodes, +0x18 = 0)
 *               10  music_track_control(+4, (u32)(+8 * 1000.0f), (s8)+0xC, (s8)+0xD)
 *               11  gfx_setup_e700((s8)+4)  (registry name; the master-volume style setter)
 *              >=12 nothing.
 *              The ROM keeps f24 = 0.0f, f26 = -2.0f ("unchanged") and fp = 0x80144020 (list
 *              block; head at +8) in callee-saved registers; audio_effect_setup 0x80095800 and
 *              audio_pitch_adjust 0x800959DC take their node in s0 (IPA, ipa_maps.txt).
 *              ROM-exact frame (0xD0): the received message word at sp+0xC4 and the scheduler
 *              client node at sp+0xC8 are address-taken locals; a0 is spilled to its home slot.
 *   host     : the loop never returns; under the threaded boot (docs/072, boot_run) the blocking
 *              osRecvMesg parks this thread like libultra does. The oracle validates the loop body
 *              with inject= (the first receives answered with real messages, stop at the next).
 */
#include "pp_rt.h"

#define CUR_SONG   0x80110240u
#define LISTBLK    0x80144020u          /* fp in the ROM; active list head at +8 */
#define LIST2      0x80144C58u
#define CMDQ       0x801427A8u
#define CMDLOCK    0x80142728u
#define UNCHANGED  (-2.0f)

static void dispatch(u32 msg);
void musyx_sound_cmd_handle(u32 msg);

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_sound_cmd_thread(u32 a0)
{
    PP_FRAME_ROM(fp, 0xD0);
    pp_st_u32(fp + 0xD0, a0);
    pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(CMDQ), pp_ai(0x80142B70u), pp_ai(0x80));
    pp_call_v(0x800005D4u, "iii", "osScAddClient", 3, pp_ai(0x8002E8E8u), pp_ai(fp + 0xC8), pp_ai(CMDQ));
    for (;;) {
        u32 msg;
        pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(CMDQ), pp_ai(fp + 0xC4), pp_ai(1));
        msg = pp_ld_u32(fp + 0xC4);
        musyx_sound_cmd_handle(msg);
    }
}

/* The loop body for one received message (0x800992F8..: everything between two receives on
 * CMDQ). Split out so the host driver of the snapshot path (game/audio audio_thread.c
 * gc_sound_cmd_step, docs/063 sec. 12) runs exactly this code per message; no frame of its own
 * (the ROM body uses the thread's frame, which only holds the received word). */
void musyx_sound_cmd_handle(u32 msg)
{
    if (pp_ld_s16(msg) == 1) {
        pp_call_v(0x80098FB8u, "", "sound_frame_update", 0);
        return;
    }
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(CMDLOCK), pp_ai(0), pp_ai(1));
    dispatch(msg);
    pp_st_u8(msg + 3, 0);
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(CMDLOCK), pp_ai(0), pp_ai(0));
}

/* ---- the command handlers (dispatch and the opcode bodies) ---- */
static void effect_setup(u32 node) { pp_call_v(0x80095800u, "i", "audio_effect_setup", 1, pp_ai(node)); }

/* the two match loops of opcode 2: a node of `head`'s list other than obj, with the state test
 * `want` (0 = any nonzero state, 1 = state == 1), equal keys +0x34 / +0x38 / +0x14 */
static u32 find_match(u32 s4, u32 obj, int want1)
{
    while (s4 != 0) {
        if (s4 != obj) {
            u32 st = pp_ld_u32(s4 + 0x10);
            if ((want1 ? st == 1 : st != 0) &&
                pp_ld_u32(obj + 0x34) == pp_ld_u32(s4 + 0x34) &&
                pp_ld_u32(obj + 0x38) == pp_ld_u32(s4 + 0x38) &&
                pp_ld_u32(obj + 0x14) == pp_ld_u32(s4 + 0x14))
                return s4;
        }
        s4 = pp_ld_u32(s4);
    }
    return 0;
}

static void op_start_sound(u32 msg)
{
    u32 s3 = pp_ld_u32(msg + 0x14), s4, v1, v0;
    f32 f0;
    pp_st_u8(s3 + 0x1A, (u8)(pp_ld_u8(s3 + 0x1A) - 1));
    s3 = pp_ld_u32(msg + 0x14);
    if (pp_ld_u32(s3 + 0x10) == 0) { effect_setup(s3); return; }
    pp_st_f32(s3 + 0x24, pp_ld_f32(msg + 8));
    pp_st_f32(pp_ld_u32(msg + 0x14) + 0x28, pp_ld_f32(msg + 0xC));
    pp_st_f32(pp_ld_u32(msg + 0x14) + 0x2C, 0.0f);
    pp_st_f32(pp_ld_u32(msg + 0x14) + 0x30, 1.0f);
    v1 = pp_ld_u32(msg + 4);
    if (v1 != 0) {
        s4 = pp_ld_u32(LISTBLK + 8);
        if (s4 != 0)
            s4 = find_match(s4, pp_ld_u32(msg + 0x14), 0);
        if (s4 == 0) {
            s4 = pp_ld_u32(LIST2);
            if (s4 != 0)
                s4 = find_match(s4, pp_ld_u32(msg + 0x14), 1);
        }
        if (s4 != 0) {
            v0 = pp_ld_u32(s4 + 0x10);
            if (v0 == 2 || v0 == 1) {
                if (v1 == 2) {
                    effect_setup(pp_ld_u32(msg + 0x14));
                    if (pp_ld_u32(s4 + 0x10) == 1)
                        pp_st_f32(s4 + 0x20, -1.0f);
                    return;
                }
                if (v0 == 2)
                    pp_call_v(0x80095924u, "i", "audio_timing_sync", 1, pp_ai(pp_ld_u32(s4 + 0x3C)));
            }
            effect_setup(s4);
        }
    }
    f0 = pp_ld_f32(msg + 0x10);
    if (f0 == UNCHANGED)
        pp_st_f32(pp_ld_u32(msg + 0x14) + 0x2C, 0.0f);
    else
        pp_st_f32(pp_ld_u32(msg + 0x14) + 0x2C, f0);
    pp_st_u32(pp_ld_u32(msg + 0x14) + 0x10, 3);
}

static void op_voice_start(u32 msg)
{
    u32 s3 = pp_ld_u32(msg + 4), s4;
    f32 f0;
    pp_st_u8(s3 + 0x1A, (u8)(pp_ld_u8(s3 + 0x1A) - 1));
    s3 = pp_ld_u32(msg + 4);
    if (pp_ld_u32(s3 + 0x10) == 0) { effect_setup(s3); return; }
    {
        u32 h = pp_call_i(0x80095D04u, "iff", "audio_state_save", 3, pp_ai(pp_ld_u32(s3 + 0x34)),
                          pp_af(pp_ld_f32(s3 + 0x24)), pp_af(pp_ld_f32(s3 + 0x28)));
        pp_st_u32(pp_ld_u32(msg + 4) + 0x3C, h);
    }
    s3 = pp_ld_u32(msg + 4);
    s4 = s3;
    if (pp_ld_u32(s3 + 0x3C) == 0xFFFFFFFFu) return;
    pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(pp_ld_u32(s3 + 8)), pp_ai(s3));
    pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(LISTBLK), pp_ai(s4), pp_ai(pp_ld_u32(LISTBLK + 8)));
    pp_st_u32(s4 + 8, LISTBLK);
    s3 = pp_ld_u32(msg + 4);
    f0 = pp_ld_f32(s3 + 0x2C);
    if (!(0.0f == f0)) {
        pp_call_v(0x80095A24u, "if", "sound_priority_set", 2, pp_ai(pp_ld_u32(s3 + 0x3C)), pp_af(f0));
        s3 = pp_ld_u32(msg + 4);
    }
    f0 = pp_ld_f32(s3 + 0x30);
    if (!(1.0f == f0)) {
        pp_call_v(0x8009570Cu, "if", "audio_bus_route", 2, pp_ai(pp_ld_u32(s3 + 0x3C)), pp_af(f0));
        s3 = pp_ld_u32(msg + 4);
    }
    pp_st_u32(s3 + 0x10, 2);
    pp_st_f32(pp_ld_u32(msg + 4) + 0x20, pp_ld_f32(0x80152748u));
}

static void op_update_sound(u32 msg)
{
    u32 s3 = pp_ld_u32(msg + 0x14), v1;
    f32 f0;
    pp_st_u8(s3 + 0x1A, (u8)(pp_ld_u8(s3 + 0x1A) - 1));
    s3 = pp_ld_u32(msg + 0x14);
    v1 = pp_ld_u32(s3 + 0x10);
    if (v1 == 0) { effect_setup(s3); return; }
    f0 = pp_ld_f32(msg + 4);
    if (!(UNCHANGED == f0)) {
        if (v1 == 2) {
            pp_call_v(0x80095BFCu, "if", "audio_buffer_manage", 2, pp_ai(pp_ld_u32(s3 + 0x3C)), pp_af(f0));
            s3 = pp_ld_u32(msg + 0x14);
            f0 = pp_ld_f32(msg + 4);
        }
        pp_st_f32(s3 + 0x24, f0);
    }
    f0 = pp_ld_f32(msg + 8);
    if (!(UNCHANGED == f0)) {
        s3 = pp_ld_u32(msg + 0x14);
        if (pp_ld_u32(s3 + 0x10) == 2) {
            u32 bits; memcpy(&bits, &f0, 4);
            pp_call_v(0x80095B10u, "ii", "audio_stream_control", 2, pp_ai(pp_ld_u32(s3 + 0x3C)), pp_ai(bits));
            s3 = pp_ld_u32(msg + 0x14);
            f0 = pp_ld_f32(msg + 8);
        }
        pp_st_f32(s3 + 0x28, f0);
    }
    f0 = pp_ld_f32(msg + 0xC);
    if (!(UNCHANGED == f0)) {
        s3 = pp_ld_u32(msg + 0x14);
        if (pp_ld_u32(s3 + 0x10) == 2) {
            pp_call_v(0x80095A24u, "if", "sound_priority_set", 2, pp_ai(pp_ld_u32(s3 + 0x3C)), pp_af(f0));
            s3 = pp_ld_u32(msg + 0x14);
            f0 = pp_ld_f32(msg + 0xC);
        }
        pp_st_f32(s3 + 0x2C, f0);
    }
    f0 = pp_ld_f32(msg + 0x10);
    if (UNCHANGED == f0) return;
    s3 = pp_ld_u32(msg + 0x14);
    if (pp_ld_u32(s3 + 0x10) == 2 && pp_ld_s8(s3 + 0x18) == 0) {
        pp_call_v(0x8009570Cu, "if", "audio_bus_route", 2, pp_ai(pp_ld_u32(s3 + 0x3C)), pp_af(f0));
        s3 = pp_ld_u32(msg + 0x14);
        f0 = pp_ld_f32(msg + 0x10);
    }
    pp_st_f32(s3 + 0x30, f0);
}

static void op_stop_sound(u32 msg)
{
    u32 s3 = pp_ld_u32(msg + 4);
    pp_st_u8(s3 + 0x1A, (u8)(pp_ld_u8(s3 + 0x1A) - 1));
    s3 = pp_ld_u32(msg + 4);
    if (pp_ld_u32(s3 + 0x10) == 0) { effect_setup(s3); return; }
    pp_call_v(0x80095924u, "i", "audio_timing_sync", 1, pp_ai(pp_ld_u32(s3 + 0x3C)));
    s3 = pp_ld_u32(msg + 4);
    if (pp_ld_s8(s3 + 0x19) != 0)
        pp_call_v(0x800959DCu, "i", "audio_pitch_adjust", 1, pp_ai(s3));
    else
        effect_setup(s3);
}

static void op_free_sound(u32 msg)
{
    u32 s3 = pp_ld_u32(msg + 4), v0;
    pp_st_u8(s3 + 0x1A, (u8)(pp_ld_u8(s3 + 0x1A) - 1));
    s3 = pp_ld_u32(msg + 4);
    v0 = pp_ld_u32(s3 + 0x10);
    if (v0 == 0) { effect_setup(s3); return; }
    if (v0 == 2) {
        pp_call_v(0x80095924u, "i", "audio_timing_sync", 1, pp_ai(pp_ld_u32(s3 + 0x3C)));
        s3 = pp_ld_u32(msg + 4);
    }
    effect_setup(s3);
}

static void free_list(u32 s4)
{
    while (s4 != 0) {
        u32 s3 = pp_ld_u32(s4);
        effect_setup(s4);
        s4 = s3;
    }
}

static void op_stop_all(void)
{
    for (u32 v0 = pp_ld_u32(0x80149868u); v0 != 0; v0 = pp_ld_u32(v0))
        pp_st_u8(v0 + 0xE, 1);
    pp_call_v(0x800958B8u, "", "voices_stop_all", 0);
    free_list(pp_ld_u32(LISTBLK + 8));
    free_list(pp_ld_u32(LIST2));
}

static void op_pause_all(void)
{
    u32 s4, s3;
    for (s4 = pp_ld_u32(LISTBLK + 8); s4 != 0; s4 = s3) {
        u32 st = pp_ld_u32(s4 + 0x10);
        s3 = pp_ld_u32(s4);
        if (st == 2)
            pp_call_v(0x8009570Cu, "if", "audio_bus_route", 2, pp_ai(pp_ld_u32(s4 + 0x3C)), pp_af(0.0f));
        pp_st_u8(s4 + 0x18, 1);
    }
    for (s4 = pp_ld_u32(LIST2); s4 != 0; s4 = s3) {
        s3 = pp_ld_u32(s4);
        pp_st_u8(s4 + 0x18, 1);
    }
}

static void op_resume_all(void)
{
    u32 s4, s3;
    for (s4 = pp_ld_u32(LISTBLK + 8); s4 != 0; s4 = s3) {
        s8 paused = pp_ld_s8(s4 + 0x18);
        s3 = pp_ld_u32(s4);
        if (paused != 0 && pp_ld_u32(s4 + 0x10) == 2) {
            pp_st_u8(s4 + 0x18, 0);
            pp_call_v(0x8009570Cu, "if", "audio_bus_route", 2, pp_ai(pp_ld_u32(s4 + 0x3C)), pp_af(pp_ld_f32(s4 + 0x30)));
        }
    }
    for (s4 = pp_ld_u32(LIST2); s4 != 0; s4 = s3) {
        s3 = pp_ld_u32(s4);
        pp_st_u8(s4 + 0x18, 0);
    }
}

/* one command (the body between the lock receive and the lock send) */
static void dispatch(u32 msg)
{
    u32 a0, v1;
    switch (pp_ld_u8(msg + 2)) {
    case 0:
        a0 = pp_ld_u32(CUR_SONG);
        v1 = pp_ld_u32(msg + 4);
        if (a0 == v1 || (s32)a0 >= 0) break;
        pp_st_u32(CUR_SONG, v1);
        pp_call_v(0x800979A0u, "ii", "music_start", 2, pp_ai(v1), pp_ai((u32)(s32)pp_ld_s8(msg + 8)));
        break;
    case 1:
        if ((s32)pp_ld_u32(CUR_SONG) < 0) break;
        pp_call_v(0x80096238u, "", "music_stop", 0);
        pp_st_u32(CUR_SONG, 0xFFFFFFFFu);
        break;
    case 2: op_start_sound(msg); break;
    case 3: op_voice_start(msg); break;
    case 4: op_update_sound(msg); break;
    case 5: op_stop_sound(msg); break;
    case 6: op_free_sound(msg); break;
    case 7: op_stop_all(); break;
    case 8: op_pause_all(); break;
    case 9: op_resume_all(); break;
    case 10: {
        f32 ms = pp_ld_f32(msg + 8) * 1000.0f;
        pp_call_v(0x80095528u, "fiii", "music_track_control", 4, pp_af(pp_ld_f32(msg + 4)), pp_ai(pp_f2i_u32(ms)),
                  pp_ai((u32)(s32)pp_ld_s8(msg + 0xC)), pp_ai((u32)(s32)pp_ld_s8(msg + 0xD)));
        break;
    }
    case 11:
        pp_call_v(0x800954A8u, "i", "gfx_setup_e700", 1, pp_ai((u32)(s32)pp_ld_s8(msg + 4)));
        break;
    default:
        break;
    }
}

PPRet pp_thunk_sound_cmd_thread(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_sound_cmd_thread(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sound_cmd_thread = { "sound_cmd_thread", 0x800992ACu, "i", 'v', 32, pp_thunk_sound_cmd_thread, 'o' };
