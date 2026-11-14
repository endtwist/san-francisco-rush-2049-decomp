    /* fe10_ptcir.c targets — lane b13a, docs/095; validated in batch 14 (docs/104) */
    { "cir_row",    0x8039A448u, 140u,  run_cir_row,    "", 1 },
    { "cir_models", 0x8039A4D4u, 2864u, run_cir_models, "", 0 },
    { "cir_leave",  0x8039B00Cu, 276u,  run_cir_leave,  "", 0 },
    { "cir_build",  0x8039B560u, 936u,  run_cir_build,  "", 0 },
    /* fe_cir_layout's ovl1 helpers take the text buffer in s0 and the player in s2 / s1 (ROM delay-slot moves) */
    { "cir_layout", 0x8039BB80u, 712u,  run_cir_layout, "8039BAE0=s0;8039BA28=s0;8039B988=s0,s2;8039B908=s0,s1", 0 },
    { "cir_setup",  0x8039BE48u, 760u,  run_cir_setup,  "", 0 },
    { "cir_screen", 0x8039C140u, 1984u, run_cir_screen, "", 0 },
