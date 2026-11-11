/* Rush2049-Win/src/frontend.c — port of Rush2049-Mac/Sources/UI/Frontend.swift.
 *
 * Runs the ROM's decompiled menu logic (RushFrontend: menu_input_mode_select
 * 0x80399D10, main-menu draw 0x803ADDA8) against RDRAM slices of the game's
 * own SELECT MODE state (docs/075: gcb_standalone_read, power-on boot from
 * the resources folder to SELECT MODE; no RAM snapshot). The app feeds it
 * button words in the game's own encoding (UP=0x800, DOWN=0x4000, A=0x2, B=0x4)
 * and reads back the selection / confirm state exactly as the game would. */
#include "frontend.h"
#include "fe_port.h"
#include "gcb.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_loaded, g_tried;
static char g_strings[374][96];

int fe_bridge_loaded(void) { return g_loaded; }

int fe_bridge_load(void)
{
    if (g_loaded || g_tried) return g_loaded;
    g_tried = 1;
    /* fe_globals = 0x80110000..0x801A0000, fe_module_state = 0x803B0000..0x803C0000
     * of the game's SELECT MODE screen (the front-end module resident) */
    GcbStandaloneReq rq;
    memset(&rq, 0, sizeof rq);
    rq.stop = GCB_SA_MODESELECT;
    static unsigned char g[0x90000], m[0x10000];
    const char *res = res_dir();
    if (gcb_standalone_read(res, &rq, 0x80110000u, g, (long)sizeof g) != (long)sizeof g
        || gcb_standalone_read(res, &rq, 0x803B0000u, m, (long)sizeof m) != (long)sizeof m) {
        fprintf(stderr, "[fe] SELECT MODE state not reached (resources folder?)\n");
        return 0;
    }
    fe_init(g, m);
    for (int i = 0; i < 374; i++) snprintf(g_strings[i], sizeof g_strings[i], "%s", fe_str(i));
    g_loaded = 1;
    fprintf(stderr, "[fe] decompiled menu logic loaded on the game's SELECT MODE state (first string idx %u, selection %d)\n",
            fe_first_string_index(), fe_selection());
    return 1;
}

void fe_bridge_tick_mode_select(int up, int down, int confirm, int back, int *selection, int *confirm_out)
{
    *selection = 0; *confirm_out = 0;
    if (!fe_bridge_load()) return;
    u32 buttons = 0;
    if (up) buttons |= 0x800;
    if (down) buttons |= 0x4000;
    fe_set_buttons(buttons, 0);
    /* controller state: A bits (3) on the confirm edge, B bit (0x400) on Esc */
    u32 ctl = 0;
    if (confirm) ctl |= 3;
    if (back) ctl |= 0x400;
    fe_set_ctl(ctl);
    fe_clear_confirm();
    fe_tick_mode_select();
    *selection = fe_selection();
    *confirm_out = fe_confirm();
}

void fe_bridge_clear_confirm(void) { if (g_loaded) fe_clear_confirm(); }
int  fe_bridge_selection(void) { return g_loaded ? fe_selection() : 0; }
int  fe_bridge_item_active(int i) { return g_loaded ? fe_item_active(i) != 0 : 1; }

const char *fe_bridge_mode_string(int i)
{
    fe_bridge_load();
    int first = g_loaded ? (int)fe_first_string_index() : 184;
    int idx = first + i;
    return g_loaded && idx >= 0 && idx < 374 ? g_strings[idx] : "";
}

int fe_bridge_main_menu_cmds(FeCmd *out, int max)
{
    if (!fe_bridge_load()) return 0;
    fe_draw_main_menu();
    int n = fe_get_cmd_count(), k = 0;
    for (int i = 0; i < n && k < max; i++) {
        int t = 0, c = 0, f = 0, ce = 0, si = 0;
        short x = 0, y = 0;
        unsigned char d = 0;
        float a = 0;
        unsigned int q = 0;
        if (fe_get_cmd(i, &t, &c, &f, &ce, &x, &y, &si, &d, &a, &q) != 1) continue;
        FeCmd *o = &out[k++];
        memset(o, 0, sizeof *o);
        if (d) { o->str[0] = (char)d; o->str[1] = 0; }
        else if (si == -2) snprintf(o->str, sizeof o->str, "%s", fe_title_str());
        else if (si >= 0) snprintf(o->str, sizeof o->str, "%s", fe_str(si));
        float alpha = a < 0 ? 1.0f : a;   /* ROM passes -1.0 for "no fade" */
        o->type = t; o->color = c; o->font = f; o->centered = ce != 0;
        o->x = x; o->y = y; o->alpha = alpha > 1 ? 1 : alpha;
    }
    return k;
}
