    /* fe10_ptpak.c targets — lane b13a, docs/095; the pak manager + misc validated in batch 14 (docs/104) */
    { "pak_ghost", 0x800D510Cu, 0x1B8u, run_pak_ghost, "", 0 },
    { "pak_screen", 0x803990D0u, 692u, run_pak_screen, "", 0 },
    { "pak_page",   0x80398B40u, 160u, run_pak_page,   "", 0, "s0" },   /* implicit s0 = the page */
    { "pak_find",   0x80398BF0u, 68u,  run_pak_find,   "", 1 },
    { "pak_list",   0x80398C3Cu, 564u, run_pak_list,   "", 0 },
    { "pak_ctrl",   0x80398E70u, 608u, run_pak_ctrl,   "", 0 },
    { "pak_draw",   0x803A7918u, 576u, run_pak_draw,   "", 1 },
    { "pak_notes",  0x803A7180u, 1184u, run_pak_notes, "", 0 },
    { "pak_ctrls",  0x803A7620u, 760u, run_pak_ctrls,  "", 0 },
    { "pak_maxp",   0x800A2378u, 396u, run_pak_maxp,   "", 1 },
    { "pak_mines",  0x8010DCFCu, 660u, run_pak_mines,  "", 0 },
    { "pak_disp",   0x80001E58u, 44u,  run_pak_disp,   "", 0 },
