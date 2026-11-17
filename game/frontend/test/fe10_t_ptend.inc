    /* fe10_ptend.c targets — batch 14 post-race ports, references/front-end-screens.md (IPA leaves using the caller's s registers;
     * 0x800B4200 font in s2, 0x80100D5C box (t1, t2, a2, t3, t4); 0x80104704 takes the player in s5) */
    { "end_msg", 0x800B438Cu, 0x228u, run_end_msg, "800B4200=s2", 0, NULL },
    { "end_hs", 0x80104704u, 0x410u, run_end_hs, "800B4200=s2", 0, "s5" },
    { "end_stunt", 0x80102448u, 0x538u, run_end_stunt, "800B4200=s2;80100D5C=t1,t2,a2,t3,t4", 0, NULL },
    { "end_battle", 0x80101904u, 0x480u, run_end_battle, "800B4200=s2;80100D5C=t1,t2,a2,t3,t4", 0, NULL },
