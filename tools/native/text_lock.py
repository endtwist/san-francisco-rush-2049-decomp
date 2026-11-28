#!/usr/bin/env python3
"""text_lock.py FILES...: the text display lock (the font mutex at 0x801461D0, `arr_801461C0[4]` of the model) is taken and given through
text_mutex_take() / text_mutex_give() (native/host.h) instead of osRecvMesg / osSendMesg registry calls on the queue address.

Forms rewritten: rom_osRecvMesg(Q, 0, 1) and rom_osSendMesg(Q, 0, 0) where Q is 0x801461D0u, FONT_QUEUE, n64_map(&arr_801461C0[4]), a
local `u32 NAME = n64_map(&arr_801461C0[4]);`, or a macro/inline function that expands to one of these. The local is removed when
nothing else in the file uses it."""
import re, sys

QUEUE_FORMS = [r'0x801461D0u', r'n64_map\(&arr_801461C0\[4\]\)', r'text_lock_queue\(\)', r'QLOCK', r'LOCK', r'FONT_QUEUE']


def process(path):
    src = open(path).read()
    orig = src
    # file-level aliases of the queue
    names = []
    for m in re.finditer(r'^[ \t]*u32 (\w+) = n64_map\(&arr_801461C0\[4\]\);[^\n]*\n', src, re.M):
        names.append(m.group(1))
    forms = list(QUEUE_FORMS) + [re.escape(n) for n in names]
    alt = '|'.join(forms)
    # LOCK / QLOCK are only the text lock when the file defines them as the queue
    ok_macro = {n for n in ('LOCK', 'QLOCK') if re.search(r'#define %s\b[^\n]*(?:801461D0|arr_801461C0)' % n, src)}
    def repl_recv(m):
        q = m.group(1)
        if q in ('LOCK', 'QLOCK') and q not in ok_macro:
            return m.group(0)
        return 'text_mutex_take()'
    def repl_send(m):
        q = m.group(1)
        if q in ('LOCK', 'QLOCK') and q not in ok_macro:
            return m.group(0)
        return 'text_mutex_give()'
    src = re.sub(r'rom_osRecvMesg\((%s), 0, 1\)' % alt, repl_recv, src)
    src = re.sub(r'rom_osSendMesg\((%s), 0, 0\)' % alt, repl_send, src)
    # a (void) cast in front of a call that now returns nothing
    src = re.sub(r'\(void\)\s*text_mutex_(take|give)\(\)', r'text_mutex_\1()', src)
    if src == orig:
        return 0
    for n in names:
        rest = re.sub(r'^[ \t]*u32 %s = n64_map\(&arr_801461C0\[4\]\);[^\n]*\n' % re.escape(n), '', src, flags=re.M)
        if not re.search(r'\b%s\b' % re.escape(n), rest):
            src = rest
    if '"native/host.h"' not in src:
        if '#include "native/layout.h"\n' in src:
            src = src.replace('#include "native/layout.h"\n', '#include "native/layout.h"\n#include "native/host.h"\n', 1)
        else:
            incs = list(re.finditer(r'^#include .*\n', src, re.M))
            at = incs[-1].end() if incs else 0
            src = src[:at] + '#include "native/host.h"\n' + src[at:]
    open(path, 'w').write(src)
    return len(re.findall(r'text_mutex_(take|give)\(\)', src))


if __name__ == '__main__':
    tot = 0
    for p in sys.argv[1:]:
        k = process(p)
        if k:
            print(p, k)
        tot += k
    print('total', tot)
