/* fe10_ptres.c: wrappers (prototype + R(name, call)) — lane b13a,  */
void pp_results_standings_race_draw(void);
R(res_race, pp_results_standings_race_draw(); return 0)
s32 pp_results_laptimes_draw(const void *task);   /* a Blit */
R(res_lap, return (u32)pp_results_laptimes_draw(a[0] ? n64_map_host(a[0]) : NULL))
