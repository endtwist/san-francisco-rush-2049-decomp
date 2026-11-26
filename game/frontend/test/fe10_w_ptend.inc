/* fe10_ptend.c: wrappers (prototype + R(name, call)) — batch 14 post-race ports, references/front-end-screens.md */
void pause_msg_box_update(void);
R(end_msg, pause_msg_box_update(); return 0)
void hs_entry_draw(s32 p);
R(end_hs, hs_entry_draw((s32)a[0]); return 0)
void results_stunts_table_draw(void);
R(end_stunt, results_stunts_table_draw(); return 0)
void results_standings_battle_draw(void);
R(end_battle, results_standings_battle_draw(); return 0)
