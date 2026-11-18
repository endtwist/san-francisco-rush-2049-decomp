/*
 * sound_cmd_thread — main loop of the game-side sound command thread.
 *
 * Creates the message queue 0x801427A8 (128 slots, storage at 0x80142B70) and
 * registers it as a client of the scheduler (osScAddClient, 0x8002E8E8). It
 * then loops forever, receiving one message at a time. A scheduler retrace
 * message (s16 type 1) runs the per-frame sound_frame_update. Anything else is
 * a command block from snd_cmd_alloc: the thread takes the command lock
 * 0x80142728, runs the handler for the opcode (u8 at +2; operands from +4),
 * clears the block's busy byte (+3) and gives the lock back.
 *
 * Opcodes (cur_song is 0x80110240; sound nodes: +0 next, +0x10 state, +0x18
 * paused, +0x1A pending-command count, +0x24/+0x28/+0x2C/+0x30 parameters,
 * +0x3C voice handle; new sounds wait in list 0x80144C50 and move to the
 * playing list 0x80144020 when their voice starts):
 *    0  start song +4, if none is playing and it differs: music_start(song, s8 +8)
 *    1  stop the current song, if any
 *    2  start sound +0x14 (see snd_play for the duplicate handling in +4)
 *    3  start the voice of sound +4 and move it to the playing list
 *    4  update the parameters of sound +0x14 (values at +4..+0x10, -2.0 = keep)
 *    5  stop sound +4
 *    6  free sound +4
 *    7  stop everything and free both sound lists
 *    8  pause all sounds
 *    9  resume all sounds
 *   10  snd_master_volume_set(+4, +8 * 1000.0, s8 +0xC, s8 +0xD)
 *   11  0x800954A8(s8 +4)
 *  >=12 nothing
 *
 * musyx_sound_cmd_handle runs the body for one received message, so a host
 * driver can handle messages one at a time without running the loop.
 *
 * ROM: 0x800992AC (2180 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

#define CUR_SONG   0x80110240u
#define LISTBLK    0x80144020u          /* fp in the ROM; active list head at +8 */
#define LIST2      0x80144C58u
#define CMDQ       0x801427A8u
#define CMDLOCK    0x80142728u
#define UNCHANGED  (-2.0f)

static void dispatch(u32 msg);
void musyx_sound_cmd_handle(u32 msg);

void pp_sound_cmd_thread(u32 a0)
{
    PP_FRAME_ROM(fp, 0xD0);
    pp_st_u32(fp + 0xD0, a0);
    rom_osCreateMesgQueue(CMDQ, 0x80142B70u, 0x80);
    osScAddClient(0x8002E8E8u, fp + 0xC8, CMDQ);
    for (;;) {
        u32 msg;
        rom_osRecvMesg(CMDQ, fp + 0xC4, 1);
        msg = pp_ld_u32(fp + 0xC4);
        musyx_sound_cmd_handle(msg);
    }
}

/* The loop body for one received message (0x800992F8..: everything between two receives on
 * CMDQ). Split out so the host driver in audio_thread.c (gc_sound_cmd_step) runs exactly this
 * code per message; it has no frame of its own (the ROM body uses the thread's frame, which
 * only holds the received word). */
void musyx_sound_cmd_handle(u32 msg)
{
    if (pp_ld_s16(msg) == 1) {
        sound_frame_update();
        return;
    }
    rom_osRecvMesg(CMDLOCK, 0, 1);
    dispatch(msg);
    pp_st_u8(msg + 3, 0);
    rom_osSendMesg(CMDLOCK, 0, 0);
}

/* ---- the command handlers (dispatch and the opcode bodies) ---- */
static void effect_setup(u32 node) { snd_node_free(node); }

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
        s4 = LDR(heap_800992AC_5440, s4, next_node);
    }
    return 0;
}

static void op_start_sound(u32 msg)
{
    u32 s3 = pp_ld_u32(msg + 0x14), s4, v1, v0;
    f32 f0;
    STR(heap_800992AC_5440, s3, msg_count, (u8)(LDR(heap_800992AC_5440, s3, msg_count) - 1));
    s3 = pp_ld_u32(msg + 0x14);
    if (pp_ld_u32(s3 + 0x10) == 0) { effect_setup(s3); return; }
    STR(heap_800992AC_5440, s3, pos_x, pp_ld_f32(msg + 8));
    pp_st_f32(pp_ld_u32(msg + 0x14) + 0x28, pp_ld_f32(msg + 0xC));
    pp_st_f32(pp_ld_u32(msg + 0x14) + 0x2C, 0.0f);
    pp_st_f32(pp_ld_u32(msg + 0x14) + 0x30, 1.0f);
    v1 = pp_ld_u32(msg + 4);
    if (v1 != 0) {
        s4 = pp_ld_u32(LISTBLK + 8);
        if (s4 != 0)
            s4 = find_match(s4, pp_ld_u32(msg + 0x14), 0);
        if (s4 == 0) {
            s4 = LD(list2);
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
                    voice_request_stop(pp_ld_u32(s4 + 0x3C));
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
    STR(heap_800992AC_5440, s3, msg_count, (u8)(LDR(heap_800992AC_5440, s3, msg_count) - 1));
    s3 = pp_ld_u32(msg + 4);
    if (pp_ld_u32(s3 + 0x10) == 0) { effect_setup(s3); return; }
    {
        u32 h = voice_request_start(pp_ld_u32(s3 + 0x34), LDR(heap_800992AC_5440, s3, pos_x), LDR(heap_800992AC_5440, s3, pos_y));
        pp_st_u32(pp_ld_u32(msg + 4) + 0x3C, h);
    }
    s3 = pp_ld_u32(msg + 4);
    s4 = s3;
    if (pp_ld_u32(s3 + 0x3C) == 0xFFFFFFFFu) return;
    list_remove(LDR(heap_800992AC_5440, s3, owner_list), s3);
    list_insert_before(LISTBLK, s4, pp_ld_u32(LISTBLK + 8));
    STR(heap_800992AC_5440, s4, owner_list, LISTBLK);
    s3 = pp_ld_u32(msg + 4);
    f0 = LDR(heap_800992AC_5440, s3, pos_z);
    if (!(0.0f == f0)) {
        voice_request_surround_pan_set(pp_ld_u32(s3 + 0x3C), f0);
        s3 = pp_ld_u32(msg + 4);
    }
    f0 = LDR(heap_800992AC_5440, s3, pos_w);
    if (!(1.0f == f0)) {
        voice_request_doppler_set(pp_ld_u32(s3 + 0x3C), f0);
        s3 = pp_ld_u32(msg + 4);
    }
    pp_st_u32(s3 + 0x10, 2);
    pp_st_f32(pp_ld_u32(msg + 4) + 0x20, LD(st_clock));
}

static void op_update_sound(u32 msg)
{
    u32 s3 = pp_ld_u32(msg + 0x14), v1;
    f32 f0;
    STR(heap_800992AC_5440, s3, msg_count, (u8)(LDR(heap_800992AC_5440, s3, msg_count) - 1));
    s3 = pp_ld_u32(msg + 0x14);
    v1 = pp_ld_u32(s3 + 0x10);
    if (v1 == 0) { effect_setup(s3); return; }
    f0 = pp_ld_f32(msg + 4);
    if (!(UNCHANGED == f0)) {
        if (v1 == 2) {
            voice_request_volume_set(pp_ld_u32(s3 + 0x3C), f0);
            s3 = pp_ld_u32(msg + 0x14);
            f0 = pp_ld_f32(msg + 4);
        }
        STR(heap_800992AC_5440, s3, pos_x, f0);
    }
    f0 = pp_ld_f32(msg + 8);
    if (!(UNCHANGED == f0)) {
        s3 = pp_ld_u32(msg + 0x14);
        if (pp_ld_u32(s3 + 0x10) == 2) {
            u32 bits; memcpy(&bits, &f0, 4);
            voice_request_pan_set(pp_ld_u32(s3 + 0x3C), bits);
            s3 = pp_ld_u32(msg + 0x14);
            f0 = pp_ld_f32(msg + 8);
        }
        STR(heap_800992AC_5440, s3, pos_y, f0);
    }
    f0 = pp_ld_f32(msg + 0xC);
    if (!(UNCHANGED == f0)) {
        s3 = pp_ld_u32(msg + 0x14);
        if (pp_ld_u32(s3 + 0x10) == 2) {
            voice_request_surround_pan_set(pp_ld_u32(s3 + 0x3C), f0);
            s3 = pp_ld_u32(msg + 0x14);
            f0 = pp_ld_f32(msg + 0xC);
        }
        STR(heap_800992AC_5440, s3, pos_z, f0);
    }
    f0 = pp_ld_f32(msg + 0x10);
    if (UNCHANGED == f0) return;
    s3 = pp_ld_u32(msg + 0x14);
    if (pp_ld_u32(s3 + 0x10) == 2 && pp_ld_s8(s3 + 0x18) == 0) {
        voice_request_doppler_set(pp_ld_u32(s3 + 0x3C), f0);
        s3 = pp_ld_u32(msg + 0x14);
        f0 = pp_ld_f32(msg + 0x10);
    }
    STR(heap_800992AC_5440, s3, pos_w, f0);
}

static void op_stop_sound(u32 msg)
{
    u32 s3 = pp_ld_u32(msg + 4);
    STR(heap_800992AC_5440, s3, msg_count, (u8)(LDR(heap_800992AC_5440, s3, msg_count) - 1));
    s3 = pp_ld_u32(msg + 4);
    if (pp_ld_u32(s3 + 0x10) == 0) { effect_setup(s3); return; }
    voice_request_stop(pp_ld_u32(s3 + 0x3C));
    s3 = pp_ld_u32(msg + 4);
    if (LDR(heap_800992AC_5440, s3, looped) != 0)
        snd_node_requeue_state3(s3);
    else
        effect_setup(s3);
}

static void op_free_sound(u32 msg)
{
    u32 s3 = pp_ld_u32(msg + 4), v0;
    STR(heap_800992AC_5440, s3, msg_count, (u8)(LDR(heap_800992AC_5440, s3, msg_count) - 1));
    s3 = pp_ld_u32(msg + 4);
    v0 = pp_ld_u32(s3 + 0x10);
    if (v0 == 0) { effect_setup(s3); return; }
    if (v0 == 2) {
        voice_request_stop(pp_ld_u32(s3 + 0x3C));
        s3 = pp_ld_u32(msg + 4);
    }
    effect_setup(s3);
}

static void free_list(u32 s4)
{
    while (s4 != 0) {
        u32 s3 = LDR(heap_800992AC_5440, s4, next_node);
        effect_setup(s4);
        s4 = s3;
    }
}

static void op_stop_all(void)
{
    for (u32 v0 = LD(event_list.head); v0 != 0; v0 = pp_ld_u32(v0))
        pp_st_u8(v0 + 0xE, 1);
    voices_stop_all();
    free_list(pp_ld_u32(LISTBLK + 8));
    free_list(LD(list2));
}

static void op_pause_all(void)
{
    u32 s4, s3;
    for (s4 = pp_ld_u32(LISTBLK + 8); s4 != 0; s4 = s3) {
        u32 st = pp_ld_u32(s4 + 0x10);
        s3 = pp_ld_u32(s4);
        if (st == 2)
            voice_request_doppler_set(pp_ld_u32(s4 + 0x3C), 0.0f);
        pp_st_u8(s4 + 0x18, 1);
    }
    for (s4 = LD(list2); s4 != 0; s4 = s3) {
        s3 = pp_ld_u32(s4);
        pp_st_u8(s4 + 0x18, 1);
    }
}

static void op_resume_all(void)
{
    u32 s4, s3;
    for (s4 = pp_ld_u32(LISTBLK + 8); s4 != 0; s4 = s3) {
        s8 paused = pp_ld_s8(s4 + 0x18);
        s3 = LDR(heap_800992AC_5440, s4, next_node);
        if (paused != 0 && pp_ld_u32(s4 + 0x10) == 2) {
            pp_st_u8(s4 + 0x18, 0);
            voice_request_doppler_set(pp_ld_u32(s4 + 0x3C), LDR(heap_800992AC_5440, s4, pos_w));
        }
    }
    for (s4 = LD(list2); s4 != 0; s4 = s3) {
        s3 = LDR(heap_800992AC_5440, s4, next_node);
        pp_st_u8(s4 + 0x18, 0);
    }
}

/* one command (the body between the lock receive and the lock send) */
static void dispatch(u32 msg)
{
    u32 a0, v1;
    switch (pp_ld_u8(msg + 2)) {
    case 0:
        a0 = LD(g_cur_song);
        v1 = pp_ld_u32(msg + 4);
        if (a0 == v1 || (s32)a0 >= 0) break;
        ST(g_cur_song, v1);
        music_start(v1, (s32)pp_ld_s8(msg + 8));
        break;
    case 1:
        if ((s32)LD(g_cur_song) < 0) break;
        music_stop();
        ST(g_cur_song, 0xFFFFFFFFu);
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
        snd_master_volume_set(pp_ld_f32(msg + 4), pp_f2i_u32(ms), (s32)pp_ld_s8(msg + 0xC), (s32)pp_ld_s8(msg + 0xD));
        break;
    }
    case 11:
        snd_cmd_music_fade_handle((s32)pp_ld_s8(msg + 4));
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
