"""tools/native/placeholder_names.py -- which names of the native model are placeholders (a name that only says where the
bytes are, not what they are). One definition for gen_native.py (what may collapse to padding when nobody uses it) and
naming_worklist.py (what has still to be named).

  unk      unk_<offset>, unk_<address>             a member or global the access trace found, nothing named it
  arr      arr_<address>                           an array block of the state map without a name
  heap     heap_<address>_<size>                   a heap record type named after its allocation
  raw      raw_<offset>                            view-only bytes of an access shape no union expresses
  rec      rec<digits>                             a record number
  addr     <word>_<ADDRESS>[_t]                    anything with an N64 address in its name (os_thread_800354F0, hud_801234AC_t)
  offset   <word>_<HEX OFFSET>                     a name made unique by appending the member's own offset (in_game_7C8, handle_48)
"""
import re

ADDR_RX = re.compile(r'(?:^|_)8[0-9A-F]{7}(?:_|$)')
# heap_ and arr_ are placeholders only in their address forms (heap_800992AC_5440, arr_8011650C): heap_lock_created, heap_len (zlib) are real names
PREFIX_RX = re.compile(r'^(unk|raw)_|^(arr)_8[0-9A-F]{7}|^(heap)_8[0-9A-F]{7}_|^rec\d')


def placeholder_class(name, off=None):
    """'' for a real name, else the class of the placeholder (see the module doc). off: the N64 offset of a member."""
    if name.startswith('NAT_SID_'):
        name = name[8:]
    m = PREFIX_RX.match(name)
    if m:
        return m.group(1) or m.group(2) or m.group(3) or 'rec'
    if ADDR_RX.search(name):
        return 'addr'
    if off is not None:
        base, _, sfx = name.rpartition('_')
        if base and sfx and re.fullmatch(r'[0-9A-F]+', sfx) and int(sfx, 16) == off:
            return 'offset'
    return ''


# Placeholder forms the class list above does not cover (readability_gate.py and end_state_audit.py count them; placeholder_class
# keeps its meaning for gen_native.py):
#   glued    <word><HEX OFFSET>: an offset glued on without an underscore (command00, activeFC0, volume30, second114): a lower-case or
#            camelCase word ending in a lower-case letter, then 2 to 4 upper-case hex digits with at least one digit that are no width
#            tag (8, 16, 32, 64, 128, 256)
#   sized    a model type or global named after its size or a serial number (HeapRecord12864, queue_record_6, thread_record_9_t)
GLUED_RX = re.compile(r'^([a-z][a-z]*(?:[A-Z][a-z]+)*[a-z])([0-9A-F]{2,4})$')
WIDTH_TAGS = {'8', '16', '32', '64', '128', '256'}
# real names of that shape: a register, a library function, a numbered series of the original data
GLUED_REAL = {
    'fcr31': 'the MIPS FPU control/status register 31 (the CPU interpreters of the tests)',
    'log10': 'the C library function',
    'car10': 'unlock_cars_t: the unlock flag of car 10 (car1, car7 .. car13 are the cars the unlock table holds)',
    'car11': 'unlock_cars_t: car 11', 'car12': 'unlock_cars_t: car 12', 'car13': 'unlock_cars_t: car 13',
    'rush2049': 'the name of the game (the resource manifest header "# rush2049-resources")',
    'inpSetMidiCtrl14': 'the MusyX input-layer function that stores a 14-bit controller value',
    'fe10': 'the name of the front-end lane whose files are game/frontend/fe10_*.c',
    'crash10': 'the name of the crash lane (dumps/crash10, the crash10 hand ports)',
    'load10': 'the name of the race-load lane (dumps/load10)',
    'harvest10': 'the name of the case-harvest lane (the -S feed of the oracles)',
    'res000': 'resource 000, the English string table (000_strings_english.bin)',
}
SIZED_RX = re.compile(r'^(?:HeapRecord\d+|[a-z]+_record_\d+)(?:_t)?$')


def glued_suffix(name):
    """True for a name with an offset glued on (see above)"""
    if name in GLUED_REAL:
        return False
    m = GLUED_RX.match(name)
    return bool(m) and bool(re.search(r'\d', m.group(2))) and m.group(2) not in WIDTH_TAGS


def extra_placeholder(name):
    """'glued' / 'sized' / '' for an identifier"""
    if SIZED_RX.match(name):
        return 'sized'
    if glued_suffix(name):
        return 'glued'
    return ''
