/* fe10_ptu.c: wrappers — batch 15 lane U,  */
void pp_results_kills_table_draw(void);
R(ptu_kills, pp_results_kills_table_draw(); return 0)
void pp_unlocks_msg_draw(void);
R(ptu_unlocks, pp_unlocks_msg_draw(); return 0)
void pp_ghost_save_draw(void);
R(ptu_ghost, pp_ghost_save_draw(); return 0)
PPRet pp_thunk_pak_ghost_entry_add(const PPArg *a);   /* game/save/pak_ghost_entry_add.c: the registered entry converts the N64 word to the typed handle */
R(ptu_pakadd, PPArg arg = pp_ai(a[0]); return pp_thunk_pak_ghost_entry_add(&arg).i)
