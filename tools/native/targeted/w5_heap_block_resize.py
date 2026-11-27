"""Seeds for heap_block_resize (0x800CBBD4): the seeds of r5_heap_block_resize.py, with each heap's end word as the game's heaps have it. heap_init's
caller sets the end of the default heap to the RAM's end (heap_system_init: osMemSize | 0x80000000, 0x80800000 with the Expansion Pak), and a heap's
blocks never reach past it; r5_heap_block_resize.py ended each heap right after its last block, so a block the call carves or a size a variant grows
had no heap bytes behind it (the native arena ends at the heap's end: nat_heap_block_new, header past the arena). Here the heap at 0x80300000 ends at
the RAM's end, or, with a second heap at 0x80310000 on its chain, where that heap starts, and the second heap ends at the RAM's end. The call reads
the end word only through heap_find (the address must lie in [first block, end)), which every seed's address still does. Entry only; the reference
records the result (seed_cases.py)."""
import r5_heap_block_resize as R

TEMPLATE = R.TEMPLATE
RAM_END = 0x80800000


def phys(a):
    return a & 0x1FFFFFFF


def seeds(D):
    out = []
    for s in R.seeds(D):
        w = dict(s['words'])
        two = phys(R.H2) in w or R.H2 in w
        for base, end in ((R.H1, R.H2 if two else RAM_END), (R.H2, RAM_END)):
            if base + 16 in w:
                w[base + 16] = end
            elif phys(base + 16) in w:
                w[phys(base + 16)] = end
        out.append(dict(s, words=w))
    return out
