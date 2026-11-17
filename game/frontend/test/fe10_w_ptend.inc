/* fe10_ptend.c: wrappers (prototype + R(name, call)) — batch 14 post-race ports, references/front-end-screens.md */
void msg_box_draw(void);
R(end_msg, msg_box_draw(); return 0)
void hs_entry_draw(s32 p);
R(end_hs, hs_entry_draw((s32)a[0]); return 0)
void stunt_results_draw(void);
R(end_stunt, stunt_results_draw(); return 0)
void battle_results_draw(void);
R(end_battle, battle_results_draw(); return 0)
