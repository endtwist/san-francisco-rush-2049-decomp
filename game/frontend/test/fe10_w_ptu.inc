/* fe10_ptu.c: wrappers — batch 15 lane U, docs/110 */
void kills_table_draw(void);
R(ptu_kills, kills_table_draw(); return 0)
void unlocks_msg_draw(void);
R(ptu_unlocks, unlocks_msg_draw(); return 0)
void ghost_save_draw(void);
R(ptu_ghost, ghost_save_draw(); return 0)
u32 pak_ghost_entry_add(u32 entry);
R(ptu_pakadd, return pak_ghost_entry_add(a[0]))
