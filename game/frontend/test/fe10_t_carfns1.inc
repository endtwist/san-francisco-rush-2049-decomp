    /* fe10_carfns1.c: targets (implicit inputs: 0x8039E3BC t4 = player, 0x8039FF04 the caller's
     * word sp+0 = player, 0x8039E200 s1 = cursor / s2 = step, 0x8039D6A4 fp = player) */
    { "car_leave", 0x8039D05Cu, 0x2A4u, run_car_leave, NULL, 0 },
    { "car_ghosts", 0x803A0498u, 0xB40u, run_car_ghosts, NULL, 0 },
    { "car_d300", 0x8039D300u, 0x194u, run_car_d300, NULL, 0 },
    { "car_d494", 0x8039D494u, 0x210u, run_car_d494, NULL, 1 },
    { "car_e3bc", 0x8039E3BCu, 0x88u, run_car_e3bc, NULL, 0, "t4" },
    { "car_ff04", 0x8039FF04u, 0x594u, run_car_ff04, NULL, 0, "sp+0" },
    { "car_e200", 0x8039E200u, 0x1BCu, run_car_e200, NULL, 1, "s1,s2" },
    { "car_156c", 0x8039156Cu, 0x74u, run_car_156c, NULL, 0 },
    { "car_d6a4", 0x8039D6A4u, 0xB5Cu, run_car_d6a4, NULL, 0, "fp" },
    { "car_1470", 0x80391470u, 0xFCu, run_car_1470, NULL, 0 },
