    /* fe10_plydraw.c: the players-screen draw; implicit input: the player index in the low byte of the
     * caller's outgoing word sp+0 (argregs) */
    { "plydraw", 0x80394DD8u, 0x103Cu, run_plydraw, NULL, 0, "sp+0" },
