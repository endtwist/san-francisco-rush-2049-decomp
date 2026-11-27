# seed spec (tools/native/targeted/seed_cases.py --fn voice_request_doppler_set): a handle whose low byte names a slot past the voice table (16 slots at
# 0x80215B00 in the pak_hotplug recording) and whose handle word there (slots 18, 19, 20: the word +8) equals the handle. The original reads on into the
# heap bytes after the table; the native code takes the VoiceSlot view at that place (nat_voice.h voice_slot_any). Seeds from SRC, record 0.
import sys
sys.path.insert(0, __import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)), '..'))
import dcc_lib

SRC = '/tmp/native-w5-sound/cases/native-merge3__pak_hotplug/8009570C.dcc'


def seeds(D):
    c = dcc_lib.read(SRC)[0]
    words = {a | 0x80000000: e for a, e, x in c['w']}
    out = []
    for slot, h in ((18, 0x1212), (20, 0x5514), (19, 0x7713)):
        w = dict(words)
        w[0x80215B00 + slot * 24 + 8] = h
        out.append({'args': [h, ('f', c['args'][1][1])], 'words': w, 'kids': c['kids']})
    return out
