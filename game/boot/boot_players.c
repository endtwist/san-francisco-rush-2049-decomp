/*
 * boot_players — the players screen (front-end state 0x20).
 *
 * Overlay (image A) functions, hand-ported from the ROM in boot reach order and registered
 * with boot_overlay_add(.., 1): pad status per frame (fe_players_pads 0x80394834), the rows
 * (fe_players_rows 0x80394564), the sub-state switch (fe_players_enter 0x80394B00), a player's
 * 3D entry (fe_players_entry 0x80397AD8), car-taken tests, the choose handler for sub-state 0
 * (fe_players_choose 0x80396FA0), slot release, leaving the screen (fe_players_leave
 * 0x803949CC), set-up (fe_players_setup 0x80397FFC), the state handler (fe_players_screen
 * 0x8039842C), the name entry (fe_players_name 0x803968C0, sub-state 3) and the car choice
 * (fe_players_car 0x80395E8C, sub-state 4).
 * The players-screen statics were compiled with cross-function register allocation: they take
 * the player index in s0 / s3 or as the low byte of the caller's outgoing word at sp+0, and a
 * sub-state in s1. The C makes each an explicit parameter and the callers keep the ROM's
 * stores.
 * Data (mirror): 0x801174B4 / 0x801174BC game state and the "screen entered" flag;
 * 0x8014A108 player count; 0x8014A118 player records (0x4C bytes: +4 input flags, +0x48
 * the player's car object); 0x80146150 default car-object slot per player; 0x8012E6E0 head
 * of the car-object list; 0x803BACE0 sub-state per player (jump table 0x803B94EC, 7 cases);
 * 0x803B5ED0 set-up flag; 0x803B5ED4 confirm request (1 all ready -> SELECT MODE, 2 back);
 * 0x8015418C per-player locked flag; 0x80157244 link flag (leave to state 4).
 *
 * ROM: 0x80394834  fe_players_pads
 * ROM: 0x80394564  fe_players_rows
 * ROM: 0x80394B00  fe_players_enter
 * ROM: 0x80397AD8  fe_players_entry
 * ROM: 0x80396FA0  fe_players_choose
 * ROM: 0x803949CC  fe_players_leave
 * ROM: 0x80397FFC  fe_players_setup
 * ROM: 0x8039842C  fe_players_screen
 * ROM: 0x803968C0  fe_players_name
 * ROM: 0x80395E8C  fe_players_car
 */
#include "boot.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define NPL()    ((s32)pp_ld_s16(0x8014A108u))
#define PREC(i)  (0x8014A118u + (u32)(i) * 0x4Cu)
#define SUBST(i) (0x803BACE0u + (u32)(i) * 4u)

/* callees with implicit interfaces (explicit here; IPA maps in the oracle) */
static void pl_sub0(s32 i)          { CV(0x80396FA0u, "i", "fe_players_choose", 1, A((u32)i)); }        /* s0 */
static void pl_entry_update(s32 i, s32 k)
{                                                                                                     /* s0, s1 */
    CV(0x80394B00u, "ii", "fe_players_set_substate", 2, A((u32)i), A((u32)k));
}
static void pl_refresh(void)        { CV(0x80394564u, "ii", "fe_players_row_flags", 2, A(0), A(0xFFFFFFFFu)); } /* a1 = -1 */
static void pl_sub3(s32 i)          { CV(0x803968C0u, "i", "players_sub3", 1, A((u32)i)); }          /* s3 */
static void pl_sub4(s32 i)          { CV(0x80395E8Cu, "i", "players_sub4", 1, A((u32)i)); }          /* s0 */
/* 0x80394DD8 reads the player index as the low byte of the caller's sp+0 */
static void pl_draw(u32 fp, s32 v)
{
    pp_st_u32(fp + 0, (u32)v);
    CV(0x80394DD8u, "i", "players_draw", 1, A((u32)v));
}

static void player_modes(s32 i, s32 on)
{
    if (!(i < 2)) CV(0x800C84C0u, "ii", "player_mode_set", 2, A((u32)i), A((u32)on));
}

/* car-object id: the byte +0x10 of the record behind node -> +0 -> +8 -> +0 */
static u32 obj_id(u32 node) { return pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(node) + 8)) + 0x10); }

/* 0x80394834 (per-pad status, every frame): for pad k = 0..3 the slot status
 * 0x803BAC20[k]: -4 no pad (0x80156CF0 + 0x10 k byte 0), -1 (0x800A1A3C (k)
 * == 0), -2 (0x800A35F8 (k)), -3 (0x80094FC4 (k)); else the number of listed
 * car objects (0x8012E6E0) whose id is k (coming from an error status, every
 * player on pad k 0x803BADBC[i] gets its redraw flag 0x803BA888[i] = 1). The
 * pad's "busy" word 0x803BAC68[k]: 0 without a pad / with an error, else
 * 0x800A35BC (k) <u 0x800A3508 (0x810), or 0x800A3518 (k) == 0. */
void fe_players_pads(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    for (u32 k = 0; k != 4; k++) {
        u32 st = 0x803BAC20u + 4 * k, busy = 0x803BAC68u + 4 * k;
        s8 present = pp_ld_s8(0x80156CF0u + 0x10 * k);
        pp_st_u32(busy, 0);
        if (present == 0) { pp_st_u32(st, (u32)-4); continue; }
        if (CI(0x800A1A3Cu, "i", "pak_enabled_get", 1, A(k)) == 0) { pp_st_u32(st, (u32)-1); continue; }
        if (CI(0x800A35F8u, "i", "pak_state_byte5_get", 1, A(k)) != 0) { pp_st_u32(st, (u32)-2); continue; }
        if (CI(0x80094FC4u, "i", "pak_state_byte6_get", 1, A(k)) != 0) { pp_st_u32(st, (u32)-3); continue; }
        if (pp_ld_s32(st) < 0) {
            s32 n = NPL();
            for (s32 i = 0; i < n; i++)
                if ((s32)k == pp_ld_s8(0x803BADBCu + (u32)i)) pp_st_u32(0x803BA888u + 4 * (u32)i, 1);
        }
        pp_st_u32(st, 0);
        for (u32 node = pp_ld_u32(0x8012E6E0u); node != 0; node = pp_ld_u32(pp_ld_u32(node)))
            if (k == obj_id(node)) pp_st_u32(st, pp_ld_u32(st) + 1);
        if (pp_ld_u32(st) == 0) pp_st_u32(st, 0);
        u32 a = CI(0x800A35BCu, "i", "pak_free_pages", 1, A(k));
        u32 b = CI(0x800A3508u, "i", "pak_bytes_to_pages", 1, A(0x810));
        if (a < b) { pp_st_u32(busy, 1); continue; }
        pp_st_u32(busy, CI(0x800A3518u, "i", "pak_free_notes_count", 1, A(k)) == 0);
    }
}

/* 0x80394564 (a1 = player p, -1 = every player; a0 is not read): the row
 * flags of player p. Pad q = (s8) 0x803BADBC[p]; its slot status low byte
 * -> 0x803BADC0[p] (s = that byte, signed). Layout flags A = 0x803BAD00 +
 * 14 p: 1, 1, 0, eight "row j < s", s >= 0 && pad not busy (0x803BAC68[q]
 * == 0), s > 0, 0; sub-state 4 clears A[0], A[1], A[11], A[12]. Shown flags
 * B = 0x803BAD40 + 14 p: A[0], sub-state 4 ? 1 : A[1] != 0, s < 1 || (busy
 * && sub-state != 4), A[3..13]. 0x803BAD78[p] = number of nonzero B bytes. */
void fe_players_rows(s32 p)
{
    s32 lo = p, hi = p;
    if (p == -1) { hi = NPL() - 1; lo = 0; }
    if (hi < lo) return;
    for (s32 i = lo; i <= hi; i++) {
        u32 a = 0x803BAD00u + 14u * (u32)i, b = 0x803BAD40u + 14u * (u32)i, cnt = 0x803BAD78u + (u32)i;
        s32 q = pp_ld_s8(0x803BADBCu + (u32)i);
        u32 sb = 0x803BADC0u + (u32)i, sub = pp_ld_u32(0x803BACE0u + 4u * (u32)i);
        pp_st_u8(a + 0, 1);
        pp_st_u8(sb, (u8)pp_ld_u32(0x803BAC20u + 4u * (u32)q));
        pp_st_u8(a + 1, 1);
        pp_st_u8(a + 2, 0);
        s32 s7 = pp_ld_s8(sb);
        for (s32 j = 0; j < 8; j++) pp_st_u8(a + 3 + (u32)j, j < s7);
        u32 v = s7 >= 0;
        if (v) v = pp_ld_u32(0x803BAC68u + 4u * (u32)q) == 0;
        pp_st_u8(a + 0xB, (u8)v);
        pp_st_u8(a + 0xC, 0 < s7);
        pp_st_u8(a + 0xD, 0);
        u32 four = sub == 4;
        if (four) { pp_st_u8(a + 0, 0); pp_st_u8(a + 1, 0); pp_st_u8(a + 0xB, 0); pp_st_u8(a + 0xC, 0); }
        pp_st_u8(b + 0, (u8)pp_ld_s8(a + 0));
        pp_st_u8(b + 1, four ? 1 : pp_ld_s8(a + 1) != 0);
        v = s7 < 1;
        if (!v) {
            v = pp_ld_u32(0x803BAC68u + 4u * (u32)q) != 0;
            if (v) v = sub != 4;
        }
        pp_st_u8(b + 2, (u8)v);
        for (u32 j = 0; j < 8; j++) pp_st_u8(b + 3 + j, (u8)pp_ld_s8(a + 3 + j));
        pp_st_u8(b + 0xB, (u8)pp_ld_s8(a + 0xB));
        pp_st_u8(b + 0xC, (u8)pp_ld_s8(a + 0xC));
        pp_st_u8(b + 0xD, (u8)pp_ld_s8(a + 0xD));
        pp_st_u8(cnt, 0);
        for (u32 j = 0; j < 14; j++)
            if (pp_ld_s8(b + j) != 0) pp_st_u8(cnt, (u8)(pp_ld_s8(cnt) + 1));
    }
}

/* 0x80394B00 (s0 = player p, s1 = new sub-state k): k 0: the player's car
 * object (+0x48) is looked up in the car-object list and cleared; not listed
 * (or its +8 node empty): the selection 0x803BAC80[p] = the default slot
 * 0x80146150 + 4 p, the pad byte 0x803BADBC[p] = record byte +1 (unless the
 * sub-state is 3 / 4), cursor rows 3..10 -> 0; listed: selection = the
 * object, pad byte = its id, cursor rows 3..10 -> 3 + the number of earlier
 * listed objects with the same id (at most 10); the "changed" byte
 * 0x803BADB8[p] = 0. k 3: the 13-byte entry 0x803BAC98 + 13 p zeroed
 * (0x80002790), the two s16 0x803BACD0[p] / 0x803BACD8[p] = 0, car object 0.
 * k 4: 0x803BADC8[p] = 1, 0x803BADCC / D0 / D4 [p] = 0, car object 0.
 * Then sub-state 0x803BACE0[p] = k, redraw 0x803BA888[p] = 1, the row flags
 * (0x80394564 (p)). */
void fe_players_enter(s32 p, s32 k)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    u32 rec = PREC(p);
    if (k == 0) {
        u32 sel = 0x803BAC80u + 4u * (u32)p;
        pp_st_u32(sel, 0);
        u32 head = pp_ld_u32(0x8012E6E0u), o = head;
        if (head != 0) {
            u32 car = pp_ld_u32(rec + 0x48);
            while (o != car) {
                o = pp_ld_u32(pp_ld_u32(o));
                if (o == 0) break;
            }
        }
        pp_st_u32(rec + 0x48, 0);
        u32 row = 0x803BAD80u + 4u * (u32)p;
        if (o == 0 || pp_ld_u32(pp_ld_u32(o) + 8) == 0) {
            pp_st_u32(sel, 0x80146150u + 4u * (u32)p);
            u32 st = pp_ld_u32(0x803BACE0u + 4u * (u32)p);
            if (st != 3 && st != 4) pp_st_u8(0x803BADBCu + (u32)p, pp_ld_u8(rec + 1));
            s32 r = pp_ld_s32(row);
            if (r >= 3 && r < 11) pp_st_u32(row, 0);
        } else {
            pp_st_u32(sel, o);
            pp_st_u8(0x803BADBCu + (u32)p, (u8)obj_id(o));
            s32 r = pp_ld_s32(row);
            if (r >= 3 && r < 11) {
                pp_st_u32(row, 3);
                for (u32 v1 = head; v1 != 0 && v1 != o; v1 = pp_ld_u32(pp_ld_u32(v1)))
                    if (obj_id(v1) == obj_id(o)) {
                        r = pp_ld_s32(row);
                        if (r < 10) pp_st_u32(row, (u32)(r + 1));
                    }
            }
        }
        pp_st_u8(0x803BADB8u + (u32)p, 0);
    } else if (k == 3) {
        CI(0x80002790u, "iii", "memset", 3, A(0x803BAC98u + 13u * (u32)p), A(0), A(13));
        pp_st_u16(0x803BACD0u + 2u * (u32)p, 0);
        pp_st_u16(0x803BACD8u + 2u * (u32)p, 0);
        pp_st_u32(rec + 0x48, 0);
    } else if (k == 4) {
        pp_st_u8(0x803BADC8u + (u32)p, 1);
        pp_st_u8(0x803BADCCu + (u32)p, 0);
        pp_st_u8(0x803BADD0u + (u32)p, 0);
        pp_st_u8(0x803BADD4u + (u32)p, 0);
        pp_st_u32(rec + 0x48, 0);
    }
    pp_st_u32(0x803BACE0u + 4u * (u32)p, (u32)k);
    pp_st_u32(0x803BA888u + 4u * (u32)p, 1);
    CV(0x80394564u, "ii", "fe_players_row_flags", 2, A(0), A((u32)p));
}

/* (s8)(language byte - 1): the string-table column of every text lookup */
static u32 lang(void) { return (u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1); }
static void copy_ident(u32 dst) { CI(0x80007C68u, "iii", "memcpy", 3, A(dst), A(0x8011418Cu), A(0x24)); }
/* a text object for `str` bound to the object whose s16 handle is at hp */
static void bind_text(u32 fp, u32 str, u32 hp)
{
    u32 l = lang();
    pp_st_u32(fp + 0x10, 1);
    u32 v = CI(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, A(str), A(fp + 0x46), A(0), A(l), A(1));
    CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(hp)), A(v), A(0xFFFFFFFFu));
}

/* 0x80397AD8 (player p's 3D entry, p = the low byte of the caller's word sp+0):
 * the 22 0x40-byte records of block B = 0x803B470C + 0x580 p whose handle +4
 * is -1 get an identity transform (+0xC), their string object (0x80092E2C
 * (0x803B46DC[id], 0, language, 1), 0x8008E398 (.., +0xC, -1, 0x42000 for ids
 * 0 1 2 7 8 9 else 0) -> +4), the style word 0x803B5EE8 (0x8008E06C), hidden
 * (0x8008AE8C (h, 1, 15)) and shown on layer 1 << p (0x8008B0D8 (h, 0, ..)).
 * Then the fixed parts: texts 0x803B89D4 / 89E4 / 89EC / 89F0 bound to the
 * handles at B+0x406 / 446 / 486 / 506, transforms B+0x40C / 48C / 4CC /
 * 50C / 54C (angle 0x803B94BC, 0x800B5940 (0x803B94D4) on B+0x4CC, scale 0.5
 * on B+0x48C / 50C) and positions (x from rodata 0x803B94C0 / 94D8 / 94DC /
 * 94E0, y 0x803B94C4 (n >= 2) / 0x803B94CC, z 100; B+0x430 = (0, 105 or 115,
 * 200)); the update flags 0x803BA868[p] = 0x803BA888[p] = 1; 0x800B82C8. */
void fe_players_entry(s32 p)
{
    PP_FRAME_ROM(fp, 0x50);
    pp_st_u32(fp + 0x4C, pp_ld_u32(0x803B5EE8u));
    p = (s8)p;
    u32 B = 0x803B470Cu + 0x580u * (u32)p;
    for (u32 r = B; r != B + 0x580u; r += 0x40) {
        if (pp_ld_s32(r + 4) != -1) continue;
        u32 lay = 1u << (p & 31);
        copy_ident(r + 0xC);
        u32 str = CI(0x80092E2Cu, "iiii", "res_record_find_by_name", 4, A(pp_ld_u32(0x803B46DCu + pp_ld_u32(r) * 4)), A(0), A(lang()), A(1));
        u32 id = pp_ld_u32(r);
        u32 fl = id == 0 || id == 1 || id == 2 || id == 7 || id == 8 || id == 9 ? 0x42000u : 0u;
        u32 h = CI(0x8008E398u, "iiii", "object_create_s16", 4, A(str), A(r + 0xC), A(0xFFFFFFFFu), A(fl));
        pp_st_u32(r + 4, h);
        CV(0x8008E06Cu, "ii", "scene_node_color_set", 2, A((u32)(s32)(s16)h), A(fp + 0x4C));
        CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(r + 4)), A(1), A(0xF));
        CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(r + 4)), A(0), A(lay));
    }
    const f32 one = 1.0f, hundred = 100.0f;
    bind_text(fp, 0x803B89D4u, B + 0x406);
    copy_ident(B + 0x40C);
    const f32 ang = pp_ld_f32(0x803B94BCu);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(ang), A(B + 0x40C));
    pp_st_f32(B + 0x430, 0.0f);
    pp_st_f32(B + 0x434, NPL() < 2 ? 115.0f : 105.0f);
    pp_st_f32(B + 0x430, pp_ld_f32(B + 0x430) * one);
    pp_st_f32(B + 0x434, pp_ld_f32(B + 0x434) * one);
    pp_st_f32(B + 0x438, 200.0f * one);
    bind_text(fp, 0x803B89E4u, B + 0x446);
    bind_text(fp, 0x803B89ECu, B + 0x486);
    copy_ident(B + 0x48C);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(ang), A(B + 0x48C));
    pp_st_u32(B + 0x4B0, pp_ld_u32(0x803B94C0u));
    f32 y2, y1;   /* the ROM's f28 / f30: y for n >= 2 / n < 2 */
    if (NPL() < 2) { y1 = pp_ld_f32(0x803B94CCu); pp_st_f32(B + 0x4B4, y1); y2 = pp_ld_f32(0x803B94D0u); }
    else           { y2 = pp_ld_f32(0x803B94C4u); pp_st_f32(B + 0x4B4, y2); y1 = pp_ld_f32(0x803B94C8u); }
    pp_st_f32(B + 0x4B8, hundred);
    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(B + 0x48C), A(B + 0x48C), pp_af(0.5f));
    copy_ident(B + 0x4CC);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(ang), A(B + 0x4CC));
    CV(0x800B5940u, "fi", "mat3_turn_z", 2, pp_af(pp_ld_f32(0x803B94D4u)), A(B + 0x4CC));
    pp_st_u32(B + 0x4F0, pp_ld_u32(0x803B94D8u));
    pp_st_f32(B + 0x4F4, NPL() < 2 ? y1 : y2);
    pp_st_f32(B + 0x4F8, hundred);
    bind_text(fp, 0x803B89F0u, B + 0x506);
    copy_ident(B + 0x50C);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(ang), A(B + 0x50C));
    pp_st_u32(B + 0x530, pp_ld_u32(0x803B94DCu));
    pp_st_f32(B + 0x534, NPL() < 2 ? y1 : y2);
    pp_st_f32(B + 0x530, pp_ld_f32(B + 0x530) * one);
    pp_st_f32(B + 0x534, pp_ld_f32(B + 0x534) * one);
    const f32 z = hundred * one;
    pp_st_f32(B + 0x538, z);
    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(B + 0x50C), A(B + 0x50C), pp_af(0.5f));
    copy_ident(B + 0x54C);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(ang), A(B + 0x54C));
    pp_st_u32(B + 0x570, pp_ld_u32(0x803B94E0u));
    pp_st_f32(B + 0x574, NPL() < 2 ? y1 : y2);
    pp_st_f32(B + 0x578, z);
    pp_st_f32(B + 0x570, pp_ld_f32(B + 0x570) * one);
    pp_st_f32(B + 0x574, pp_ld_f32(B + 0x574) * one);
    pp_st_u32(0x803BA868u + 4u * (u32)p, 1);
    pp_st_u32(0x803BA888u + 4u * (u32)p, 1);
    CV(0x800B82C8u, "", "view_records_reset_all", 0);
}

/* 0x80395E24 (a0 car object, a2 player p; a1 not read): 1 when the object is
 * set and another player's car (+0x48) is it */
s32 fe_players_car_taken(u32 obj, s32 p)
{
    s32 v = 0;
    if (obj == 0) return 0;
    s32 n = NPL();
    for (s32 q = 0; q < n; q = (s8)(q + 1))
        if (q != p && obj == pp_ld_u32(PREC(q) + 0x48)) v = 1;
    return v;
}
/* 0x80396F44 / 0x80396EE8 (a1 player p; a0 not read): 1 when another player
 * is in sub-state 3 / 4 */
static s32 other_in(s32 p, u32 st)
{
    s32 v = 0, n = NPL();
    for (s32 q = 0; q < n; q = (s8)(q + 1))
        if (q != p && pp_ld_u32(SUBST(q)) == st) v = 1;
    return v;
}
s32 fe_players_other3(s32 p) { return other_in(p, 3); }
s32 fe_players_other4(s32 p) { return other_in(p, 4); }

/* the car-object list walks of the cursor: from the selection *sel along
 * the link at +lk of its record (+4 back, +0 forward) to the next object
 * whose id is the pad byte (signed) of the player; the selection follows
 * every step (0 at the end). Returns the object or 0. */
static u32 walk_from(u32 sel, u32 lk, u32 padb)
{
    u32 v1 = pp_ld_u32(sel);
    if (v1 == 0) return 0;
    for (;;) {
        u32 m = pp_ld_u32(pp_ld_u32(v1) + lk);
        pp_st_u32(sel, m);
        if (m == 0) return 0;
        v1 = m;
        if ((s32)obj_id(m) == pp_ld_s8(padb)) return m;
    }
}
/* from the list end *(end) (0x8012E6E4 tail / 0x8012E6E0 head) along +lk */
static void walk_list(u32 sel, u32 end, u32 lk, u32 padb)
{
    u32 v = pp_ld_u32(end);
    pp_st_u32(sel, v);
    if (v == 0) return;
    s32 pad = pp_ld_s8(padb);
    if ((s32)obj_id(v) == pad) return;
    for (;;) {
        u32 m = pp_ld_u32(pp_ld_u32(v) + lk);
        pp_st_u32(sel, m);
        if (m == 0) return;
        v = m;
        if ((s32)obj_id(m) == pad) return;
    }
}

/* the cursor row may stay: its car not taken by another player
 * (0x80395E24), row 11 only while nobody else is in sub-state 3
 * (0x80396F44), row 12 while nobody is in 4 (0x80396EE8) */
static int row_accept(s32 p, u32 sel, u32 rowp)
{
    if (CI(0x80395E24u, "iii", "fe_players_car_taken", 3, A(pp_ld_u32(sel)), A(0), A((u32)p)) == 1) return 0;
    if (pp_ld_s32(rowp) == 11 && CI(0x80396F44u, "ii", "fe_players_other_in_name", 2, A(0), A((u32)p)) == 1) return 0;
    if (pp_ld_s32(rowp) != 12) return 1;
    return CI(0x80396EE8u, "ii", "fe_players_other_in_car", 2, A(0), A((u32)p)) != 1;
}

/* one cursor step (dir -1 up, +1 down): rows 0..13 wrap; a car row (3..10)
 * takes the next car of the player's pad along the list (from the
 * selection, else from the list end), others clear the selection; returns
 * the row's enabled flag A[row] */
static s32 cursor_step(s32 p, s32 dir)
{
    u32 rowp = 0x803BAD80u + 4u * (u32)p, sel = 0x803BAC80u + 4u * (u32)p;
    u32 A0 = 0x803BAD00u + 14u * (u32)p, padb = 0x803BADBCu + (u32)p;
    s32 r = pp_ld_s32(rowp) + dir;
    pp_st_u32(rowp, (u32)r);
    if (dir < 0 && r < 0) { r = 13; pp_st_u32(rowp, 13); }
    if (dir > 0 && r >= 14) { pp_st_u32(rowp, 0); r = 0; }
    s32 a1;
    if (r >= 3 && r < 11) {
        a1 = pp_ld_s8(A0 + (u32)r);
        if (a1 == 0) { pp_st_u32(sel, 0); return pp_ld_s8(A0 + (u32)r); }
        if (dir < 0) { if (walk_from(sel, 4, padb) == 0) walk_list(sel, 0x8012E6E4u, 4, padb); }
        else         { if (walk_from(sel, 0, padb) == 0) walk_list(sel, 0x8012E6E0u, 0, padb); }
        return a1;
    }
    pp_st_u32(sel, 0);
    return pp_ld_s8(A0 + (u32)r);
}

/* 0x80396FA0 (sub-state 0: the player chooses a car / an option; s0 = player
 * p). Rows: 0 default car, 1 pad, 2 -, 3..10 the cars of the player's pad
 * (selection 0x803BAC80[p] walks the car-object list), 11 / 12 / 13 the
 * three options. A row that is disabled (A = 0x803BAD00 + 14 p) or no
 * longer acceptable moves the cursor up first (the "changed" byte
 * 0x803BADB8[p] cleared each step). Input +4: bit 0 (A) takes the row's car
 * (else the default slot) -> sub-state 1; bit 1: a car row / row 0 with the
 * changed byte 1 activates the car (0x800CCEFC, 0x8015418C[p] = 1,
 * 0x800A3424 (.., 1)) -> sub-state 2, else 1; rows 11 / 12 / 13 -> sub-states
 * 3 / 4 (0x803BADC8[p] = 0) / 6; bit 2 -> back (confirm request 2). Input
 * +0xC: 0x2000 / 0x1000 on rows 0 / 3..10 toggle the changed byte, on row 1
 * step the pad byte (0..3, wrapping) with the row flags redone; 0x400 /
 * 0x800 move the cursor (rows 3 / 10 first step through the cars). */
void fe_players_choose(s32 p)
{
    PP_FRAME_ROM(fp, 0x58); (void)fp;
    u32 rowp = 0x803BAD80u + 4u * (u32)p, sel = 0x803BAC80u + 4u * (u32)p;
    u32 A0 = 0x803BAD00u + 14u * (u32)p, padb = 0x803BADBCu + (u32)p, chg = 0x803BADB8u + (u32)p;
    u32 rec = PREC(p);
    int search = pp_ld_s8(A0 + pp_ld_u32(rowp)) == 0 || !row_accept(p, sel, rowp);
    while (search) {
        pp_st_u8(chg, 0);
        if (cursor_step(p, -1) == 0) continue;
        search = !row_accept(p, sel, rowp);
    }
    u32 in = pp_ld_u32(rec + 4);
    if (in & 1) {
        CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(in));
        s32 r = pp_ld_s32(rowp);
        pp_st_u32(rec + 0x48, r >= 3 && r < 11 ? pp_ld_u32(sel) : 0x80146150u + 4u * (u32)p);
        pl_refresh();
        pl_entry_update(p, 1);
    } else if (in & 2) {
        CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(in));
        s32 r = pp_ld_s32(rowp);
        if (r >= 3 && r < 11) {
            pp_st_u32(rec + 0x48, pp_ld_u32(sel));
            pl_refresh();
            if (pp_ld_s8(chg) != 1) pl_entry_update(p, 1);
            else if (CI(0x800CCEFCu, "i", "profile_load", 1, A(pp_ld_u32(rec + 0x48))) != 0) {
                pp_st_u8(0x8015418Cu + (u32)p, 1);
                CV(0x800A3424u, "ii", "pak_file_active_set", 2, A(pp_ld_u32(pp_ld_u32(pp_ld_u32(rec + 0x48)) + 8)), A(1));
                pl_entry_update(p, 2);
            }
        } else if ((u32)r < 14) {
            switch (r) {
            case 0:
                pp_st_u32(rec + 0x48, 0x80146150u + 4u * (u32)p);
                pl_refresh();
                if (pp_ld_s8(chg) != 1) pl_entry_update(p, 1);
                else {
                    pp_st_u8(0x8015418Cu + (u32)p, 1);
                    CV(0x800A3424u, "ii", "pak_file_active_set", 2, A(pp_ld_u32(pp_ld_u32(pp_ld_u32(rec + 0x48)) + 8)), A(1));
                    pl_entry_update(p, 2);
                }
                break;
            case 11: pl_entry_update(p, 3); break;
            case 12: pp_st_u8(0x803BADC8u + (u32)p, 0); pl_entry_update(p, 4); break;
            case 13: pl_entry_update(p, 6); break;
            default: break;
            }
        }
    } else if (in & 4) {
        CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(in));
        pp_st_u32(0x803B5ED4u, 2);
    }
    u32 ev = pp_ld_u32(rec + 0xC);
    if (ev & 0x3000) {
        s32 r = pp_ld_s32(rowp);
        if (r == 0 || (r >= 3 && r < 11)) {
            pp_st_u8(chg, pp_ld_s8(chg) == 0);
        } else {
            if (r != 1) return;
            if (ev & 0x2000) {
                pp_st_s8(padb, (s8)(pp_ld_s8(padb) + 1));
                if (pp_ld_s8(padb) >= 4) pp_st_u8(padb, 0);
            } else {
                pp_st_s8(padb, (s8)(pp_ld_s8(padb) - 1));
                if (pp_ld_s8(padb) < 0) pp_st_u8(padb, 3);
            }
            CV(0x80394564u, "ii", "fe_players_row_flags", 2, A(0), A((u32)p));
            pp_st_u32(0x803BA888u + 4u * (u32)p, 1);
        }
        CV(0x800B5F88u, "i", "menu_input_sound_leftright", 1, A(pp_ld_u32(rec + 4)));
        return;
    }
    if (ev & 0x400) {
        CV(0x800B5F4Cu, "i", "menu_input_sound_updown", 1, A(pp_ld_u32(rec + 4)));
        pp_st_u8(chg, 0);
        for (;;) {
            if (pp_ld_s32(rowp) == 3 && pp_ld_s8(A0 + 3) != 0 && walk_from(sel, 4, padb) != 0) return;
            if (cursor_step(p, -1) == 0) continue;
            if (row_accept(p, sel, rowp)) return;
        }
    }
    if (ev & 0x800) {
        CV(0x800B5F4Cu, "i", "menu_input_sound_updown", 1, A(pp_ld_u32(rec + 4)));
        pp_st_u8(chg, 0);
        for (;;) {
            if (pp_ld_s32(rowp) == 10 && pp_ld_s8(A0 + 10) != 0 && walk_from(sel, 0, padb) != 0) return;
            if (cursor_step(p, 1) == 0) continue;
            if (row_accept(p, sel, rowp)) return;
        }
    }
}

/* 0x800D7D40 (main image; s4 = slot q, sign-extended from its low byte; the
 * registry's unvalidated copy "render_replay_ui" is not registered):
 * the 17 0x40-byte records at 0x80111998 + 0x440 q release their handle +4
 * (0x80090088 ((s16) h, 0, 0), then -1); 0x80154618[q] = 0. */
void fe_slot_release(s32 q)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    q = (s8)q;
    u32 b = 0x80111998u + 0x440u * (u32)q;
    for (u32 j = 0; j != 0x440; j += 0x40) {
        s32 h = pp_ld_s32(b + j + 4);
        if (h == -1) continue;
        CV(0x80090088u, "iii", "scene_node_free", 3, A((u32)(s32)(s16)h), A(0), A(0));
        pp_st_u32(b + j + 4, 0xFFFFFFFFu);
    }
    pp_st_u32(0x80154618u + 4u * (u32)q, 0);
}

/* 0x800D7DC4 (main image; registry's unvalidated "render_results_screen"):
 * for k = 0..3: 0x8015418C[k] = 0x8014A10C[k] = 0, 0x800D7D40 (k); stop the
 * sound 0x80113ED8 (0x800B358C) if any, 0x80113ED4 = 0. */
void fe_slots_release(void)
{
    PP_FRAME_ROM(fp, 0x40); (void)fp;
    for (u32 k = 0; k != 4; k++) {
        pp_st_u8(0x8015418Cu + k, 0);
        pp_st_u8(0x8014A10Cu + k, 0);
        CV(0x800D7D40u, "i", "slot_release", 1, A(k));
    }
    u32 h = pp_ld_u32(0x80113ED8u);
    if (h != 0) {
        CV(0x800B358Cu, "i", "RemoveBlit", 1, A(h));
        pp_st_u32(0x80113ED8u, 0);
    }
    pp_st_u8(0x80113ED4u, 0);
}

/* 0x803949CC (leaving the players screen): per player the 22 records of
 * block 0x803B470C + 0x580 p release their object (0x80090254 ((s16) h),
 * then -1), 0x803BA868[p] = 0, the UI element 0x803BAC08[p] (0x800DC720,
 * then 0); 0x800D7DC4; the screen's sound 0x803B5ED8 stopped (0x800B358C);
 * 0x800B557C; 0x80154188 = 90.0, layout count 0x80151AD0 = 1; 0x800A5A40,
 * 0x800A5B3C; not set up (0x803B5ED0 = 0). */
void fe_players_leave(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    for (s32 i = 0; i < NPL(); i++) {
        s32 p = (s8)i;
        u32 B = 0x803B470Cu + 0x580u * (u32)p;
        for (u32 off = 0; off != 0x580; off += 0x40) {
            s32 h = pp_ld_s32(B + off + 4);
            if (h == -1) continue;
            CV(0x80090254u, "i", "scene_node_release_one", 1, A((u32)(s32)(s16)h));
            pp_st_u32(B + off + 4, 0xFFFFFFFFu);
        }
        pp_st_u32(0x803BA868u + 4u * (u32)p, 0);
        u32 e = pp_ld_u32(0x803BAC08u + 4u * (u32)i);
        if (e != 0) {
            CV(0x800DC720u, "i", "ui_box_release", 1, A(e));
            pp_st_u32(0x803BAC08u + 4u * (u32)i, 0);
        }
    }
    CV(0x800D7DC4u, "", "slots_release", 0);
    u32 snd = pp_ld_u32(0x803B5ED8u);
    if (snd != 0) {
        CV(0x800B358Cu, "i", "RemoveBlit", 1, A(snd));
        pp_st_u32(0x803B5ED8u, 0);
    }
    CV(0x800B557Cu, "", "view_frame_quads_free", 0);
    pp_st_f32(0x80154188u, 90.0f);
    pp_st_s16(0x80151AD0u, 1);
    CV(0x800A5A40u, "", "viewport_fullscreen_set", 0);
    CV(0x800A5B3Cu, "", "scene_reset", 0);
    pp_st_u8(0x803B5ED0u, 0);
}

/* 0x80397FFC (players screen set-up, while 0x803B5ED0 == 0): every player's
 * car object deactivated (0x800A3424 (.., 0)); 0x80394834; per player: slot
 * byte 0x8012E67C[i] = i, record byte P(i)+1 = i, cursor row 0x803BAD80[i] = 3,
 * its entry (0x80394B00 (i, 0)), the rows that fit: (*(0x803B5CFC + n * 0x60)
 * - line height in font 0xB (n >= 2) / 0xD) / line height in font 0xC / 0xA ->
 * u8 0x803BACF4, then 0x80397AD8 (i); the refresh; layout for n (0x80151AD0 =
 * n, 3 counts as 4): scale / spacing / offsets 0x803B5D0C..0x803B5D28 (n 1:
 * 1, 1, 40, 0, 100, -120, 300, 225; n 2 / else: 1, *(0x803B94E4) /
 * *(0x803B94E8), 40, 0, 69, -120, 300, 225); 0x800A6404 (layout count);
 * 0x800B8374; a UI element per player (0x800B3B4C (-20, 0, -10, 10, 0xC0, 0,
 * 0, 0) -> 0x803BAC08[i]); the screen's sound (0x800B37E8 (0, 0, 0x803B5D2C, 1)
 * -> 0x803B5ED8); confirm request 0; 0x800B6138; set up (0x803B5ED0 = 1). */
void fe_players_setup(void)
{
    PP_FRAME_ROM(fp, 0x48);
    for (s32 i = 0; i < NPL(); i++) {
        u32 obj = pp_ld_u32(PREC(i) + 0x48);
        if (obj != 0) CV(0x800A3424u, "ii", "pak_file_active_set", 2, A(pp_ld_u32(pp_ld_u32(obj) + 8)), A(0));
    }
    CV(0x80394834u, "", "fe_players_pad_status", 0);
    for (s32 i = 0; i < NPL(); i++) {
        pp_st_u8(0x8012E67Cu + (u32)i, (u8)i);
        pp_st_u8(PREC(i) + 1, (u8)i);
        pp_st_u32(0x803BAD80u + (u32)i * 4u, 3);
        pl_entry_update(i, 0);
        s32 n = NPL();
        s32 h = pp_ld_s32(0x803B5CFCu + (u32)n * 0x60u);
        CI(0x800B42F0u, "i", "font_size_set", 1, A(n < 2 ? 0xD : 0xB));
        h -= (s32)CI(0x800B3F50u, "", "text_line_height", 0);
        CI(0x800B42F0u, "i", "font_size_set", 1, A(NPL() < 2 ? 0xA : 0xC));
        s32 lh = (s32)CI(0x800B3F50u, "", "text_line_height", 0);
        pp_st_u8(0x803BACF4u, (u8)pp_div_s32(h, lh));
        pp_st_u32(fp + 0, (u32)i);
        CV(0x80397AD8u, "i", "fe_players_entry_init", 1, A((u32)i));
    }
    pl_refresh();
    const u32 L = 0x803B5D0Cu;
    pp_st_s16(0x80151AD0u, (s16)NPL());
    s16 c = pp_ld_s16(0x80151AD0u);
    if (c == 3) { pp_st_s16(0x80151AD0u, 4); c = pp_ld_s16(0x80151AD0u); }
    pp_st_f32(L + 0x00, 1.0f);
    if (c == 1) {
        pp_st_f32(L + 0x04, 1.0f);
        pp_st_f32(L + 0x08, 40.0f);
        pp_st_f32(L + 0x0C, 0.0f);
        pp_st_f32(L + 0x10, 100.0f);
    } else {
        pp_st_u32(L + 0x04, pp_ld_u32(c == 2 ? 0x803B94E4u : 0x803B94E8u));
        pp_st_f32(L + 0x08, 40.0f);
        pp_st_f32(L + 0x0C, 0.0f);
        pp_st_f32(L + 0x10, 69.0f);
    }
    pp_st_f32(L + 0x14, -120.0f);
    pp_st_f32(L + 0x18, 300.0f);
    pp_st_f32(L + 0x1C, 225.0f);
    CI(0x800A6404u, "i", "split_views_setup_2p_full_width", 1, A((u32)(s32)c));
    CV(0x800B8374u, "", "view_frame_quads_create", 0);
    for (s32 i = 0; i < NPL(); i++) {
        pp_st_u32(fp + 0x10, 0xC0); pp_st_u32(fp + 0x14, 0); pp_st_u32(fp + 0x18, 0); pp_st_u32(fp + 0x1C, 0);
        u32 v = CI(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, A((u32)-20), A(0), A((u32)-10), A(10), A(0xC0), A(0), A(0), A(0));
        pp_st_u32(0x803BAC08u + (u32)i * 4u, v);
    }
    pp_st_u32(0x803B5ED8u, CI(0x800B37E8u, "iiii", "NewMultiBlit", 4, A(0), A(0), A(0x803B5D2Cu), A(1)));
    pp_st_u32(0x803B5ED4u, 0);
    CV(0x800B6138u, "", "controller_and_player_input_clear", 0);
    pp_st_u8(0x803B5ED0u, 1);
}

/* 0x8039842C (players screen, front-end state 0x20). Entry check while the
 * "entered" flag 0x801174BC != 1: if the state was entered from itself the
 * flag is set; else every player's car object +0x48 must be its default slot
 * 0x80146150[i] or in the car-object list 0x8012E6E0 (else: flag set, run the
 * screen); when all are, the players go straight on (player_mode_set (i, 1)
 * for i >= 2, player_record_activate (i, 1); the rest of the 4 slots off), then
 * unl_recompute and state 0x40 (SELECT MODE). The screen: set up once
 * (0x80397FFC while 0x803B5ED0 == 0); per player the sub-state handler of
 * 0x803BACE0[i] (0: input 0x80396FA0; 1: car object check / refresh; 2:
 * release the car (unless locked 0x8015418C[i]); 3: 0x803968C0; 4:
 * 0x80395E8C; 5 / 6: refresh on input & 7), then its draw 0x80394DD8;
 * 0x800D91A0; all players in sub-state 1 -> confirm request 1. Link flag
 * 0x80157244: leave to state 4. Confirm 1: release the objects not owned by
 * a player (pak_note_image_release), activate each player's car (0x800CCEFC,
 * 0x800B4DA4, 0x800A3424 (.., 1), modes); all active -> SELECT MODE (0x40),
 * else every player back to sub-state 3. Confirm 2: back to the main menu
 * (0x10), cars dropped (+0x48 = 0). Then 0x80394834 and the refresh. */
void fe_players_screen(void)
{
    PP_FRAME_ROM(fp, 0xC0);
    s32 n;
    if (pp_ld_u32(0x801174BCu) != 1) {
        u32 e = pp_ld_u32(0x801174BCu);
        if (pp_ld_u32(0x801174B4u) == e) {
            pp_st_u32(0x801174BCu, 1);
            goto screen;
        }
        s32 i = 0;
        if (NPL() > 0) {
            u32 slot = 0x80146150u, rec = PREC(0);
            do {
                u32 obj = pp_ld_u32(rec + 0x48);
                if (slot != obj) {
                    u32 v = pp_ld_u32(0x8012E6E0u);
                    if (v != 0)
                        while (v != obj) {
                            v = pp_ld_u32(pp_ld_u32(v));
                            if (v == 0) break;
                        }
                    if (v == 0) {
                        pp_st_u32(0x801174BCu, 1);
                        goto screen;
                    }
                }
                player_modes(i, 1);
                CV(0x800FD7E8u, "ii", "player_record_activate", 2, A((u32)i), A(1));
                i++; slot += 4; rec += 0x4C;
            } while (i < NPL());
        }
        for (; i < 4; i++) player_modes(i, 0);
        CV(0x800F2A28u, "", "unl_recompute", 0);
        CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x40));
        return;
    }
screen:
    if (pp_ld_s8(0x803B5ED0u) == 0) CV(0x80397FFCu, "", "fe_players_setup", 0);
    n = NPL();
    if (n > 0) {
        for (s32 i = 0; i < NPL(); i++) {
            u32 st = pp_ld_u32(SUBST(i));
            u32 rec = PREC(i);
            switch (st) {
            case 0:
                pl_sub0(i);
                break;
            case 1: {
                u32 obj = pp_ld_u32(rec + 0x48);
                int refresh;
                if (obj == 0) refresh = 1;
                else {
                    u32 v1 = pp_ld_u32(pp_ld_u32(obj) + 8);
                    if (v1 != 0 && CI(0x800A361Cu, "i", "pak_present_get", 1, A(pp_ld_u8(pp_ld_u32(v1) + 0x10))) != 0)
                        refresh = 1;
                    else
                        refresh = (pp_ld_u32(rec + 4) & 4) != 0;
                }
                if (refresh) {
                    u32 a0 = pp_ld_u32(rec + 4);
                    if (a0 & 4) CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(a0));
                    pl_refresh();
                    pl_entry_update(i, 0);
                }
                break;
            }
            case 2:
                if (pp_ld_s8(0x8015418Cu + (u32)i) != 0) break;
                CV(0x800B55FCu, "i", "visual_objects_update", 1, A(1));
                CV(0x800A3424u, "ii", "pak_file_active_set", 2, A(pp_ld_u32(pp_ld_u32(pp_ld_u32(rec + 0x48)) + 8)), A(0));
                CV(0x800C7308u, "i", "pak_note_image_release", 1, A(pp_ld_u32(rec + 0x48)));
                pl_refresh();
                pl_entry_update(i, 0);
                pl_draw(fp, i);
                break;
            case 3:
                pl_sub3(i);
                break;
            case 4:
                pl_sub4(i);
                break;
            case 5:
            case 6: {
                u32 a0 = pp_ld_u32(rec + 4);
                if (a0 & 7) {
                    CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(a0));
                    pl_entry_update(i, 0);
                }
                break;
            }
            default:
                break;
            }
            pl_draw(fp, (s8)i);
        }
    }
    CV(0x800D91A0u, "", "func_800D91A0", 0);
    n = NPL();
    {
        s32 all = 1;
        for (s32 i = 0; i < n; i++)
            if (pp_ld_u32(SUBST(i)) != 1) all = 0;
        if (all == 1) pp_st_u32(0x803B5ED4u, 1);
    }
    if (pp_ld_s8(0x80157244u) != 0) {
        CV(0x803949CCu, "", "fe_players_leave", 0);
        CV(0x800B5570u, "i", "set_next_game_state", 1, A(4));
        goto tail;
    }
    {
        u32 req = pp_ld_u32(0x803B5ED4u);
        if (req == 0) goto tail;
        if (req == 1) {
            /* release every listed car object no player owns */
            u32 o = pp_ld_u32(0x8012E6E0u);
            while (o != 0) {
                s32 k = 0;
                u32 rec = PREC(0);
                while (k < n) {
                    if (o == pp_ld_u32(rec + 0x48)) break;
                    k++; rec += 0x4C;
                }
                if (!(k < n)) {
                    CV(0x800C7308u, "i", "pak_note_image_release", 1, A(o));
                    n = NPL();
                }
                o = pp_ld_u32(pp_ld_u32(o));
            }
            s32 k = 0;
            if (n > 0) {
                u32 rec = PREC(0);
                do {
                    if (CI(0x800CCEFCu, "i", "profile_load", 1, A(pp_ld_u32(rec + 0x48))) == 0) {
                        n = NPL();
                        break;
                    }
                    CV(0x800B4DA4u, "i", "profile_options_sync", 1, A(pp_ld_u32(rec + 0x48)));
                    CV(0x800A3424u, "ii", "pak_file_active_set", 2, A(pp_ld_u32(pp_ld_u32(pp_ld_u32(rec + 0x48)) + 8)), A(1));
                    player_modes(k, 1);
                    CV(0x800FD7E8u, "ii", "player_record_activate", 2, A((u32)k), A(1));
                    n = NPL();
                    k++; rec += 0x4C;
                } while (k < n);
            }
            if (k < n) {
                /* a car could not be activated: every player's cursor row 0x803BAD80[i] = 3 */
                for (s32 i = 0; i < NPL(); i++) {
                    pp_st_u32(0x803BAD80u + (u32)i * 4u, 3);
                    pl_entry_update(i, 0);
                }
            } else {
                for (; k < 4; k++) player_modes(k, 0);
                CV(0x800F2A28u, "", "unl_recompute", 0);
                CV(0x803949CCu, "", "fe_players_leave", 0);
                CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x40));
            }
        } else if (req == 2) {
            CV(0x803949CCu, "", "fe_players_leave", 0);
            CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x10));
            n = NPL();
            for (s32 i = 0; i < n; i++) pp_st_u32(PREC(i) + 0x48, 0);
        }
        pp_st_u32(0x803B5ED4u, 0);
    }
tail:
    CV(0x80394834u, "", "fe_players_pad_status", 0);
    pl_refresh();
}

/* 0x803968C0 (frame 0x30; player p in s3): sub-state 3, the name entry. Pad c = s8
 * 0x803BADBC[p]: status 0x803BAC20[c] < 0 or the pad's other flag 0x803BAC68[c] != 0: back to the entry
 * (0x80394B00 (p, 0)), and the input below still runs. The cursor s16 0x803BACD0[p] on a 6 x 9 key grid (0..53) or
 * the keys -1 (END), -2 (DEL), -3 (SPACE); the player's edge word +0xC, first match only: 0x400 up (sound
 * 0x800B5F4C) -1 -> 52, -2 -> 49, -3 -> 46, < 3 -> -3, < 6 -> -2, < 9 -> -1, else -9; 0x800 down (0x800B5F4C) -1 -> 7,
 * -2 -> 4, -3 -> 1, < 45 -> +9, < 48 -> -3, < 51 -> -2, else -1; 0x1000 left (0x800B5F88) -1 -> -2, -2 -> -3, -3 ->
 * -1, % 9 == 0 -> +8, else -1; 0x2000 right (0x800B5F88) -1 -> -3, -2 -> -1, -3 -> -2, % 9 == 8 -> -8, else +1. The
 * button word +4: & 3 (sound 0x800B5FC4; & 1 first moves the cursor to END): DEL removes the last of the s16
 * 0x803BACD8[p] characters of the name 0x803BAC98 + 13 p; END strips trailing spaces, 0x800F084C (name), an empty
 * name goes back to the entry, else 0x800CD104 (pad, name) makes the player's object: 0 -> 0x80394834, 0x80394564
 * (-1), the entry; else record +0x48 = it, 0x80394564 (-1), sub-state 0x803BAD80[p] = 3, object 0x803BAC80[p] = it,
 * every other player q on the same pad in sub-states 3..10 back to 1 with object 0; then the same three calls. A
 * key (fewer than 12 characters): SPACE (not at the start) or the key's glyph (byte *0x80117420 + key) appended, the
 * name terminated; at 12 the cursor goes to END. Else & 4 (0x800B5FC4): DEL, or the entry when the name is empty.
 * The ROM also spills s3 / s4 into the frame words sp+0x30 / sp+0x1C around its calls (kept). */
static void pl_snd(u32 a, u32 a0) { CV(a, "i", "players_sound", 1, A(a0)); }   /* a0: the ROM leaves the input word there */
void fe_players_name(s32 p)
{
    PP_FRAME_ROM(fp, 0x30);
    const u32 s4 = 0x803BADBCu + (u32)p;
    s32 c = pp_ld_s8(s4);
    if ((s32)pp_ld_u32(0x803BAC20u + 4u * (u32)c) < 0 || pp_ld_u32(0x803BAC68u + 4u * (u32)c) != 0) {
        pp_st_u32(fp + 0x30, (u32)p);
        pp_st_u32(fp + 0x1C, s4);
        pl_entry_update(p, 0);
    }
    const u32 s7 = PREC(p);
    const u32 cur = 0x803BACD0u + 2u * (u32)p, len = 0x803BACD8u + 2u * (u32)p;
    const u32 name = 0x803BAC98u + 13u * (u32)p;
    u32 e = pp_ld_u32(s7 + 0xC);
    if (e & 0x400) {
        pl_snd(0x800B5F4Cu, e);
        s32 v = pp_ld_s16(cur);
        pp_st_u16(cur, (u16)(v == -1 ? 0x34 : v == -2 ? 0x31 : v == -3 ? 0x2E : v < 3 ? -3 : v < 6 ? -2 : v < 9 ? -1 : v - 9));
    } else if (e & 0x800) {
        pl_snd(0x800B5F4Cu, e);
        s32 v = pp_ld_s16(cur);
        pp_st_u16(cur, (u16)(v == -1 ? 7 : v == -2 ? 4 : v == -3 ? 1 : v < 0x2D ? v + 9 : v < 0x30 ? -3 : v < 0x33 ? -2 : -1));
    } else if (e & 0x1000) {
        pl_snd(0x800B5F88u, e);
        s32 v = pp_ld_s16(cur);
        pp_st_u16(cur, (u16)(v == -1 ? -2 : v == -2 ? -3 : v == -3 ? -1 : v % 9 == 0 ? v + 8 : v - 1));
    } else if (e & 0x2000) {
        pl_snd(0x800B5F88u, e);
        s32 v = pp_ld_s16(cur);
        pp_st_u16(cur, (u16)(v == -1 ? -3 : v == -2 ? -1 : v == -3 ? -2 : v % 9 == 8 ? v - 8 : v + 1));
    }
    u32 b = pp_ld_u32(s7 + 4);
    if (b & 3) {
        pl_snd(0x800B5FC4u, b);
        if (pp_ld_u32(s7 + 4) & 1) pp_st_u16(cur, 0xFFFF);
        s32 v = pp_ld_s16(cur);
        if (v == -2) {
            s32 n = pp_ld_s16(len);
            if (n <= 0) return;
            pp_st_u16(len, (u16)(n - 1));
            pp_st_u8(name + (u32)(s32)pp_ld_s16(len), 0);
            return;
        }
        if (v == -1) {
            s32 n = pp_ld_s16(len);
            if (pp_ld_u8(name + (u32)n - 1) == 0x20) {
                u32 t;
                do {
                    pp_st_u16(len, (u16)(n - 1));
                    n = pp_ld_s16(len);
                    t = pp_ld_u8(name + (u32)n - 1);
                    pp_st_u8(name + (u32)n, 0);
                } while (t == 0x20);
            }
            CV(0x800F084Cu, "i", "FilterBadChars", 1, A(name));
            if (pp_ld_u8(name) != 0) {
                u32 obj = CI(0x800CD104u, "ii", "profile_note_create", 2, A((u32)(s32)pp_ld_s8(s4)), A(name));
                if (obj != 0) {
                    pp_st_u32(s7 + 0x48, obj);
                    pp_st_u32(fp + 0x30, (u32)p);
                    pp_st_u32(fp + 0x1C, s4);
                    CV(0x80394564u, "ii", "fe_players_row_flags", 2, A(0), A(0xFFFFFFFFu));
                    pp_st_u32(0x803BAD80u + 4u * (u32)p, 3);
                    pp_st_u32(0x803BAC80u + 4u * (u32)p, obj);
                    s32 np = NPL();
                    for (s32 q = 0; q < np; q++) {
                        if (q == p) continue;
                        if (pp_ld_s8(0x803BADBCu + (u32)q) != pp_ld_s8(s4)) continue;
                        s32 sq = (s32)pp_ld_u32(0x803BAD80u + 4u * (u32)q);
                        if (sq < 3 || !(sq < 0xB)) continue;
                        pp_st_u32(0x803BAD80u + 4u * (u32)q, 1);
                        pp_st_u32(0x803BAC80u + 4u * (u32)q, 0);
                    }
                }
                pp_st_u32(fp + 0x30, (u32)p);
                CV(0x80394834u, "", "fe_players_pad_status", 0);
                CV(0x80394564u, "ii", "fe_players_row_flags", 2, A(0), A(0xFFFFFFFFu));
            }
            pl_entry_update(p, 0);
            return;
        }
        s32 n = pp_ld_s16(len);
        if (!(n < 0xC)) return;
        if (v == -3) {
            if (n <= 0) return;
            pp_st_u8(name + (u32)n, 0x20);
        } else {
            pp_st_u8(name + (u32)n, pp_ld_u8(pp_ld_u32(0x80117420u) + (u32)v));
        }
        pp_st_u16(len, (u16)(n + 1));
        n = pp_ld_s16(len);
        pp_st_u8(name + (u32)n, 0);
        if (n == 0xC) pp_st_u16(cur, 0xFFFF);
        return;
    }
    if (b & 4) {
        pl_snd(0x800B5FC4u, b);
        s32 n = pp_ld_s16(len);
        if (n > 0) {
            pp_st_u16(len, (u16)(n - 1));
            pp_st_u8(name + (u32)(s32)pp_ld_s16(len), 0);
            return;
        }
        pl_entry_update(p, 0);
    }
}

/* 0x80395E8C (frame 0x50; player p in s0): sub-state 4, the car choice of the
 * player's pad. Pad c = s8 0x803BADBC[p] (status 0x803BAC20[c] <= 0: back to the entry 0x80394B00 (p, 0)); row r =
 * s8 0x803BADC8[p] (0..13; rows 3..10 are the pad's car objects, the others fixed entries), enable bytes 0x803BAD00 +
 * 14 p, the chosen object word 0x803BAC80[p], the redraw flag 0x803BA888[p], the flags 0x803BADCC / D0 / D4[p]
 * (a name pending / its YES / NO answer, a dialog open) and the name copy 0x803BADD8 + 13 p. The car objects are the
 * list 0x8012E6E0 (head) / 0x8012E6E4 (tail): object -> link record (+0 next object, +4 previous object, +8 -> -> the
 * pad byte +0x10).
 * Entry: when the row is disabled or its object is taken by another player (0x80395E24 (object, p) == 1) the row
 * steps forward (wrapping at 14) to the next enabled, free one; for car rows the object is the pad's next one after
 * the current (else the list's first of the pad), other rows clear it; every step sets the redraw flag; back at the
 * starting row: the entry.
 * Buttons (+4 of the player record): & 1 or & 4 (sound 0x800B5FC4): dialog open -> closed and the entry; name
 * pending -> cleared with its answer; else the entry. & 2 (sound): dialog -> as above; name pending: answer YES ->
 * 0x800CD058 (object), and when the object is no longer in the list every other player of the pad in sub-states 3..10
 * goes back to 1 (object 0), the object word 0, 0x80394834, 0x80394564 (-1), row 0 and the dialog flag set; answer
 * NO -> sound (4); either way pending and answer cleared. No name pending on a car row: the object's name (**object +
 * 0x14) copied to the name buffer, pending set, answer NO. Edges (+0xC): 0x2000 / 0x1000 (not with the dialog
 * open): pending -> the answer toggles (sound 0x800B5F88); on row 1 the pad +1 / -1 (wrapping 0..3), 0x80394564 (p),
 * sound. 0x400 / 0x800 (neither flag): sound 0x800B5F4C, then the row steps back / forward to the next enabled free
 * row: on row 3 (up) / 10 (down) the pad's previous / next object is tried first (found: stay); car rows take the
 * pad's previous / next object or the list's last / first one of the pad. The ROM spills s0..s7 / fp into its frame
 * around its calls (kept: sp+0x50 / 0x38 / 0x30 / 0x2C, sp+0x1C / 0x34 / 0x18 / 0x24 on the object-lost path, the
 * record pointer sp+0x28). */
/* walk from object t along link offset off: *fp_ = each visited one; stop at 0 or at one of pad c (returned) */
static u32 pl_walk(u32 fpw, u32 t, u32 off, const u32 s2)
{
    for (;;) {
        pp_st_u32(fpw, t);
        if (t == 0) return 0;
        u32 v0 = pp_ld_u32(t);
        if (pp_ld_u8(pp_ld_u32(pp_ld_u32(v0 + 8)) + 0x10) == pp_ld_s8(s2)) return t;
        t = pp_ld_u32(v0 + off);
    }
}
static void pl_spill4(u32 fp, s32 p, u32 s2, u32 s3, u32 s4)
{
    pp_st_u32(fp + 0x50, (u32)p);
    pp_st_u32(fp + 0x38, s2);
    pp_st_u32(fp + 0x30, s3);
    pp_st_u32(fp + 0x2C, s4);
}
/* one step of a row search (the row in s3 already moved): car rows take the pad's object after / before the
 * current one or the list's first / last of the pad; others clear it; returns the row's enable byte */
static s32 pl_row_obj(u32 s3, u32 s4, u32 fpw, u32 s2, u32 off, u32 head)
{
    s32 r = pp_ld_s8(s3);
    if (r < 3 || !(r < 0xB) || pp_ld_s8(s4 + (u32)r) == 0) {
        pp_st_u32(fpw, 0);
        return pp_ld_s8(s4 + (u32)r);
    }
    u32 v1 = pp_ld_u32(fpw);
    if (v1 != 0) v1 = pl_walk(fpw, pp_ld_u32(pp_ld_u32(v1) + off), off, s2);
    if (v1 == 0) pl_walk(fpw, pp_ld_u32(head), off, s2);
    return pp_ld_s8(s4 + (u32)r);
}
static s32 pl_taken(u32 fpw, s32 p) { return (s32)CI(0x80395E24u, "iii", "fe_players_car_taken", 3, A(pp_ld_u32(fpw)), A(0), A((u32)p)); }
void fe_players_car(s32 p)
{
    PP_FRAME_ROM(fp, 0x50);
    const u32 s2 = 0x803BADBCu + (u32)p, s3 = 0x803BADC8u + (u32)p, s4 = 0x803BAD00u + 14u * (u32)p;
    const u32 fpw = 0x803BAC80u + 4u * (u32)p, redraw = 0x803BA888u + 4u * (u32)p;
    const u32 dlg = 0x803BADD4u + (u32)p, pend = 0x803BADCCu + (u32)p, ans = 0x803BADD0u + (u32)p;
    s32 r0 = pp_ld_s8(s3);
    if (!((s32)pp_ld_u32(0x803BAC20u + 4u * (u32)pp_ld_s8(s2)) > 0)) { pl_entry_update(p, 0); return; }
    if (pp_ld_s8(s4 + (u32)r0) == 0 || pl_taken(fpw, p) == 1) {
        for (;;) {
            pp_st_u8(s3, (u8)(pp_ld_s8(s3) + 1));
            if (!(pp_ld_s8(s3) < 0xE)) pp_st_u8(s3, 0);
            if (r0 == pp_ld_s8(s3)) { pl_entry_update(p, 0); return; }
            s32 r = pp_ld_s8(s3);
            s32 a1;
            if (r < 3 || !(r < 0xB) || pp_ld_s8(s4 + (u32)r) == 0) {
                a1 = pp_ld_s8(s4 + (u32)r);
                pp_st_u32(redraw, 1);
                pp_st_u32(fpw, 0);
            } else {
                a1 = pp_ld_s8(s4 + (u32)r);
                u32 v1 = pp_ld_u32(fpw);
                if (v1 != 0) v1 = pl_walk(fpw, pp_ld_u32(pp_ld_u32(v1)), 0, s2);
                if (v1 == 0) pl_walk(fpw, pp_ld_u32(0x8012E6E0u), 0, s2);
                pp_st_u32(redraw, 1);
            }
            if (a1 == 0) continue;
            if (pl_taken(fpw, p) != 1) break;
        }
    }
    const u32 rec = PREC(p);
    pp_st_u32(fp + 0x28, rec);
    u32 b = pp_ld_u32(rec + 4);
    if (b & 1 || (!(b & 2) && (b & 4))) {
        CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(b));
        if (pp_ld_s8(dlg) == 1) {
            pp_st_u8(dlg, 0);
            pl_spill4(fp, p, s2, s3, s4);
            pl_entry_update(p, 0);
        } else if (pp_ld_s8(pend) == 1) {
            pp_st_u8(pend, 0);
            pp_st_u8(ans, 0);
        } else {
            pl_spill4(fp, p, s2, s3, s4);
            pl_entry_update(p, 0);
        }
    } else if (b & 2) {
        if (pp_ld_s8(dlg) == 1) {
            CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(b));
            pp_st_u8(dlg, 0);
            pl_spill4(fp, p, s2, s3, s4);
            pl_entry_update(p, 0);
        } else if (pp_ld_s8(pend) == 1) {
            if (pp_ld_s8(ans) == 1) {
                CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(b));
                CV(0x800CD058u, "i", "profile_load_or_init", 1, A(pp_ld_u32(fpw)));
                u32 v = pp_ld_u32(0x8012E6E0u);
                while (v != 0 && v != pp_ld_u32(fpw)) v = pp_ld_u32(pp_ld_u32(v));
                if (v == 0) {
                    s32 np = NPL();
                    for (s32 q = 0; q < np; q++) {
                        if (q == p) continue;
                        if (pp_ld_s8(0x803BADBCu + (u32)q) != pp_ld_s8(s2)) continue;
                        s32 sq = (s32)pp_ld_u32(0x803BAD80u + 4u * (u32)q);
                        if (sq < 3 || !(sq < 0xB)) continue;
                        pp_st_u32(0x803BAD80u + 4u * (u32)q, 1);
                        pp_st_u32(0x803BAC80u + 4u * (u32)q, 0);
                    }
                    pp_st_u32(fpw, 0);
                    pl_spill4(fp, p, s2, s3, s4);
                    pp_st_u32(fp + 0x1C, pend);
                    pp_st_u32(fp + 0x34, dlg);
                    pp_st_u32(fp + 0x18, ans);
                    pp_st_u32(fp + 0x24, fpw);
                    CV(0x80394834u, "", "fe_players_pad_status", 0);
                    CV(0x80394564u, "ii", "fe_players_row_flags", 2, A(0), A(0xFFFFFFFFu));
                    pp_st_u8(s3, 0);
                    pp_st_u8(dlg, 1);
                }
            } else {
                CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(4));
            }
            pp_st_u8(pend, 0);
            pp_st_u8(ans, 0);
        } else {
            s32 r = pp_ld_s8(s3);
            if (!(r < 3) && r < 0xB) {
                CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(b));
                CI(0x800BE6A4u, "ii", "text_strcpy", 2, A(13u * (u32)p + 0x803BADD8u), A(pp_ld_u32(pp_ld_u32(fpw)) + 0x14));
                pp_st_u8(pend, 1);
                pp_st_u8(ans, 0);
            }
        }
    }
    u32 e = pp_ld_u32(rec + 0xC);
    if (e & 0x3000) {
        if (pp_ld_s8(dlg) == 1) return;
        if (pp_ld_s8(pend) == 1) {
            CV(0x800B5F88u, "i", "menu_input_sound_leftright", 1, A(pp_ld_u32(rec + 4)));
            pp_st_u8(ans, (u8)(pp_ld_s8(ans) == 0));
            return;
        }
        if (pp_ld_s8(s3) != 1) return;
        if (e & 0x2000) {
            pp_st_u8(s2, (u8)(pp_ld_s8(s2) + 1));
            if (!(pp_ld_s8(s2) < 4)) pp_st_u8(s2, 0);
        } else {
            pp_st_u8(s2, (u8)(pp_ld_s8(s2) - 1));
            if (pp_ld_s8(s2) < 0) pp_st_u8(s2, 3);
        }
        CV(0x80394564u, "ii", "fe_players_row_flags", 2, A(0), A((u32)p));
        CV(0x800B5F88u, "i", "menu_input_sound_leftright", 1, A(pp_ld_u32(rec + 4)));
        return;
    }
    if (!(e & 0xC00)) return;
    if (pp_ld_s8(dlg) == 1 || pp_ld_s8(pend) == 1) return;
    CV(0x800B5F4Cu, "i", "menu_input_sound_updown", 1, A(pp_ld_u32(rec + 4)));
    const int up = (e & 0x400) != 0;
    const u32 off = up ? 4u : 0u, head = up ? 0x8012E6E4u : 0x8012E6E0u;
    const s32 edge = up ? 3 : 0xA;
    for (;;) {
        s32 r = pp_ld_s8(s3);
        if (r == edge && pp_ld_s8(s4 + (u32)r) != 0) {
            u32 v1 = pp_ld_u32(fpw);
            if (v1 != 0 && pl_walk(fpw, pp_ld_u32(pp_ld_u32(v1) + off), off, s2) != 0) return;
        }
        if (up) {
            pp_st_u8(s3, (u8)(r - 1));
            if (pp_ld_s8(s3) < 0) pp_st_u8(s3, 0xD);
        } else {
            pp_st_u8(s3, (u8)(r + 1));
            if (!(pp_ld_s8(s3) < 0xE)) pp_st_u8(s3, 0);
        }
        if (pl_row_obj(s3, s4, fpw, s2, off, head) == 0) continue;
        if (pl_taken(fpw, p) != 1) return;
    }
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_car(const PPArg *a) { RET0; fe_players_car((s32)a[0].v.i); return r; }   /* s0 */
const PPPortInfo fe_80395E8C = { "fe_players_car", 0x80395E8Cu, "i", 'v', 32, t_car, 'h' };
static PPRet t_name(const PPArg *a) { RET0; fe_players_name((s32)a[0].v.i); return r; }   /* s3 */
const PPPortInfo fe_803968C0 = { "fe_players_name", 0x803968C0u, "i", 'v', 32, t_name, 'h' };
static PPRet t_screen(const PPArg *a) { RET0; (void)a; fe_players_screen(); return r; }
const PPPortInfo fe_8039842C = { "fe_players_screen", 0x8039842Cu, "", 'v', 32, t_screen, 'h' };
static PPRet t_setup(const PPArg *a) { RET0; (void)a; fe_players_setup(); return r; }
const PPPortInfo fe_80397FFC = { "fe_players_setup", 0x80397FFCu, "", 'v', 32, t_setup, 'h' };
static PPRet t_pads(const PPArg *a) { RET0; (void)a; fe_players_pads(); return r; }
const PPPortInfo fe_80394834 = { "fe_players_pads", 0x80394834u, "", 'v', 32, t_pads, 'h' };
/* implicit interfaces as arguments: 0x80394564 (a0 unread, a1), 0x80394B00 (s0, s1) */
static PPRet t_rows(const PPArg *a) { RET0; fe_players_rows((s32)a[1].v.i); return r; }
const PPPortInfo fe_80394564 = { "fe_players_rows", 0x80394564u, "ii", 'v', 32, t_rows, 'h' };
static PPRet t_enter(const PPArg *a) { RET0; fe_players_enter((s32)a[0].v.i, (s32)a[1].v.i); return r; }
const PPPortInfo fe_80394B00 = { "fe_players_enter", 0x80394B00u, "ii", 'v', 32, t_enter, 'h' };
/* 0x80397AD8: the player index is the low byte of the caller's word sp+0 */
static PPRet t_entry(const PPArg *a) { RET0; fe_players_entry((s32)a[0].v.i); return r; }
const PPPortInfo fe_80397AD8 = { "fe_players_entry", 0x80397AD8u, "i", 'v', 32, t_entry, 'h' };
static PPRet t_choose(const PPArg *a) { RET0; fe_players_choose((s32)a[0].v.i); return r; }   /* s0 */
const PPPortInfo fe_80396FA0 = { "fe_players_choose", 0x80396FA0u, "i", 'v', 32, t_choose, 'h' };
static PPRet t_taken(const PPArg *a) { RET0; r.i = (u32)fe_players_car_taken(a[0].v.i, (s32)a[2].v.i); return r; }   /* a0, a2 */
const PPPortInfo fe_80395E24 = { "fe_players_car_taken", 0x80395E24u, "iii", 'i', 32, t_taken, 'h' };
static PPRet t_oth3(const PPArg *a) { RET0; r.i = (u32)fe_players_other3((s32)a[1].v.i); return r; }   /* a1 */
const PPPortInfo fe_80396F44 = { "fe_players_other3", 0x80396F44u, "ii", 'i', 32, t_oth3, 'h' };
static PPRet t_oth4(const PPArg *a) { RET0; r.i = (u32)fe_players_other4((s32)a[1].v.i); return r; }   /* a1 */
const PPPortInfo fe_80396EE8 = { "fe_players_other4", 0x80396EE8u, "ii", 'i', 32, t_oth4, 'h' };
static PPRet t_leave(const PPArg *a) { RET0; (void)a; fe_players_leave(); return r; }
const PPPortInfo fe_803949CC = { "fe_players_leave", 0x803949CCu, "", 'v', 32, t_leave, 'h' };
/* main image (boot table, not overlay-dispatched) */
static PPRet t_slots(const PPArg *a) { RET0; (void)a; fe_slots_release(); return r; }
const PPPortInfo fe_800D7DC4 = { "slots_release", 0x800D7DC4u, "", 'v', 32, t_slots, 'h' };
static PPRet t_slot(const PPArg *a) { RET0; fe_slot_release((s32)a[0].v.i); return r; }   /* s4 */
const PPPortInfo fe_800D7D40 = { "slot_release", 0x800D7D40u, "i", 'v', 32, t_slot, 'h' };
