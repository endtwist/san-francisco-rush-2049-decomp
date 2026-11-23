/* fe10_ptu.c: wrappers — batch 15 lane U,  */
void pp_results_kills_table_draw(void);
R(ptu_kills, pp_results_kills_table_draw(); return 0)
void pp_unlocks_msg_draw(void);
R(ptu_unlocks, pp_unlocks_msg_draw(); return 0)
void pp_ghost_save_draw(void);
R(ptu_ghost, pp_ghost_save_draw(); return 0)
u32 pak_ghost_entry_add(u32 entry);
R(ptu_pakadd, return pak_ghost_entry_add(a[0]))
