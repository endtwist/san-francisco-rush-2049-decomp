#!/usr/bin/env python3
"""The game's OWN camera for a race-resident RDRAM dump.

Frame-DL roots (references/tracks-and-roads.md Finding 11): every race dump holds two frame display
lists (double buffer) that start the 3D pass with
    DA380007 P0      G_MTX load projection
    DA380005 M1      G_MTX mul  projection    (P = M1 . P0, view folded in)
    DA380003 M2      G_MTX load modelview
    DA380000 M3      G_MTX push+mul modelview
    DE000000 sky ...
followed by per-object blocks
    D8380002 40      G_POPMTX 1
    DA380000 Mobj    G_MTX push+mul modelview
    DE000000 wrap    -> 01 bbox VTX, 03 G_CULLDL, DE000000 <OBHD stream>, DF
    DE010000 next    branch to the next block
N64 Mtx = s15.16, 16 s16 integer parts then 16 u16 fractions, row-major,
row-vector convention (v' = v . M); G_MTX MUL sets top = M . top
(gbi.h / F3DEX2). For each drawn OBHD stream this walker records the full
local->clip matrix  C = Mobj . MVtop . P.

world->clip: a placed instance maps its raw local vertex v (1/16 ft) to world
ft as  w = (v/16) . m^T + pos  (track_mesh.py).  So  world->clip
= W^-1 . C  with  W = [[m^T/16, 0], [pos, 1]].  Every instance gives an
independent estimate; the largest mutually agreeing set (consensus) is
taken and the instances outside it are reported as outliers.
"""
import struct
import numpy as np


def read_mtx(ram, a):
    raw = ram.rd(a, 64)
    hi = struct.unpack('>16h', raw[:32])
    lo = struct.unpack('>16H', raw[32:])
    return np.array([(hi[i] * 65536 + lo[i]) / 65536.0 for i in range(16)], dtype=np.float64).reshape(4, 4)


def find_frame_roots(ram):
    """Addresses of 'DA380007 p, DA380005 q' pairs (projection load + mul)."""
    d = ram.d
    out = []
    i = d.find(b'\xda\x38\x00\x07')
    while i >= 0:
        if i % 8 == 0 and d[i + 8:i + 12] == b'\xda\x38\x00\x05':
            out.append(0x80000000 + i)
        i = d.find(b'\xda\x38\x00\x07', i + 4)
    return out


def walk_frame(ram, root, stream_set, max_cmds=200000):
    """-> list of (stream_addr, C 4x4) for every DE call into an OBHD stream,
    plus the viewport if a G_MOVEMEM viewport is seen (not needed so far)."""
    P = np.eye(4)
    mv = [np.eye(4)]
    draws = []
    stack = []          # return addresses for DE00 calls into non-object DLs
    a = root
    for _ in range(max_cmds):
        w0, w1 = ram.u32(a), ram.u32(a + 4)
        op = w0 >> 24
        if op == 0xDA:
            p = (w0 & 0xFF) ^ 0x01          # undo the G_MTX_PUSH xor (F3DEX2)
            m = read_mtx(ram, w1 | 0x80000000)
            if p & 0x04:                    # projection
                P = m if p & 0x02 else m @ P
            else:
                top = m if p & 0x02 else m @ mv[-1]
                if p & 0x01:
                    mv.append(top)
                else:
                    mv[-1] = top
        elif op == 0xD8:
            n = w1 // 64
            for _ in range(n):
                if len(mv) > 1:
                    mv.pop()
        elif op == 0xDE:
            tgt = w1 | 0x80000000
            if (w0 >> 16) & 0xFF == 1:
                a = tgt
                continue
            if tgt in stream_set:
                draws.append((tgt, mv[-1] @ P))
            elif 0x80000000 <= tgt < 0x80800000 and len(stack) < 8:
                stack.append(a + 8)
                a = tgt
                continue
        elif op == 0xDF:
            if not stack:
                return draws
            a = stack.pop()
            continue
        a += 8
    raise RuntimeError('frame DL at %08x did not end' % root)


def world_to_clip(ram, insts, obhd, root):
    """Estimate world->clip from every placed instance drawn by the frame DL
    at `root`. -> (matrix, info dict)."""
    by_stream = {}
    for ins in insts:
        if ins['name'] in obhd:
            by_stream.setdefault(obhd[ins['name']]['cmds'], []).append(ins)
    draws = walk_frame(ram, root, set(by_stream))
    used = {}
    ests = []
    pts_src = []
    for s, C in draws:
        k = used.get(s, 0)
        used[s] = k + 1
        lst = by_stream[s]
        if len(lst) != 1:
            continue        # shared stream: draw order -> instance not unique
        ins = lst[0]
        Wm = np.zeros((4, 4))
        Wm[:3, :3] = np.array(ins['matrix']).T / 16.0
        Wm[3, :3] = ins['position']
        Wm[3, 3] = 1.0
        ests.append((ins['name'], np.linalg.inv(Wm) @ C))
        pts_src.append((ins['name'], ests[-1][1], ins['position'], max(obhd[ins['name']]['radius'], 1.0)))
    if not ests:
        raise RuntimeError('no uniquely placed instance drawn by frame DL %08x' % root)
    # consensus: the largest set of instances whose estimates agree with each
    # other (rel. max-element difference < 1e-5); the median of a mixed set
    # is no instance's matrix (stunt2: 2 clusters, references/tracks-and-roads.md)
    scale = max(np.abs(e[1]).max() for e in ests)
    agree = [[j for j in range(len(ests)) if np.abs(ests[i][1] - ests[j][1]).max() / scale < 1e-5]
             for i in range(len(ests))]
    best = max(range(len(ests)), key=lambda i: len(agree[i]))
    errs = [float(np.abs(e[1] - ests[best][1]).max() / scale) for e in ests]
    # Screen-space agreement. Far objects are drawn SCALED TOWARD THE EYE: the
    # game shrinks Mobj (rotation and camera-relative translation) by k < 1 so
    # the s15.16 translation stays under ~25,600 units (1/16 ft), e.g. stunt2
    # L2 k=0.852 |t|=25,585. That changes clip x,y,w by the same k (depth
    # differs), so the projection is identical. Measure it: project each
    # outlier instance's bounding cube with its own estimate and with the
    # consensus matrix and compare NDC x/y.
    M = ests[best][1]
    ndc_dev = 0.0
    for name, E, pos, rad in pts_src:
        c = np.array([[pos[0] + sx * rad, pos[1] + sy * rad, pos[2] + sz * rad, 1.0]
                      for sx in (-1, 1) for sy in (-1, 1) for sz in (-1, 1)])
        a, b = c @ E, c @ M
        ok = (a[:, 3] > 1) & (b[:, 3] > 1)
        if ok.any():
            d = np.abs(a[ok, :2] / a[ok, 3:4] - b[ok, :2] / b[ok, 3:4]).max()
            ndc_dev = max(ndc_dev, float(d))
    return ests[best][1], {'root': '%08X' % root, 'draws': len(draws), 'estimates': len(ests),
                           'consensus': len(agree[best]), 'max_ndc_dev_all_instances': ndc_dev, 'max_rel_spread': max(errs),
                           'median_rel_spread': float(np.median(errs)), 'chosen_instance': ests[best][0],
                           'outliers': [ests[i][0] for i in range(len(ests)) if i not in agree[best]]}
