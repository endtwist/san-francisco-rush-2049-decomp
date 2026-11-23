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
