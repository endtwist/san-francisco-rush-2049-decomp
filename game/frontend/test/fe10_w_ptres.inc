/* fe10_ptres.c: wrappers (prototype + R(name, call)) — lane b13a, docs/095 */
void rs_race_draw(void);
R(res_race, rs_race_draw(); return 0)
s32 rs_lap_draw(u32 a0);
R(res_lap, return (u32)rs_lap_draw(a[0]))
