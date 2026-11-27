/*
 * nat_stage.h -- the replay flag of the per-function harness.
 *
 * diffcheck (tools/native/harness/dc_main.c) checks a converted function against the recorded call log of the original. Where the
 * recorded state holds a value that the native state keeps in another form, the function reads the recording's form while the harness
 * replays a log: NAT_HARNESS() is 1 then. The game leaves nat_harness_replay 0, so the test is false in every game build.
 */
#ifndef NAT_STAGE_H
#define NAT_STAGE_H
#include <string.h>
#include "pp_rt.h"
#include "native/nat.h"

extern int nat_harness_replay;       /* native/nat_host.c */
#define NAT_HARNESS() (nat_harness_replay)

#endif
