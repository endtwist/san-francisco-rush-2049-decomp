/* fe10_plydraw.c: wrappers (prototype + R(name, call)) */
void fe_players_draw(u32 arg);
R(plydraw, fe_players_draw(a[0]); return 0)
