# game/native/loaders

Native resource loaders: every ROM resource format as ordinary C structs with real pointers and an address map, no
emulated memory. Design, formats and how the game uses them: `references/resource-loaders.md`.

```c
#include "nl_core.h"
#include "nl_formats.h"

NlLoadParams p = { .base = 0x80500000u, .flags = 10 /* 1 player, low detail */, .mirror = 0, .first = 1 };
const char *err;
NlRes *r = nl_res_load(90, file_bytes, file_size, &p, &err);       /* res/090_car02_ROCKET_ZX.bin */
const NlObjs *o = nl_res_objs(r);
const NlModel *m = nl_objs_find_model(o, "CAR3FRAME1");            /* real pointers: m->level[0].dl, .vtx */
u32 addr = nl_res_n64(r, m->level[0].dl);                          /* the address the original game had it at */
nl_res_free(r);
```

Files: `nl_core.h` (types, address map, entry points), `nl_dl.*` (display-list passes), `nl_objs.*` (OBJS containers),
`nl_formats.*` (strings, font metrics, placement, road, route, MusyX, songs, samples), `nl_save.*` (profile, ghost, block
checksum), `nl_data.*` (resource directory), `nl_arr.c` / `nl_internal.h` (typed arrays, pointer arrays, the blob),
`nl_gen.h` (generated from `tools/loaders/layouts.spec`). Plain C11; the only dependency is zlib (`nl_save.c`, ghost
frames). Nothing here includes the emulated runtime.
