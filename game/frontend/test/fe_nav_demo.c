/* Navigation demo through the app-facing API (fe_frontend.h), no oracle:
 * starts from emulator RDRAM snapshots and drives the ROM state machine with
 * controller edges. The expected state sequence is READ from the emulator
 * trace (fixtures/nav_trace.log, column 1 = 0x801174B4 sampled once per VI),
 * not hardcoded: the states the app shows on RENDERED frames
 * (fe_frontend_frame() == 1) must equal the trace's distinct states from the
 * starting screen on, up to the race-load state 0x80000 where the front end
 * ends. States on unrendered frames (e.g. 0x40000, whose handler requests
 * 0x80000 at once) are reported separately: the ROM main loop re-enters the
 * frame function without a VI there, so the emulator cannot sample them.
 * Also checks that each screen's draw callback produces the ROM strings. */
#include "mirror/fe_frontend.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* distinct values of the state column of nav_trace.log, from `from` to `to` */
static int trace_states(const char *path, u32 from, u32 to, u32 *out, int max)
{
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    char line[512]; int n = 0, on = 0;
    while (fgets(line, sizeof line, f)) {
        unsigned fr, st;
        if (sscanf(line, "F %u %x", &fr, &st) != 2) continue;
        if (st == from) on = 1;
        if (!on) continue;
        if ((n == 0 || out[n - 1] != st) && n < max) out[n++] = st;
        if (st == to) break;
    }
    fclose(f);
    return n;
}

static int has_text(const FeUiCmd *c, int n, const char *s)
{
    for (int i = 0; i < n; i++) if (c[i].type == FE_UI_TEXT && !strcmp(c[i].text, s)) return 1;
    return 0;
}

static int draw_check(const char *dir, const char *dump, const char *const *expect)
{
    char p[1024]; snprintf(p, sizeof p, "%s/%s.bin", dir, dump);
    if (fe_frontend_init_from_dump(p) < 0) { printf("SKIP draw %s (fixture missing)\n", dump); return 0; }
    static FeUiCmd cmds[256];
    int n = fe_frontend_draw(cmds, 256), bad = 0;
    printf("draw %-9s state %#x: %d cmds:", dump, fe_frontend_state(), n);
    for (int i = 0; i < n; i++) if (cmds[i].type == FE_UI_TEXT) printf(" [%d,%d c%x f%d '%s']", cmds[i].x, cmds[i].y, cmds[i].color, cmds[i].font, cmds[i].text);
    printf("\n");
    for (int i = 0; expect[i]; i++) if (!has_text(cmds, n, expect[i])) { printf("  MISSING '%s'\n", expect[i]); bad = 1; }
    return bad;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".";
    int bad = 0;
    static const char *const e_mode[] = {"SELECT MODE", "SINGLE RACE", "PRACTICE", "GHOST RACE", "CIRCUIT", "STUNT", 0};
    static const char *const e_main[] = {"START GAME", "PLAYERS", "RECORDS", "OPTIONS", "AUDIO", "VIDEO", "1", "4", 0};
    static const char *const e_track[] = {"SELECT TRACK", "TRACK", "LAPS", "BACKWARD", 0};
    static const char *const e_car[] = {"CAR", "TRANSMISSION", "HANDLING", 0};
    bad |= draw_check(dir, "mode", e_mode);
    bad |= draw_check(dir, "mainmenu", e_main);
    bad |= draw_check(dir, "track", e_track);
    bad |= draw_check(dir, "car", e_car);

    /* navigation: SELECT MODE -> race start, expected states from the trace */
    char tp[1024]; snprintf(tp, sizeof tp, "%s", argc > 2 ? argv[2] : "fixtures/nav_trace.log");
    u32 expect[16];
    int ne = trace_states(tp, 0x40, 0x80000, expect, 16);
    if (ne <= 0) { printf("FAIL nav: cannot read emulator trace %s\n", tp); return 1; }
    char p[1024]; snprintf(p, sizeof p, "%s/mode.bin", dir);
    if (fe_frontend_init_from_dump(p) < 0) { printf("SKIP nav (fixture missing)\n"); return bad; }
    static const u32 input[40] = {0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1};
    u32 seen[16], hidden[16]; int ns = 0, nh = 0;
    seen[ns++] = fe_frontend_state();
    for (int f = 0; f < 40; f++) {
        fe_frontend_set_input(input[f]);
        int rendered = fe_frontend_frame();
        u32 s = fe_frontend_state();
        if (rendered) { if (s != seen[ns - 1] && ns < 16) seen[ns++] = s; }
        else if ((nh == 0 || hidden[nh - 1] != s) && s != seen[ns - 1] && nh < 16) hidden[nh++] = s;
    }
    printf("nav states on rendered frames:"); for (int i = 0; i < ns; i++) printf(" %#x", seen[i]);
    printf("\nemulator trace (%s):", tp); for (int i = 0; i < ne; i++) printf(" %#x", expect[i]);
    printf("\nstates only on unrendered frames (not sampleable by the emulator):"); for (int i = 0; i < nh; i++) printf(" %#x", hidden[i]);
    printf("\ngame mode %u\n", fe_frontend_game_mode());
    if (ns != ne || memcmp(seen, expect, (size_t)ne * sizeof(u32))) { printf("  NAV MISMATCH vs emulator trace\n"); bad = 1; }
    if (fe_frontend_game_mode() != 0) { printf("  game mode should be 0 (SINGLE RACE)\n"); bad = 1; }

    /* SELECT MODE: DOWN, DOWN, A -> mode 2 (GHOST RACE) then SELECT TRACK.
     * NOT emulator-validated (the trace only presses A); it checks the app
     * path against the same ROM code the differential test validates. */
    fe_frontend_init_from_dump(p);
    static const u32 in2[8] = {0, 0x800, 0, 0x800, 0, 1, 0, 0};
    for (int f = 0; f < 8; f++) { fe_frontend_set_input(in2[f]); fe_frontend_frame(); }
    printf("nav down,down,A: state %#x game mode %u\n", fe_frontend_state(), fe_frontend_game_mode());
    if (fe_frontend_state() != 0x80 || fe_frontend_game_mode() != 2) { printf("  MISMATCH (expected state 0x80, mode 2)\n"); bad = 1; }

    printf(bad ? "NAV DEMO FAILED\n" : "NAV DEMO PASSED\n");
    return bad;
}
