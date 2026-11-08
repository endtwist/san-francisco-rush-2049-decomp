/* gamecore/render/rdl.h — high-level F3DEX2 display-list interpreter
 * ("RDL" = render draw list). Phase-1 prototype of the renderer lane
 * (docs/065, docs/056 sec. 9 "Graphics: high-level translation").
 *
 * Input : a big-endian 8 MB RDRAM image (gamecore's gc_rdram layout, or a
 *         de-swapped emulator dump) + the address of a frame display list
 *         (OSTask.data_ptr of the game's gfx task).
 * Output: a normalized draw list — triangles with clip-space + world-space
 *         positions, texel-space ST, shade colour, fog; per draw the full
 *         RDP state (combiner, othermode, colours, tiles), texture
 *         references (decoded from an emulated 4 KB TMEM, keyed), and the
 *         object (OBHD name + LOD) the geometry came from.
 *
 * The microcode is stock F3DEX2.NoN.fifo 2.08 (ucode text XXH3 =
 * 0x4C12DAE0534D7135, data = 0x3BE3FAD9073FEB78: both match RT64's GBI
 * database entry F3DEX2_NON_FIFO_2_08; docs/065 sec. 2), so the command
 * semantics below are standard GBI (gbi.h F3DEX_GBI_2).
 *
 * Nothing here is ROM-derived data: every table the interpreter uses (OBHD
 * catalog, matrices, vertices, textures) is read from the RDRAM image.
 * Evidence level of this module: V1 (structural agreement with emulator
 * frames + independent walkers; docs/065 sec. 8).
 */
#ifndef GC_RENDER_RDL_H
#define GC_RENDER_RDL_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- output records ------------------------------------------------- */

enum { RDL_KIND_TRIS = 0, RDL_KIND_TEXRECT = 1, RDL_KIND_FILLRECT = 2 };

typedef struct {
    float clip[4];   /* N64 clip space: v * MV * P (row vectors), z in [-w,w]   */
    float pos[4];    /* framebuffer clip space: viewport applied, x/w,y/w in
                        [-1,1] over the colour image (y up), z' = (z+w)/2       */
    float world[3];  /* v * MV (MV = model->world in this game, docs/053)      */
    float st[2];     /* texel units after G_TEXTURE scale (before tile shift /
                        uls); rects: texel coords of the corner                 */
    uint8_t rgba[4]; /* shade colour (vertex colour or lit); a = fog when G_FOG */
} RdlVertex;

typedef struct {
    uint8_t fmt, siz, pal, cms, cmt, masks, maskt, shifts, shiftt;
    uint16_t line, tmem;          /* line in 64-bit words, tmem word address */
    uint16_t uls, ult, lrs, lrt;  /* 10.2 fixed                              */
} RdlTile;

typedef struct {
    uint64_t key;        /* docs/062 texture key (first 8 bytes of SHA-256 of
                            the canonical tile image), shared with tools/content */
    uint32_t src;        /* RDRAM address the covering TMEM load read from     */
    uint32_t tlut_src;   /* RDRAM address of the TLUT load (CI), else 0        */
    uint32_t rice_crc;   /* Rice CalculateRDRAMCRC over the source rows (cross-
                            reference with Rice dumps / tools/content manifests) */
    uint16_t w, h;       /* effective dims (2^mask on wrapped axes, else tile) */
    uint8_t fmt, siz;    /* tile G_IM_FMT / G_IM_SIZ                           */
    uint8_t mode_s, mode_t; /* 0 wrap, 1 mirror, 2 clamp (effective)           */
    uint8_t tlut_type;   /* 0 none, 2 RGBA16, 3 IA16                           */
    uint8_t ok;          /* 1 decoded                                          */
    uint32_t uses;       /* draws referencing it                               */
    uint8_t *rgba;       /* w*h*4                                              */
} RdlTexture;

typedef struct {
    int      kind;            /* RDL_KIND_*                                    */
    uint32_t first_vertex;    /* into RdlFrame.verts, 3 per triangle           */
    uint32_t nverts;
    uint32_t dl_addr;         /* first command that drew into this batch       */
    /* RSP state */
    uint32_t geom;            /* geometry mode                                 */
    uint8_t  tex_on, tex_tile, tex_level;
    float    tex_scale[2];
    /* RDP state */
    uint32_t om_h, om_l;      /* othermode high / low                          */
    uint32_t comb_w0, comb_w1;/* G_SETCOMBINE words (low 24 bits of w0)        */
    uint8_t  prim[4], env[4], fogc[4], blend[4];
    uint32_t fill;
    uint8_t  prim_lod, prim_min;
    uint16_t prim_z, prim_dz;
    uint8_t  key_center[3], key_scale[3]; /* chroma key (unused by game so far) */
    uint16_t scissor[4];      /* ulx uly lrx lry, 10.2                         */
    uint32_t cimg, zimg;      /* colour / depth image addresses                */
    uint16_t cimg_w;
    uint8_t  ntiles;          /* tiles sampled: 2, or level+1 with TEXLOD (<=8) */
    RdlTile  tile[8];         /* tiles tex_tile .. tex_tile+ntiles-1           */
    int32_t  tex[8];          /* RdlFrame.textures index, -1 = none            */
    /* provenance */
    uint32_t texprog;         /* last G_DL target that starts with G_SETTIMG   */
    uint32_t object;          /* innermost called stream found in the OBHD idx */
    int32_t  object_idx;      /* RdlFrame.objects index, -1 = none             */
    int32_t  lod;             /* LOD slot of `object` in its OBHD entry        */
    int32_t  call;            /* RdlFrame.calls index (object call), -1 = none */
} RdlDraw;

typedef struct {
    char     name[16];
    uint32_t entry;           /* OBHD record address                           */
    uint32_t cmds[8];         /* LOD streams (0 = none)                        */
    float    dist[8];         /* LOD switch distances                          */
    uint32_t draws;           /* draws attributed in this frame                */
    uint8_t  source;          /* RDL_OBJSRC_*: where the identity came from    */
} RdlObject;

/* Object identity provenance (docs/065 phase 2, sec. 6). */
enum {
    RDL_OBJSRC_SCAN   = 1,   /* OBHD-shaped record found by the RDRAM scan
                                (labelled scaffolding: draw drivers whose DL
                                emission is not decompiled yet)              */
    RDL_OBJSRC_DRIVER = 2,   /* supplied by a decompiled draw driver via
                                RdlParams.objmap (e.g. the track scene-node
                                LOD select 0x8009C8F0, gamecore/track)       */
    RDL_OBJSRC_EMIT   = 3    /* emission time: the G_DLs the decompiled scene
                                draw driver (func_8009F058 -> 0x8009DD88 ->
                                0x8009C8F0) actually emitted this frame,
                                rdl_emit_objmap(); docs/065 sec. 15          */
};

/* One entry of a draw-driver object map: "a G_DL into `stream` draws level
 * `lod` of the model record at `record`" (record +0x00 = NUL-terminated
 * OBJS name, docs/044 model record / docs/050 OBHD). */
typedef struct {
    uint32_t stream;
    uint32_t record;
    int32_t  lod;
    uint32_t source;          /* RDL_OBJSRC_DRIVER (or SCAN for tools)         */
} RdlObjMapEntry;

/* One G_DL into an identified object stream, with the RSP state the game had
 * set up for it: what a per-object GLB substitute needs to be drawn with the
 * game's own transform, viewport, lights and fog (docs/065 sec. 6). */
typedef struct {
    int32_t  object_idx;      /* RdlFrame.objects index                        */
    int32_t  lod;
    uint32_t stream;          /* called stream (virtual)                       */
    uint32_t dl_addr;         /* address of the G_DL command                   */
    uint32_t first_draw;      /* draws [first_draw, first_draw + ndraws) belong */
    uint32_t ndraws;          /*   to this call (batches split at call edges)  */
    float    mv[4][4];        /* MV at the call (row vectors, model -> world)  */
    float    proj[4][4];      /* P at the call (projection x camera)           */
    int16_t  vp_scale[4], vp_trans[4];
    float    fog_mul, fog_ofs;
    uint32_t geom;            /* geometry mode at the call                     */
    uint8_t  nlights;
    float    light_col[3][3]; /* light 0..nlights-1, then ambient              */
    float    light_dir[3][3];
    float    lookat[2][3];
} RdlObjCall;

typedef struct {
    uint32_t op_count[256];   /* executed commands per opcode                  */
    uint32_t unknown_ops;     /* opcodes without a handler (logged)            */
    uint32_t cmds;            /* total executed                                */
    uint32_t dl_calls, dl_branches, culldl_tested, culldl_culled;
    uint32_t vtx_loaded, tris_in, tris_culled_face, tris_offscreen;
    uint32_t mtx_loads, mtx_pushes, mtx_pops, mtx_mul;
    uint32_t tmem_loadblock, tmem_loadtile, tmem_loadtlut;
    uint32_t texrects, fillrects;
    uint32_t errors;
    char     first_error[160];
} RdlStats;

typedef struct {
    RdlVertex  *verts;   uint32_t nverts,   cap_verts;
    RdlDraw    *draws;   uint32_t ndraws,   cap_draws;
    RdlTexture *textures;uint32_t ntextures,cap_textures;
    RdlObject  *objects; uint32_t nobjects, cap_objects;
    int32_t    *obj_calls; uint32_t nobj_calls, cap_obj_calls; /* object index per G_DL into an
                                         OBHD stream, in execution order       */
    RdlObjCall *calls;   uint32_t ncalls,   cap_calls;     /* same calls, full records */
    RdlStats    stats;
    uint32_t    dl_start;
    uint16_t    fb_w, fb_h;  /* framebuffer dims used for pos[] (scissor)  */
    /* viewport as last set (s16, 1/4 px) */
    int16_t     vp_scale[4], vp_trans[4];
} RdlFrame;

/* ---- API ------------------------------------------------------------ */

typedef struct {
    const uint8_t *rdram;     /* big-endian RDRAM image                        */
    uint32_t       rdram_size;/* bytes (<= 8 MB)                               */
    uint32_t       dl_start;  /* frame DL (virtual 0x80xxxxxx or physical)     */
    int            build_objects; /* object identity: bit0 = draw-driver tables
                                     (track scene nodes + model tables, default),
                                     bit1 = OBHD RDRAM scan (phase-1 scaffolding) */
    int            decode_textures;
    uint32_t       max_cmds;  /* 0 -> 2,000,000                                */
    void          *trace;     /* FILE*: one line per executed command, or NULL */
    int            no_culldl; /* validation: ignore G_CULLDL (walk every object) */
    /* --- phase 2 (append-only; zero = phase-1 behaviour) --- */
    float          clip_x_scale;  /* widescreen: x frustum planes at |x| <= k*w for
                                     G_CULLDL and off-screen triangle rejection
                                     (k = target aspect / (4/3); 0 or 1 = N64)  */
    const RdlObjMapEntry *objmap; /* draw-driver object identity; when set, the
                                     OBHD scan only fills streams the map lacks */
    uint32_t       nobjmap;
    int            no_scan;       /* with objmap: do not run the OBHD scan at all */
} RdlParams;

/* Interpret one frame display list. Returns 0 on success (frame->stats.errors
 * may still be non-zero for recoverable problems); <0 on fatal error. */
int  rdl_run_frame(const RdlParams *p, RdlFrame *frame);
void rdl_frame_free(RdlFrame *frame);

/* OBHD scan (also used by rdl_run_frame when build_objects): every record of
 * the shape docs/017/025/050 describe (NUL-terminated [A-Z0-9_]{2,15} name,
 * +0x20 LOD0 stream whose first opcode is a known F3DEX2 command, LOD records
 * of 16 B from +0x1C). Returns the number of records found. */
uint32_t rdl_scan_objects(const uint8_t *rdram, uint32_t size, RdlFrame *frame);

/* Locate the game's gfx OSTask pair (type 1, F3DEX2 ucode) in RDRAM.
 * out[i] = task address; data_ptr/data_size via rdl_task_dl(). Returns count. */
int  rdl_find_gfx_tasks(const uint8_t *rdram, uint32_t size, uint32_t out[4]);
void rdl_task_dl(const uint8_t *rdram, uint32_t task, uint32_t *data_ptr, uint32_t *data_size,
                 uint32_t *ucode, uint32_t *ucode_data);

/* Draw-driver object map for the track scene (docs/044 scene nodes + model
 * tables): every model record reachable from the scene nodes, all levels.
 * Uses the decompiled LOD select's data layout (gamecore/track/track_render.h).
 * Writes up to `cap` entries, returns the count. rdram is big-endian. */
uint32_t rdl_driver_track_objmap(const uint8_t *rdram, uint32_t size, RdlObjMapEntry *out, uint32_t cap);

/* Emission-time object identity (docs/065 sec. 15). `dl` is the display list
 * the scene draw driver just emitted (big-endian Gfx words, `dl_bytes` long:
 * in production the bytes between the gfx cursor 0x801497C8 before and after
 * the per-view func_8009F058 loop). Every G_DL whose target is a level stream
 * of a scene node's model record becomes one entry (record = the record whose
 * level table holds it, lod = its index; first occurrence, source
 * RDL_OBJSRC_EMIT). Streams held by two different records are counted in
 * *ambiguous (0 on every capture so far) and attributed to the first. Pass
 * the result as RdlParams.objmap. Returns the entry count. */
uint32_t rdl_emit_objmap(const uint8_t *rdram, uint32_t size, const uint8_t *dl, uint32_t dl_bytes,
                         RdlObjMapEntry *out, uint32_t cap, uint32_t *ambiguous);

/* Host view parameters for game-side culling (docs/065 sec. 7, widescreen).
 * The N64 game culls for a 4:3 view in two places: the RSP frustum (G_CULLDL
 * and triangle clip, handled here by RdlParams.clip_x_scale) and the CPU-side
 * per-road-stretch scenery mask (0x8009EBC0, gamecore/track
 * trk_scenery_cull(vp, eye, force_all)). Game-side culling ports read this
 * block; the default (aspect 4/3) reproduces the ROM exactly. */
typedef struct {
    float aspect;             /* output width/height; 4/3 = N64               */
    int   scenery_force_all;  /* pass as trk_scenery_cull force_all when the
                                 view is wider than 4:3 (scenery the stretch
                                 mask hides may be inside the wider frustum)   */
} RdlHostView;
const RdlHostView *rdl_host_view(void);
void rdl_set_host_view(const RdlHostView *v);
/* The scenery-mask call the scene walker port makes (rdl_hostcull.c):
 * trk_scenery_cull(vp, eye, force_all) with force_all from the host view
 * (wider than 4:3 and scenery_force_all). Needs gamecore/track at link time.
 * Returns the ROM function's stretch ordinal. */
int rdl_host_scenery_cull(int vp, const float eye[3]);
/* Same, for a call site that passes the ROM's own force_all argument
 * (func_8009F058 passes 0): force_all = rom_force_all || host decision. */
int rdl_host_scenery_cull_rom(int vp, const float eye[3], int rom_force_all);
/* x clip scale for RdlParams.clip_x_scale from the host aspect (>= 1). */
float rdl_host_clip_x_scale(void);

/* Serialise a frame into one contiguous little-endian blob ("RDLF" v1, layout
 * in rdl_pack.c / docs/065 sec. 12) that the Metal renderer reads directly
 * (RHLEPackedFrame). *out is malloc'd. Returns 0 on success. */
int  rdl_pack_frame(const RdlFrame *f, uint8_t **out, size_t *len);

/* Decode helpers shared with the tools. */
const char *rdl_op_name(uint8_t op);
/* Human-readable combiner "(a-b)*c+d" per cycle; buf >= 160 bytes. */
void rdl_combiner_str(uint32_t w0, uint32_t w1, char *buf, size_t n);
/* Blender cycle string from othermode L; buf >= 96 bytes. */
void rdl_blender_str(uint32_t om_l, char *buf, size_t n);

#ifdef __cplusplus
}
#endif
#endif
