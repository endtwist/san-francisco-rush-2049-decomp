#!/usr/bin/env python3
"""tools/gate/mutate_main_thread.py — mutation kill rate of
tools/gate/main_thread_oracle.c on gcb's main-thread handler (docs/061 P7).

Each mutant is one textual change of Rush2049-Mac/Sources/GameCoreBridge/gcb.c
(main_thread_msg and its helpers); the mutated copy is built into the oracle
(tools/gate/main_thread_oracle.sh <copy>) and is KILLED when the oracle fails.
The unmutated file must pass first. Writes nothing in the repo; copies live in
$GC_BUILD_DIR/gate/mut/. Exit 0 iff the original passes and every mutant is
killed."""
import os, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
GCB = os.path.join(ROOT, 'Rush2049-Mac/Sources/GameCoreBridge/gcb.c')
B = os.path.join(os.environ.get('GC_BUILD_DIR', '/tmp/appfix-build6'), 'gate', 'mut')
os.makedirs(B, exist_ok=True)

MUTANTS = [
    ('done toggle at 0x80115BCC (the batch-8 address)', '#define A_DONE_TOGGLE 0x801161CCu', '#define A_DONE_TOGGLE 0x80115BCCu'),
    ('done toggle ^ 2', 'gc_w32(A_DONE_TOGGLE, gc_r32(A_DONE_TOGGLE) ^ 1u);', 'gc_w32(A_DONE_TOGGLE, gc_r32(A_DONE_TOGGLE) ^ 2u);'),
    ('done: no depth decrement', 'gc_w32(A_RSPQ_DEPTH, gc_r32(A_RSPQ_DEPTH) - 1u);', ';'),
    ('frame index not flipped', 'gc_w8(A_FRAMEIDX, (u8)(gc_r8(A_FRAMEIDX) ^ 1u));', ';'),
    ('frame index set to 1', 'gc_w8(A_FRAMEIDX, (u8)(gc_r8(A_FRAMEIDX) ^ 1u));', 'gc_w8(A_FRAMEIDX, 1);'),
    ('2750: no depth increment', 'gc_w32(A_RSPQ_DEPTH, gc_r32(A_RSPQ_DEPTH) + 1u);\n    if (host)', ';\n    if (host)'),
    ('2750: render flag kept', 'static void main_on_frame_done(int host)\n{\n    gc_w8(A_FS_RENDER, 0);', 'static void main_on_frame_done(int host)\n{\n    ;'),
    ('2750: no frame end', 'if (live_step(RDL_LIVE_END, &g_live_e) != 0) return;', ';'),
    ('retrace: depth <= 2', 'gc_r32(A_RSPQ_DEPTH) < 2u;', 'gc_r32(A_RSPQ_DEPTH) <= 2u;'),
    ('retrace: depth signed', 'gc_r32(A_RSPQ_DEPTH) < 2u;', '(s32)gc_r32(A_RSPQ_DEPTH) < 2;'),
    ('retrace: no field-count condition', '&& gc_r32(A_SC_FIELDS) != gc_r32(A_END_FIELD)', ''),
    ('retrace: field count vs 0x8002EB94', '&& gc_r32(A_SC_FIELDS) != gc_r32(A_END_FIELD)', '&& gc_r32(A_SC_FIELDS) != gc_r32(0x8002EB94u)'),
    ('retrace: no framebuffer condition', 'return nxt == cur && ', 'return '),
    ('retrace: no 0x80035471 condition', '(s8)gc_r8(A_FS_PENDING) == 0 && ', ''),
    ('retrace: no 0x80035470 condition', '(s8)gc_r8(A_FS_CURRENT) == 0 && ', ''),
    ('retrace: no 0x80035472 condition', '(s8)gc_r8(A_FS_RENDER) == 0\n', '1\n'),
    ('retrace: 0x80151AE0 not reset', '        gc_w32(A_RETRACES, 0);\n', ''),
    ('retrace: 0x80151AE0 not counted', '    gc_w32(A_RETRACES, gc_r32(A_RETRACES) + 1u);\n    return taken;', '    return taken;'),
    ('retrace: no frame begin', 'if (live_on() && live_step(RDL_LIVE_BEGIN, &g_live_b) == 0) g_frame_drawn = 1;\n        else memset', 'if (0) g_frame_drawn = 1;\n        else memset'),
    ('retrace: 0x80035470 not set', '        gc_w8(A_FS_CURRENT, 1);\n', ''),
    ('retrace: message 0', 'pp_ai(Q_FSYNC), pp_ai(A_MSG_ABF), pp_ai(1));', 'pp_ai(Q_FSYNC), pp_ai(0), pp_ai(1));'),
    ('retrace: sent to the main queue', 'pp_ai(Q_FSYNC), pp_ai(A_MSG_ABF), pp_ai(1));', 'pp_ai(Q_MAIN), pp_ai(A_MSG_ABF), pp_ai(1));'),
    ('type 2 handled as 2750', '    case 2:\n        g_mt_msgs[1]++;', '    case 2:\n        g_mt_msgs[1]++; main_on_frame_done(host); break;'),
    ('unknown type handled as retrace', '        g_mt_msgs[3]++;\n', '        g_mt_msgs[3]++; main_on_retrace();\n'),
]


def run(path, tag):
    env = dict(os.environ, MT_TAG=tag)
    p = subprocess.run([os.path.join(ROOT, 'tools/gate/main_thread_oracle.sh'), path], env=env,
                       stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
    last = (p.stdout.strip().splitlines() or ['(no output)'])[-1]
    return p.returncode, last


def main():
    src = open(GCB).read()
    rc, last = run(GCB, 'orig')
    print(f'original: {last}')
    if rc != 0:
        print('original does not pass: no mutation run'); return 1
    killed = 0
    for i, (name, old, new) in enumerate(MUTANTS):
        n = src.count(old)
        if n != 1:
            print(f'M{i:02d} {name}: pattern found {n} times (fix the mutant list)'); return 2
        path = os.path.join(B, f'gcb_m{i:02d}.c')
        open(path, 'w').write(src.replace(old, new))
        rc, last = run(path, f'm{i:02d}')
        k = rc != 0
        killed += k
        print(f'M{i:02d} {"KILLED  " if k else "SURVIVED"} {name}: {last}')
    print(f'mutation: {killed}/{len(MUTANTS)} killed ({100.0 * killed / len(MUTANTS):.1f} %)')
    return 0 if killed == len(MUTANTS) else 1


if __name__ == '__main__':
    sys.exit(main())
