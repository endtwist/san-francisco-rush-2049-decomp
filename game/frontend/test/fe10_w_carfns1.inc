/* fe10_carfns1.c: wrappers (prototype + R(name, call)) */
void fe_car_leave(void);
void fe_car_803A0498(void);
void fe_car_8039D300(s32 p);
s32 fe_car_8039D494(s32 k, s32 p);
void fe_car_8039E3BC(s32 p);
void fe_car_8039FF04(void);
s32 fe_car_8039E200(u32 s1, s32 d);
void fe_car_8039156C(void);
void fe_car_80391470(void);
void fe_car_8039D6A4(s32 p);
R(car_leave, fe_car_leave(); return 0)
R(car_ghosts, fe_car_803A0498(); return 0)
R(car_d300, fe_car_8039D300((s32)a[0]); return 0)
R(car_d494, return (u32)fe_car_8039D494((s32)a[0], (s32)a[1]))
R(car_e3bc, fe_car_8039E3BC((s32)a[0]); return 0)
/* 0x8039FF04 reads its player from the caller's outgoing word sp+0 (REF: argregs sp+0) */
R(car_ff04, pp_st_u32(pp_sp, a[0]); fe_car_8039FF04(); return 0)
R(car_e200, return (u32)fe_car_8039E200(a[0], (s32)a[1]))
R(car_156c, fe_car_8039156C(); return 0)
R(car_1470, fe_car_80391470(); return 0)
R(car_d6a4, fe_car_8039D6A4((s32)a[0]); return 0)
