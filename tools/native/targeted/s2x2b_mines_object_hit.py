"""Seeds for mines_object_hit (0x8010DCFC): the hit handler of the object types whose model names it (object_models[t].callback; the cone / mine
types of the tracks), called directly by race_car_object_hit_test when a car touches such an object, so no session records a call (the attract
session hits one once). Per reference image of a race-type session (s2x2b_lib, the first image of each state) with a loaded track: for the first
placed object of each such type (level.placement_keys names the objects the venue made), the call race_car_object_hit_test makes when car slot 0
or the last car touches it: hit_record has set the object's hit flag (flags | 4) and its slot to the car's (the entry of the call)."""
import s2x2b_lib as L

TEMPLATE = {'addr': 0x8010DCFC, 'sym': b'mines_object_hit', 'ret': 'v', 'sp': 0x8081A000}
IMAGES = L.images(first_per_state=True)
OBJECT_MODELS, MODEL_SIZE, MODEL_COUNT = 0x80117530, 48, 122
LEVEL_PLACEMENT_KEYS = 0x80149770 + 0x50
NUM_CARS = 0x80152744
HANDLER = 0x8010DCFC
TARGET_FLAGS, TARGET_TYPE, TARGET_SLOT = 0x4, 0x10, 0x5C
KEYS = 4096


def setbyte(w, addr, v):
    a = addr & ~3
    sh = 24 - 8 * (addr & 3)
    w[a] = (w.get(a, 0) & ~(0xFF << sh)) | ((v & 0xFF) << sh)
    if not w[a]:
        del w[a]


def seeds(D):
    out = []
    for f in L.selected(IMAGES):
        w = L.words(f)
        types = {t for t in range(MODEL_COUNT) if L.word(w, OBJECT_MODELS + MODEL_SIZE * t + 8) == HANDLER}
        keys = L.word(w, LEVEL_PLACEMENT_KEYS)
        first = {}
        for i in range(KEYS if keys else 0):
            obj = L.word(w, keys + 4 * i)
            if (obj & 0xFF800000) != 0x80000000 or obj < 0x80100000:
                continue
            t = L.half(w, obj + TARGET_TYPE)
            if t in types and t not in first and L.byte(w, obj + TARGET_FLAGS) & 2:
                first[t] = obj
        cars = max(1, min(L.byte(w, NUM_CARS), 6))
        for obj in sorted(first.values()):
            for slot in sorted({0, cars - 1}):
                s = dict(w)
                setbyte(s, obj + TARGET_FLAGS, L.byte(w, obj + TARGET_FLAGS) | 4)
                setbyte(s, obj + TARGET_SLOT, slot)
                out.append({'args': [obj], 'words': s, 'kids': []})
    return out
