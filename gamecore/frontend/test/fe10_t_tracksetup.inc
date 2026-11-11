    /* fe10_tracksetup.c: the set-up passes the row index of 0x8038ACB0 in a1 (a0 not read) */
    { "tracksetup",          0x8038DFECu, 0x5F0u,  run_tracksetup,          "8038ACB0=a1", 0 },
    { "tracksetup_venue_ok", 0x8038B834u, 0xFCu,   run_tracksetup_venue_ok, NULL, 1 },
    { "tracksetup_row_ok",   0x8038ACB0u, 0x1A0u,  run_tracksetup_row_ok,   NULL, 1, "a1" },
    { "tracksetup_objects",  0x8038C93Cu, 0x3A8u,  run_tracksetup_objects,  NULL, 0 },
    { "tracksetup_models",   0x8038CD14u, 0x12D8u, run_tracksetup_models,   NULL, 0 },
