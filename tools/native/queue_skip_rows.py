#!/usr/bin/env python3
"""tools/native/queue_skip_rows.py -- skip rows for perturbed cases that change a word of one of the game's OS message queues out of its range.

  queue_rows.py PFAIL.json [--out FILE.tsv]

PFAIL.json: the failing perturbed cases of a diffcheck run, one object per case: fn, addr, hash, idx, seed (the recorded case the variant was made from), change
(the DC_PERTURB_LOG field: `wADDR OLD NEW;...`, `argK OLD NEW`). A case gets a row when one word it changes is a word of a queue below whose value no writer can
store (the queue words change only in the OS queue functions; the proofs are those of the earlier rows of this directory for the same words, restated in
QUEUES). Every other case is printed as not covered: it needs its own proof or a fix.
"""
import argparse, json, sys

REF_OS = ('reference game/core/os_shim.c:21-27 osCreateMesgQueue sets validCount 0, first 0, msgCount = count; os_shim.c:40-50 osSendMesg / 52-62 osJamMesg '
          'add a message only while validCount < msgCount; 64-75 osRecvMesg takes one only while validCount > 0; first moves modulo msgCount')

# queue base -> (name, msgCount, creation in the reference, creation in the native code)
QUEUES = {
    0x80142728: ('the sound command lock', 1, 'game/boot/boot_gfx.c:48 rom_osCreateMesgQueue(0x80142728u, 0x80142768u, 1)', 'game/native/host.c:240 / :253 osCreateMesgQueue(&s_snd_lock, s_snd_lock_msg, 1)'),
    0x801427A8: ('the sound command queue', 128, 'game/audio/sound_cmd_thread.c:54 rom_osCreateMesgQueue(CMDQ, 0x80142B70u, 0x80)', 'game/native/service_queues.c:49 osCreateMesgQueue of SERVICE_QUEUE_SND_CMD (count 128)'),
    0x801497A8: ('the input lock (mutex_queue)', 1, 'game/input/input_init.c:144 osCreateMesgQueue(0x801497A8, 0x80152730, 1)', 'game/native/host.c:267 osCreateMesgQueue(&s_input_lock, s_input_lock_msg, 1)'),
    0x801497D0: ('the Controller Pak / serial lock (lock_queue)', 1, 'the serial lock of the reference (osCreateMesgQueue with one slot, then one token)', 'game/native/host.c:306 osCreateMesgQueue(&s_si_queue, s_si_queue_msg, 1)'),
    0x801461D0: ('the text / font lock (gfx_mq)', 1, 'game/boot/game_late_init.c:85 osCreateMesgQueue(0x801461D0, 0x801461FC, 1)', 'game/native/host.c:162 osCreateMesgQueue(&s_text_lock, s_text_lock_msg, 1)'),
    0x80152770: ('the heap lock', 1, 'the heap lock of the reference (osCreateMesgQueue with one slot)', 'game/native/host.c:148 osCreateMesgQueue(&s_heap_lock, s_heap_lock_msg, 1)'),
    0x80152750: ('the audio task reply queue (the menu lock of sync_acquire_menu)', 1, 'game/audio/audio_init.c:41 rom_osCreateMesgQueue(0x80152750u, 0x8015276Cu, 1)', 'game/audio/audio_init.c:60 service_queue_create(SERVICE_QUEUE_AUDIO_REPLY) (game/native/service_queues.c:22, count 1)'),
    0x80038368: ('the MusyX hardware lock', 1, 'game/audio/musyx/hw_lock_init.c:17 rom_osCreateMesgQueue(0x80038368u, 0x80038380u, 1)', 'game/audio/musyx/hw_lock_init.c:18 osCreateMesgQueue(&hw_lock_queue, hw_lock_token, 1)'),
}


# the one-slot buffers of the lock queues: every sender sends message 0 (git grep of the reference c6757b7a), and only a send stores into the buffer
MSGBUF = {
    0x80142768: (0x80142728, '47 sends rom_osSendMesg(0x80142728u, 0, 0) in 36 files'),
    0x80038380: (0x80038368, '3 sends rom_osSendMesg(0x80038368u, 0, 0): audio/musyx/hw_lock_init.c:18, hwEnableIrq.c:23, hwIRQLeaveCritical.c:15'),
    0x80152730: (0x801497A8, '10 sends rom_osSendMesg(0x801497A8u, 0, 0) in input/pad_process.c, input/input_init.c, input/controller_poll.c, audio/controller_input_state_clear.c'),
}


def field_of(w):
    """(queue base, field name, legal values predicate, range text) of a queue word, or None"""
    if w in MSGBUF:
        return MSGBUF[w][0], 'message buffer msg[0]', (lambda v: v == 0), '0'
    for q, (name, cnt, _, _) in QUEUES.items():
        o = w - q
        if o == 8:
            return q, 'validCount', (lambda v, c=cnt: v <= c), '0..%d' % cnt
        if o == 0xC:
            return q, 'first', (lambda v, c=cnt: v < c), '0..%d' % (cnt - 1) if cnt > 1 else '0'
        if o == 0x10:
            return q, 'msgCount', (lambda v, c=cnt: v == c), '%d' % cnt
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('pfail'); ap.add_argument('--out')
    a = ap.parse_args()
    rows, left = [], []
    for c in json.load(open(a.pfail)):
        hit = None
        for part in c['change'].split(';'):
            p = part.split()
            if len(p) != 3 or not p[0].startswith('w'):
                continue
            w, new = int(p[0][1:], 16), int(p[2], 16)
            f = field_of(w)
            if f and not f[2](new):
                hit = (w, int(p[1], 16), new, f)
                break
        if not hit:
            left.append(c); continue
        w, old, new, (q, fld, _, rng) = hit
        name, cnt, ref_mk, n64_mk = QUEUES[q]
        if w in MSGBUF:
            ev = ('variant of %s (%s): word 0x%08X 0x%X -> 0x%X; 0x%08X is msg[0], the one-slot message buffer of %s (OSMesgQueue 0x%08X, created with one slot by %s '
                  'of the reference c6757b7a); only osSendMesg / osJamMesg store into the buffer (%s), and every sender sends message 0: %s; native: %s, '
                  'its senders give NULL. So the word is 0: the case value is outside what any writer stores') % (
                c['seed'], c['change'], w, old, new, w, name, q, ref_mk, REF_OS, MSGBUF[w][1], n64_mk)
            rows.append('\t'.join([c['fn'], '0x' + c['addr'], c['hash'], 'perturbed', '%s %s (word 0x%08X)' % (name, fld, w), rng, '0x%X' % new, ev]))
            continue
        ev = ('variant of %s (%s): word 0x%08X 0x%X -> 0x%X; 0x%08X is the %s of %s (OSMesgQueue 0x%08X: validCount +8, first +0xC, msgCount +0x10), created once with '
              '%d slot%s by %s of the reference (c6757b7a) and %s of the native code; its words change only in the OS queue functions (%s; native: the queue '
              'functions of game/native/platform.c); no code stores into the queue words by address. So msgCount is %d, validCount 0..%d and first 0..%d: '
              'the case value is outside what any writer stores') % (
            c['seed'], c['change'], w, old, new, w, fld, name, q, cnt, '' if cnt == 1 else 's', ref_mk, n64_mk, REF_OS, cnt, cnt, cnt - 1)
        rows.append('\t'.join([c['fn'], '0x' + c['addr'], c['hash'], 'perturbed', '%s %s (word 0x%08X)' % (name, fld, w), rng, '0x%X' % new, ev]))
    out = open(a.out, 'w') if a.out else sys.stdout
    out.write('# tools/native/skips_allowed/%s: perturbed cases (lane native/coverage) that set a word of an OS message queue out of its range '
              '(tools/native/queue_skip_rows.py; changed inputs from DC_PERTURB_LOG of diffcheck --perturb 8, cases recorded over the 44 gram sessions)\n'
              % (a.out.split('/')[-1] if a.out else 'coverage-queues.tsv'))
    out.write('function\taddress\thash\tcase_dir\tfield\tlegal_range\tcase_value\tevidence\n')
    for r in rows:
        out.write(r + '\n')
    for c in left:
        print('not covered: %s %s %s | %s' % (c['fn'], c['hash'], c['change'][:80], c['msg'][:100]), file=sys.stderr)
    print('%d rows, %d cases left' % (len(rows), len(left)), file=sys.stderr)


if __name__ == '__main__':
    main()
