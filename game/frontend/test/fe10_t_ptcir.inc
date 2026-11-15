    /* fe10_ptcir.c targets — lane b13a, docs/095 */
    /* batch 15 (docs/106 sec. 5): the draft entries, run through run_entry (fe10_w_ptrec.inc) */
    { "cir_row", 0x8039A448u, 0x8Cu, run_cir_row, "", 1 },
    { "cir_models", 0x8039A4D4u, 0xB30u, run_cir_models, "", 0 },
    { "cir_leave", 0x8039B00Cu, 0x114u, run_cir_leave, "", 0 },
    { "cir_build", 0x8039B560u, 0x3A8u, run_cir_build, "", 0 },
    { "cir_layout", 0x8039BB80u, 0x2C8u, run_cir_layout, "", 0 },
    { "cir_setup", 0x8039BE48u, 0x2F8u, run_cir_setup, "", 0 },
    { "cir_screen", 0x8039C140u, 0x7C0u, run_cir_screen, "", 0 },
    /* batch 15 drafts (docs/104): unl_circuit_progress and the four text helpers (implicit interface: REF gets
     * (buffer[, player]) in s0 [, s1 / s2]; the same maps are in ported/test/ipa_maps.txt for C callers) */
    { "cir_unl", 0x8039B120u, 0xF4u, run_cir_unl, "", 0 },
    { "cir_s908", 0x8039B908u, 0x80u, run_cir_s908, "", 0, "s0,s1" },
    { "cir_s988", 0x8039B988u, 0x98u, run_cir_s988, "", 0, "s0,s2" },
    { "cir_sa28", 0x8039BA28u, 0xB8u, run_cir_sa28, "", 0, "s0" },
    { "cir_sae0", 0x8039BAE0u, 0xA0u, run_cir_sae0, "", 0, "s0" },
    /* batch 15 final lane F (docs/116) */
    { "cir_code", 0x8039B214u, 0x344u, run_cir_code, "", 0 },
