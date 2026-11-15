    /* fe10_attract.c: the animation task (task, a1) and its statics (E in s1 / a3). IPA maps: the camera
     * statics take E in s0 (0x800C085C: a0, s3), 0x800C00E0 in s1, 0x800C04CC in a3 */
    { "attract", 0x800C0AC0u, 0xB3Cu, run_attract, "800BF394=s0;800BF1C8=s0;800BF45C=s0;800C085C=a0,s3;800C00E0=s1;800C04CC=a3", 0 },
    { "att_rot", 0x800C00E0u, 0x1B4u, run_att_rot, NULL, 0, "s1" },
    { "att_pos", 0x800C04CCu, 0x35Cu, run_att_pos, NULL, 0, "a3" },
