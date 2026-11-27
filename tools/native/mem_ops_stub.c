/* tools/native/mem_ops_stub.c -- the one core.c symbol that native_ser.c references (gc_mem_ops, defined by game/core/core.c since the
 * switch). The standalone tests that do not link core.c define it here: no address view is attached, the pointer stays NULL. */
#include "core.h"
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
const GcMemOps *gc_mem_ops;
