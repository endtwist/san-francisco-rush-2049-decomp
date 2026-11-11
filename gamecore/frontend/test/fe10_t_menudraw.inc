    /* fe10_menudraw.c: targets. The draw callbacks take the object in a0 (only spilled) and return 1.
     * The players-screen statics are IPA: 0x803A7B58 / 0x803A9088 take the player in s2, 0x803A87D4
     * in s3, 0x803A8B74 in the caller's word sp+0 (IPA maps for the C caller, argregs for themselves) */
    { "md_cheats",  0x803A5358u, 0x300u, run_md_cheats,  NULL, 1 },
    { "md_mode",    0x803A6B50u, 0x3C4u, run_md_mode,    NULL, 1 },
    { "md_players", 0x803A9EECu, 0x4ECu, run_md_players, "803A7B58=s2;803A87D4=s3;803A9088=s2", 1 },
    { "md_panel",   0x803A7B58u, 0xC7Cu, run_md_panel,   NULL, 0, "s2" },
    { "md_wait",    0x803A87D4u, 0x398u, run_md_wait,    NULL, 0, "s3" },
    { "md_name",    0x803A8B74u, 0x514u, run_md_name,    NULL, 0, "sp+0" },
    { "md_9088",    0x803A9088u, 0xE54u, run_md_9088,    NULL, 0, "s2" },
