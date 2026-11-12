/* Rush2049-Win/src/frontend.h — decompiled front-end bridge (port of
 * UI/Frontend.swift): the ROM's menu logic (Rush2049-Mac/Sources/RushFrontend,
 * compiled in place) on RDRAM slices of the game's own SELECT MODE state. */
#ifndef RUSH_FRONTEND_H
#define RUSH_FRONTEND_H

typedef struct {
    int type;          /* 0 text, 1 underline, 2 quad */
    int color;
    int font;          /* 13 big / 10 small */
    int centered;
    short x, y;
    char str[96];
    float alpha;
} FeCmd;

int  fe_bridge_load(void);                 /* 1 loaded (idempotent) */
int  fe_bridge_loaded(void);
/* edges this frame: up / down / confirm (Enter, Space) / back (Esc) */
void fe_bridge_tick_mode_select(int up, int down, int confirm, int back, int *selection, int *confirm_out);
void fe_bridge_clear_confirm(void);
int  fe_bridge_selection(void);
int  fe_bridge_item_active(int i);
const char *fe_bridge_mode_string(int i); /* 0..6 */
int  fe_bridge_main_menu_cmds(FeCmd *out, int max);

#endif
