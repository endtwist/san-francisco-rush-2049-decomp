/* tools/native/regcheck_boot_stub.c -- the hand ports of game/boot that production port objects now call by name (not through the registry).
 * The registry checker (game/tests/oracle/test/regcheck.c) only reads the registry tables and never runs a port, so its link takes
 * these six names as stubs instead of linking the boot spine, the kernel and the front-end screens. */
int bsp_resource_request(void) { return 0; }
void bv_mode_build(void) {}
int fe_mode_enabled(void) { return 0; }
int fe_players_car_taken(void) { return 0; }
int fe_players_other3(void) { return 0; }
int fe_players_other4(void) { return 0; }
