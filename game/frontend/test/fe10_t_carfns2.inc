    /* fe10_carfns2.c: targets. Implicit inputs: 0x8039E444 the player in s6, 0x80390A28 car a0 / slot s3
     * (IPA maps for the C callers, argregs for the targets themselves) */
    { "carfrm",    0x8039EF08u, 0xFFCu, run_carfrm,    "8039E444=s6;80390A28=a0,s3", 0 },
    { "carmodel",  0x80390DCCu, 0x6A4u, run_carmodel,  "80390A28=a0,s3", 0 },
    { "carsnd",    0x80390BC0u, 0x16Cu, run_carsnd,    NULL, 1 },
    { "cartint",   0x8039ED20u, 0x1E0u, run_cartint,   NULL, 0 },
    { "carstats",  0x8039E444u, 0x8DCu, run_carstats,  NULL, 0, "s6" },
    { "carwheels", 0x80390A28u, 0x190u, run_carwheels, NULL, 0, "a0,s3" },
    { "carsndrel",  0x80390D2Cu, 0xA0u,  run_carsndrel, NULL, 0 },
