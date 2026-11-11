/* fe10_carfns2.c: wrappers (prototype + R(name, call)) */
void fe_car_frame(void);
void fe_car_model(u32 a0, u32 a1, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6, u32 a7, u32 a8);
s32 fe_car_snd_alloc(u32 a0, u32 a1, u32 a2);
void fe_car_tint(u32 a0);
void fe_car_stats(u32 s6);
void fe_car_wheels(u32 a0, u32 s3);
R(carfrm,    fe_car_frame(); return 0)
R(carmodel,  fe_car_model(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8]); return 0)
R(carsnd,    return (u32)fe_car_snd_alloc(a[0], a[1], a[2]))
R(cartint,   fe_car_tint(a[0]); return 0)
R(carstats,  fe_car_stats(a[0]); return 0)
R(carwheels, fe_car_wheels(a[0], a[1]); return 0)
void fe_car_snd_release(s32 a0);
R(carsndrel, fe_car_snd_release((s32)a[0]); return 0)
