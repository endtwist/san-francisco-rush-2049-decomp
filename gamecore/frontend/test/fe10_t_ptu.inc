    /* fe10_ptu.c targets — batch 15 lane U, docs/110 (IPA leaves; 0x800B4200 font in s2, 0x80100D5C box
     * (t1, t2, a2, t3, t4); 0x800C7EC8 takes the file entry in s0 and calls 0x800C7818 with the slot in fp) */
    { "ptu_kills", 0x80102980u, 0x5B0u, run_ptu_kills, "800B4200=s2;80100D5C=t1,t2,a2,t3,t4", 0, NULL },
    { "ptu_unlocks", 0x80103D28u, 0x9D4u, run_ptu_unlocks, "800B4200=s2", 0, NULL },
    { "ptu_ghost", 0x80104B14u, 0x964u, run_ptu_ghost, "800B4200=s2", 0, NULL },
    { "ptu_pakadd", 0x800C7EC8u, 0x274u, run_ptu_pakadd, "800C7818=fp", 1, "s0" },
