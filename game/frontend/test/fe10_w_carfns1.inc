/* fe10_carfns1.c: wrappers (prototype + R(name, call)) */
void fe_car_leave(void);
void fe_car_ghosts(void);
void fe_car_stat_factors(s32 p);
s32 fe_car_row_ok(s32 k, s32 p);
void fe_car_rows_build(s32 p);
void fe_car_rows_setup(void);
s32 fe_car_ghost_next(u32 s1, s32 d);
void fe_car_slots_reset(void);
void fe_car_models_reset(void);
void fe_car_rows_update(s32 p);
R(car_leave, fe_car_leave(); return 0)
R(car_ghosts, fe_car_ghosts(); return 0)
R(car_d300, fe_car_stat_factors((s32)a[0]); return 0)
R(car_d494, return (u32)fe_car_row_ok((s32)a[0], (s32)a[1]))
R(car_e3bc, fe_car_rows_build((s32)a[0]); return 0)
/* 0x8039FF04 reads its player from the caller's outgoing word sp+0 (REF: argregs sp+0) */
R(car_ff04, pp_st_u32(pp_sp, a[0]); fe_car_rows_setup(); return 0)
R(car_e200, return (u32)fe_car_ghost_next(a[0], (s32)a[1]))
R(car_156c, fe_car_slots_reset(); return 0)
R(car_1470, fe_car_models_reset(); return 0)
R(car_d6a4, fe_car_rows_update((s32)a[0]); return 0)
