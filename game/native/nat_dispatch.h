/*
 * nat_dispatch.h -- the native form of the computed calls (pp_call_i / pp_call_v / pp_call_f whose target is data).
 *
 * Source of the sets: tools/native/dispatch_sites.tsv (every registry call site of the 96 units of task U4-dispatch, the computed ones
 * with their full static target set from tools/native/dispatch_targets.tsv), cross-checked against callgraph_dynamic.tsv by
 * tools/native/dispatch_sites.py (no observed target is missing).
 *
 * Rule (audit R3): a callback word of the game state is never a u32 address in the native state. Each holder below has
 *   - a function-pointer type per signature (Nat*Fn), what the native call site calls through, and
 *   - an enum id (NatXxx) with a const table, where the word is hashed, serialized (it is part of the 22-session state image) or compared:
 *     the member holds the id (u8), the table maps id <-> N64 ROM address <-> function. nat_dispatch_rom(table, id) and
 *     nat_dispatch_id(table, rom) are the serializer's two directions (the model row: tools/native/dispatch_model_rows.tsv). 0 = no callback.
 *
 * The tables list the ROM address and the unit name; the function pointer is filled by the unit's native definition when it is
 * converted (`NAT_FN(name)` below is the extern of its native entry). Until then the pointer slot is NULL and the call site goes
 * through the registry thunk of the unit, which is what a mixed tree runs.
 *
 * Use of a holder, for the unit that converts a computed call:
 *     NatShapeTestFn fn = nat_shape_tests[kind];       // table call, index range as in the original
 *     if (fn(a0, a1, a2, 0)) { ... }
 */
#ifndef NAT_DISPATCH_H
#define NAT_DISPATCH_H
#include "pp_rt.h"

/* ---- signatures (the registry signature string of the call site in the comment) ---- */
typedef void (*NatAudioFrameFn)(u32 self);                                    /* "i": pp_call_v(cb, "i", cb): the callee gets its own entry as the argument */
typedef u32  (*NatAllocFn)(u32 size, u32 align);                              /* "ii" -> u32: MusyX host allocation hook (resource_alloc_init) */
typedef s32  (*NatShapeTestFn)(void *a0, void *a1, void *a2, s32 flag);      /* "iiii" -> s32: car/object shape tests; shapes 0..2 take (player *, pos *, size *), 3..5 (object *, player *, 0) */
typedef void (*NatObjectHitFn)(void *object);                                 /* "i": ObjectModel.callback(Object *) */
typedef void (*NatPakErrorFn)(s32 port, s32 error, s32 pages, s32 zero, s8 *retry, s8 *abort, s32 msg);   /* "iiiiiii" */
typedef void (*NatPakNoteFn)(void *handle);                                   /* "i": the completion callback of a note object (Object.func at +8) */

/* ---- target tables: X(ID, ROM address, unit name, signature class) ---- */
#define NAT_AUDIO_FRAME_TARGETS(X) \
    X(NAT_AF_SND_AUDIO_FRAME, 0x80013DECu, snd_audio_frame)
#define NAT_ALLOC_TARGETS(X) \
    X(NAT_AL_RESOURCE_ALLOC_INIT, 0x8010FC80u, resource_alloc_init)
#define NAT_SHAPE_TARGETS(X) /* index = ObjectModel.kind (0..5) = the word index of the table at 0x80117518 */ \
    X(NAT_SH_CAR_PROXIMITY_TEST, 0x8010C6C8u, car_proximity_test) \
    X(NAT_SH_OVERLAP_TARGET, 0x8010C448u, OverlapTarget) \
    X(NAT_SH_TARGET_OVERLAP_LOW, 0x8010C588u, target_overlap_low) \
    X(NAT_SH_TARGET_OVERLAP_NONE, 0x8010C7CCu, target_overlap_none) \
    X(NAT_SH_OBJECT_BOX_CAR_COLLIDE, 0x8010C02Cu, object_box_car_collide) \
    X(NAT_SH_CAMERA_SCENE_TRIGGER_UPDATE, 0x8010C2E4u, camera_scene_trigger_update)
#define NAT_OBJECT_HIT_TARGETS(X) /* ObjectModel.callback of the 122 records (the three entries with a rom_ name have no registry unit) */ \
    X(NAT_OH_ANIM_OBJECT_START, 0x800C1604u, anim_object_start) \
    X(NAT_OH_TARGET_PICKUP_COLLECT, 0x8010DF90u, target_pickup_collect) \
    X(NAT_OH_TARGET_VISUAL_START, 0x8010E72Cu, target_visual_start) \
    X(NAT_OH_TARGET_KNOCKDOWN_START, 0x8010D9CCu, target_knockdown_start) \
    X(NAT_OH_TARGET_HIT_ROM_8010DCFC, 0x8010DCFCu, rom_8010DCFC) \
    X(NAT_OH_TARGET_HIT_STATIONARY_START, 0x8010DAF8u, target_hit_stationary_start) \
    X(NAT_OH_TARGET_HIT_TURN_START, 0x8010DBB8u, target_hit_turn_start) \
    X(NAT_OH_ROM_8010D3C0, 0x8010D3C0u, rom_8010D3C0) \
    X(NAT_OH_ROM_8010C7F4, 0x8010C7F4u, rom_8010C7F4)
#define NAT_PAK_ERROR_TARGETS(X) \
    X(NAT_PE_PAK_ERROR_BOX, 0x800DE20Cu, pak_error_box)
#define NAT_PAK_NOTE_TARGETS(X) \
    X(NAT_PN_GHOST_ENTRIES_DROP, 0x80094C28u, ghost_entries_drop)

/* ---- ids (0 = none) and ROM addresses ---- */
#define NAT_DISPATCH_ENUM(ID, ROM, NAME) ID,
#define NAT_DISPATCH_ROMS(ID, ROM, NAME) ROM,
typedef u8 NatAudioFrame;  typedef u8 NatAlloc;  typedef u8 NatShape;  typedef u8 NatObjectHit;  typedef u8 NatPakError;  typedef u8 NatPakNote;

enum { NAT_AF_NONE = 0, NAT_AUDIO_FRAME_TARGETS(NAT_DISPATCH_ENUM) NAT_AF_COUNT_ };
enum { NAT_AL_NONE = 0, NAT_ALLOC_TARGETS(NAT_DISPATCH_ENUM) NAT_AL_COUNT_ };
enum { NAT_SH_COUNT_ = 0 + 6 };   /* the shape table is indexed by ObjectModel.kind itself (0..5): no id enum, the table is positional */
enum { NAT_OH_NONE = 0, NAT_OBJECT_HIT_TARGETS(NAT_DISPATCH_ENUM) NAT_OH_COUNT_ };
enum { NAT_PE_NONE = 0, NAT_PAK_ERROR_TARGETS(NAT_DISPATCH_ENUM) NAT_PE_COUNT_ };
enum { NAT_PN_NONE = 0, NAT_PAK_NOTE_TARGETS(NAT_DISPATCH_ENUM) NAT_PN_COUNT_ };

/* ROM address of an id (the serializer, export) and id of a ROM address (import); an address that is not in the set cannot occur
 * (the static sets are complete: dispatch_sites.py) and imports as id 0 with the original word kept by the caller's token. */
static inline u32 nat_dispatch_rom(const u32 *roms, u32 count, u32 id) { return (id && id < count) ? roms[id] : 0; }
static inline u32 nat_dispatch_id(const u32 *roms, u32 count, u32 rom)
{
    for (u32 i = 1; i < count; i++)
        if (roms[i] == rom)
            return i;
    return 0;
}

#define NAT_DISPATCH_ROM_TABLE(NAME, LIST) static const u32 NAME[] = { 0, LIST(NAT_DISPATCH_ROMS) };

#endif
