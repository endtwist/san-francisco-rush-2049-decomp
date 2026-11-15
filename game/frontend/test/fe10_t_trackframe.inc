    /* fe10_trackframe.c: SELECT TRACK per-frame statics (all o32 / no inputs; 0x8038ACB0 gets the row in a1, IPA map "8038ACB0=a1", as the set-up) */
    { "tf_frame",       0x8038C5ECu, 0x348u, run_tf_frame,       "8038ACB0=a1", 0 },
    { "tf_rows",        0x8038BBB4u, 0xA38u, run_tf_rows,        "8038ACB0=a1", 0 },
    { "tf_snd_stop",    0x8038AE50u, 0x058u, run_tf_snd_stop,    NULL, 0 },
    { "tf_snd_release", 0x8038B388u, 0x064u, run_tf_snd_release, NULL, 0 },
    { "tf_venue_load",  0x8038AEB0u, 0x4D8u, run_tf_venue_load,  "8038ACB0=a1", 0 },
    { "tf_venue_anim",  0x8038B3ECu, 0x448u, run_tf_venue_anim,  NULL, 0 },
    { "tf_venue_draw",  0x8038A820u, 0x490u, run_tf_venue_draw,  NULL, 0 },
    { "tf_light",       0x8038A634u, 0x1ECu, run_tf_light,       NULL, 0 },
