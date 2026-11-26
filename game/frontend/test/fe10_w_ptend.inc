/* fe10_ptend.c: wrappers (prototype + R(name, call)) — batch 14 post-race ports, references/front-end-screens.md */
void pause_msg_box_update(void);
R(end_msg, pause_msg_box_update(); return 0)
void hs_entry_draw(s32 p);
R(end_hs, hs_entry_draw((s32)a[0]); return 0)
void stunt_results_draw(void);
R(end_stunt, stunt_results_draw(); return 0)
void battle_results_draw(void);
R(end_battle, battle_results_draw(); return 0)
