/* wave-2 hand port (gamecore/wave2/world/overrides).
 *   function : skid_mark_render   ROM addr : 0x800F0100   size: 1396 bytes
 *   source   : hand-decompiled from the ROM disassembly (the only transformable candidate
 *              is an empty stub). The inventory name is a guess: this is the race HUD
 *              start-up + rotating "hint" box.
 * Called (return value ignored, so void here) from render_viewport_init / display_list_flush.
 * First call of a race (0x80154198 == 0): clears the four HUD icon slots (f32 x3 and
 * the two s16 model ids each), then starts the HUD sounds/loops through sound_control
 * (pad-config / flag-8 variants; 2-3 player loops into 0x801541A4; modes 4/6 call the
 * overlay 0x803925D0 instead of the 0x80114C58 cue) and resets 0x80142D70. Afterwards,
 * with HUD flag 8 and 0x80138660 set, every 0x8015462C seconds (func_80001578()/13,
 * first scheduled after func_800014F0(90)) picks the next hint (0x80154394, random
 * corner 0..3 from the LCG 0x8011735C), measures its title/lines (0x80114A0C, 11 x 4 B
 * per hint) and opens a box via ambient_sound_set at that corner. */
#include "pp_rt.h"

static u32 width(u32 s) { return pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai(s), pp_ai((u32)-1)); }
static u32 snd(u32 cue, u32 k)
{
    return pp_call_i(0x800B37E8u, "iiii", "sound_control", 4, pp_ai(0), pp_ai(0), pp_ai(cue), pp_ai(k));
}

void pp_skid_mark_render(void)
{
    int init = 0;
    if (pp_ld_u32(0x80154198u) == 0) {
        static const u32 icon_f[4][3] = {
            { 0x80142740u, 0x80142770u, 0x80142AC8u }, { 0x80142744u, 0x80142774u, 0x80142ACCu },
            { 0x80142748u, 0x80142778u, 0x80142AD0u }, { 0x8014274Cu, 0x8014277Cu, 0x80142AD4u } };
        static const u32 icon_h[4][2] = {
            { 0x801541A8u, 0x801541DCu }, { 0x80154210u, 0x80154244u },
            { 0x80154278u, 0x801542ACu }, { 0x801542E0u, 0x80154314u } };
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 3; j++) pp_st_f32(icon_f[i][j], 0.0f);
            for (int j = 0; j < 2; j++) pp_st_s16(icon_h[i][j], -1);
        }
        u32 fl = pp_ld_u32(0x801174B4u);
        if ((s32)(fl << 6) < 0 || (fl & 8)) {
            pp_st_u32(0x80154198u, snd(0x80115A44u, 1));
        } else {
            if (pp_ld_s8(0x80156994u) != 0 || pp_ld_s8(0x8014978Cu) >= 6) {
                s32 n = pp_ld_s16(0x80151AD0u);
                if (n == 2)      pp_st_u32(0x801541A4u, snd(0x801159FCu, 1));
                else if (n == 3) pp_st_u32(0x801541A4u, snd(0x80115A20u, 1));
            }
            s32 mode = pp_ld_s32(0x8014A110u);
            if (mode == 6 || mode == 4)
                pp_call_v(0x803925D0u, "i", "func_803925D0", 1, pp_ai(0));
            else
                pp_st_u32(0x801541A0u, snd(0x80114C58u, 0x59));
            pp_st_u32(0x80154198u, snd(0x801158DCu, 8));
        }
        pp_st_s16(0x80142D70u, 0);
        init = 1;
    }
    if (!(pp_ld_u32(0x801174B4u) & 8))
        return;
    if (pp_ld_u32(0x80138660u) == 0)
        return;
    if (init) {
        pp_st_s32(0x80154394u, -1);
        pp_call_v(0x800014F0u, "f", "func_800014F0", 1, pp_af(90.0f));
        f32 t = pp_call_f(0x80001578u, "", "func_80001578", 0);
        pp_st_f32(0x8015462Cu, t / 13.0f);
        pp_st_f32(0x80154644u, pp_ld_f32(0x8002EB90u));
    }
    f32 next = pp_ld_f32(0x80154644u);
    if (!(next <= pp_ld_f32(0x8002EB90u)))
        return;
    f32 per = pp_ld_f32(0x8015462Cu);
    u32 seed = pp_ld_u32(0x8011735Cu) * 0x41C64E6Du + 0x3039u;
    pp_st_s32(0x80154394u, pp_ld_s32(0x80154394u) + 1);
    pp_st_u32(0x8011735Cu, seed);
    pp_st_f32(0x80154644u, next + per);
    f32 r = (f32)(s32)(((s32)seed >> 16) & 0x7FFF);
    f32 m = r * 4.0f;
    f32 q = m / 32768.0f;
    pp_st_s32(0x801543A0u, pp_f2i_s32(q));
    pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(11));
    pp_call_i(0x800075E0u, "iii", "func_800075E0", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    u32 hint = 0x80154394u, wmax = 0x801543A8u, cnt = 0x801543B0u, lines = 0x80114A0Cu;
    u32 title = pp_ld_u32(pp_ld_u32(0x8017A4F0u) + (u32)pp_ld_u16(pp_ld_u32(0x8017A4ECu)) * 4u + pp_ld_u32(hint) * 4u);
    pp_st_u32(wmax, width(title));
    pp_st_u32(cnt, 0);
    u32 a0 = pp_ld_u32(lines + pp_ld_u32(hint) * 44u);
    s32 v1 = 0;
    while (a0 != 0) {
        if (pp_ld_u32(wmax) < width(a0))
            pp_st_u32(wmax, width(pp_ld_u32(lines + pp_ld_u32(hint) * 44u + pp_ld_u32(cnt) * 4u)));
        v1 = (s32)pp_ld_u32(cnt) + 1;
        pp_st_u32(cnt, (u32)v1);
        a0 = pp_ld_u32(lines + pp_ld_u32(hint) * 44u + (u32)v1 * 4u);
    }
    s32 corner = pp_ld_s32(0x801543A0u);
    s32 x, y;
    if (corner == 0)      { x = 0x14; y = 0x14; }
    else if (corner == 1) { x = 0x118 - (s32)pp_ld_u32(wmax); y = 0x14; }
    else if (corner == 2) { x = 0x14; y = 0x91 - v1 * 10; }
    else                  { x = 0x118 - (s32)pp_ld_u32(wmax); y = 0x91 - v1 * 10; }
    pp_call_v(0x800B45BCu, "i", "sound_handles_clear", 1, pp_ai(0));
    pp_call_i(0x800B3B4Cu, "iiiiiiii", "ambient_sound_set", 8, pp_ai((u32)x), pp_ai((u32)y),
              pp_ai((u32)x + pp_ld_u32(wmax) + 0x14), pp_ai(pp_ld_u32(cnt) * 10u + (u32)y + 0x20),
              pp_ai(0xC0), pp_ai(0), pp_ai(0), pp_ai(0));
}

PPRet pp_thunk_skid_mark_render(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_skid_mark_render();
    return r;
}
const PPPortInfo pp_info_skid_mark_render = { "skid_mark_render", 0x800F0100u, "", 'v', 32, pp_thunk_skid_mark_render, 'o' };
