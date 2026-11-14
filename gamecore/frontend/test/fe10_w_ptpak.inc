/* fe10_ptpak.c: wrappers (prototype + R(name, call)) — lane b13a, docs/095 */
void ghost_race_setup_port(void);
R(pak_ghost, ghost_race_setup_port(); return 0)
