    /* fe10_mainui.c: targets. Implicit inputs (IPA statics): 0x800D816C t2 = player, 0x800D8C58 the
     * caller's word sp+0 = player, 0x800D7D40 s4 = player (IPA maps for the C callers, argregs for
     * the targets themselves) */
    { "mainui",       0x800D91A0u, 0xF14u, run_mainui,       "800D816C=t2;800D8C58=sp+0;800D7D40=s4", 0 },
    { "mainui_board", 0x800D816Cu, 0xAECu, run_mainui_board, NULL, 0, "t2" },
    { "mainui_setup", 0x800D8C58u, 0x400u, run_mainui_setup, NULL, 0, "sp+0" },
    { "mainui_clear", 0x800D7D40u, 0x84u,  run_mainui_clear, NULL, 0, "s4" },
    { "mainui_close", 0x800D7DC4u, 0xC4u,  run_mainui_close, "800D7D40=s4", 0 },
