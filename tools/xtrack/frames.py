"""Frame conversion arcade roaddat -> N64 world (measured on arcade TE TRACK1 against the
N64 track1 road resource, references/tracks-and-roads.md).

roaddat (x north, y east, z down)  ->  N64 world (x east, y up, z north):
    N64 = T @ road,   T = [[0,1,0],[0,0,-1],[1,0,0]]     (no translation, no scale)
T is a signed permutation with det -1 (the N64 world is left-handed, references/tracks-and-roads.md).
PATH fuvs (f32[3][3]) are stored transposed relative to the N64 segment frame:
    N64 segment frame = T @ fuvs^T @ T^T          (262/262 forward track1 pairs within 2e-4)
SURF uvs (s16[3][3], 1.0 = 0x4000) use the same convention:
    N64 poly frame    = T @ uvs^T @ T^T
Both are exact re-arrangements of the entries (no rounding).
Arcade surface vertices: vertex 0 is world; vertex k = vertex 0 + uvs @ v_k (NOT uvs^T @ v_k:
with uvs @ v_k, 55% of flat and 66% of smooth TRACK1 non-first vertices land within 0.1 ft of
an N64 track1 vertex, against 3% and 0.6% with uvs^T; references/tracks-and-roads.md). So the arcade local
coordinates are uvs^T (p - v0) and the N64 local coordinates are T times them.
"""
import numpy as np

T = np.array([[0.0, 1.0, 0.0], [0.0, 0.0, -1.0], [1.0, 0.0, 0.0]])


def pos(p):
    p = np.asarray(p, np.float64)
    return p @ T.T


def frame_path(U):
    U = np.asarray(U, np.float64).reshape(3, 3)
    return T @ U.T @ T.T


def frame_surf_s16(U):
    U = np.asarray(U, np.float64).reshape(3, 3)
    return np.rint(T @ U.T @ T.T).astype(np.int64)
