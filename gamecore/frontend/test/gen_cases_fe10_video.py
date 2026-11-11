# gen_cases_fe10_video.py — cases of gamecore/frontend/fe10_video.c (the VIDEO screen's blit draw
# 0x8010F218 and its static 0x8010EA08); exec'd by gen_cases_fe10.py with its globals (case, d, out).
#
# Base states: emulator captures of the VIDEO screen (state 0x1000), made with controller input only
# from power-on (tools/gate/emu m64sf, program dumps/fedraw/emu_video.prog: START, START, D-down x4,
# A): dumps/fedraw/emu_video_0.bin.gz (first poll in 0x1000) and emu_video_232.bin.gz (232 frames
# later). The gfx pointer 0x80149438 is 0 between frames in the captures: every case points it at a
# zero page (0x807F0000) so the display-list words are compared.
V0 = '${DUMPS}/fedraw/emu_video_0.bin.gz'
V232 = '${DUMPS}/fedraw/emu_video_232.bin.gz'
DLP, ADJ, STATE = 0x80149438, 0x8011AC94, 0x801174B4
ON = 0x8011AD40          # s8 per player shown
SEL, VAL0, VAL1, NAMEX, TITLE = 0x8011AD44, 0x8011AD4C, 0x8011AD50, 0x8011AD7C, 0x8011AD6C
BOX0, BOX1, ARROW, H0, H1 = 0x8011AD54, 0x8011AD58, 0x8011AD5C, 0x8011AD60, 0x8011AD64
REC = lambda k: 0x8011A994 + 64 * k + 8     # f32 x of player k's adjust record
DLPK = [(DLP, 4, 0x807F0000)]


def vc(fn, dump, pokes=None, stubs=None, note='', args=None):
    case(fn, 'fx:track', args=args, pokes=DLPK + (pokes or []), stubs=stubs, note=note)
    out[-1] = out[-1].replace(d('fx:track'), dump, 1)


def f(x):
    import struct
    return struct.unpack('>I', struct.pack('>f', x))[0]


# ---- 0x8010F218 ----------------------------------------------------------------------------------
for dump in (V0, V232):
    vc('video', dump, args=[0x80123456], note='as captured (adjust view 0x8011AC94 = 1)')
    vc('video', dump, args=[0x80123456], pokes=[(ADJ, 4, 0)], note='list view')
for adj in (2, -1, 0x101):
    vc('video', V0, args=[0], pokes=[(ADJ, 4, adj)], note='0x8011AC94 = %d: list view' % adj)
# the title: game-state bits 0x7C0000 x the flag 0x8011AD6C
for st in (0x40000, 0x80000, 0x400000, 0x800000, 0x1000, 0x7C0000, 0x83FFFF):
    for fl in (0, 1, -1):
        vc('video', V0, args=[0], pokes=[(ADJ, 4, 0), (STATE, 4, st), (TITLE, 1, fl), (0x8015698C, 4, 3)],
           note='state %X title flag %d' % (st, fl))
# players shown / selected / value signs
for on in (0x00000000, 0x01000000, 0x00010000, 0x00000100, 0x00000001, 0x01010101, 0xFF80FF01):
    for sel in (0, 1, 3, 4):
        vc('video', V0, args=[0], pokes=[(ADJ, 4, 0), (ON, 4, on), (SEL, 4, sel)], note='shown %08X selected %d' % (on, sel))
for v0, v1 in ((1, -1), (0, 0), (-5, 7), (0x7FFFFFFF, -0x80000000)):
    vc('video', V0, args=[0], pokes=[(ADJ, 4, 0), (ON, 4, 0x01010101), (VAL0, 4, v0), (VAL1, 4, v1), (NAMEX, 4, 0x1234)],
       note='values %d %d' % (v0, v1))

# ---- 0x8010EA08 ----------------------------------------------------------------------------------
for dump in (V0, V232):
    vc('videoadj', dump, note='as captured')
# the record x against the four thresholds (0x801249D4..E4) and each player
XS = (-1.0, 0.2, 0.3490659, 0.5, 0.6981317, 1.0, 1.5707964, 2.0, 2.443461, 2.6, 2.7925268, 3.1415927, 4.0)
for k in range(4):
    for x in XS:
        vc('videoadj', V0, pokes=[(ON, 4, 0x01010101), (REC(k), 4, f(x))], note='player %d x %s' % (k, x))
for on in (0, 0x01000000, 0x00010000, 0x00000100, 0x00000001):
    vc('videoadj', V0, pokes=[(ON, 4, on)], note='shown %08X' % on)
for v0, v1 in ((1, -1), (0, 0), (-5, 7)):
    vc('videoadj', V0, pokes=[(ON, 4, 0x01010101), (VAL0, 4, v0), (VAL1, 4, v1)], note='values %d %d' % (v0, v1))
# the two box widgets: flag 1 (handle 0 -> created, else kept) / other (handle released when set)
for b0 in (0, 1, 2, -1):
    for h in (0, 0x80345678):
        vc('videoadj', V0, pokes=[(BOX0, 1, b0), (H0, 4, h)], stubs=['800DC720/1', '800B3B4C:5A5A/8'],
           note='box 0 flag %d handle %X' % (b0, h))
        vc('videoadj', V0, pokes=[(BOX1, 1, b0), (H1, 4, h), (ARROW, 1, b0 & 1)], stubs=['800DC720/1', '800B3B4C:5A5A/8'],
           note='box 1 flag %d handle %X' % (b0, h))
for hh in (0xA0, 0x7F, -0x51, 0):
    for arr in (0, 1, -1):
        vc('videoadj', V0, pokes=[(BOX0, 1, 1), (BOX1, 1, 1), (ARROW, 1, arr), (0x80156988, 2, hh)],
           stubs=['800B3B4C:1234/8'], note='both boxes created, arrow %d' % arr)

# ---- designed against the mutation survivors -----------------------------------------------------
# the colour words 0x80118E28 / 2C, 0x80118E20 / 24 and the s16 0x801569B0 are read by the next
# draw call and then rewritten by it: render_helper 0x800B65B4 stubbed (its f12 logged) so the words
# stay visible; the lock's osRecvMesg / osSendMesg stubbed with their arguments logged; the box
# helper's 0x800BE078 stubbed with 6 argument words logged
RS = ['800B65B4/0f', '80007270/3', '800075E0/3']
for dump in (V0, V232):
    vc('video', dump, args=[0], pokes=[(ADJ, 4, 0), (ON, 4, 0x01010101)], stubs=RS, note='list view, render_helper / lock stubbed')
    vc('video', dump, args=[0], pokes=[(ON, 4, 0x01010101)], stubs=RS, note='adjust view, render_helper / lock stubbed')
    vc('videoadj', dump, pokes=[(ON, 4, 0x01010101), (BOX0, 1, 1), (BOX1, 1, 1)], stubs=RS + ['800BE078/6', '800B3B4C:77/8'],
       note='render_helper / lock / box calls stubbed')
for k in range(4):
    for x in (0.5, 1.0, 2.6, 0.3490659, 2.7925268, 1.5707964):
        vc('videoadj', V0, pokes=[(ON, 4, 1 << (24 - 8 * k)), (REC(k), 4, f(x))], stubs=RS + ['800ED66C/0f', '800B74A0/1'],
           note='player %d x %s, colour calls logged' % (k, x))
# the words the function writes poisoned first (their old values equal the new ones in the captures);
# a fifth "player" byte (0x8011AD44's top byte) for the loop bound; negative / misaligned-distinct values
PZ = [(0x80118E20, 4, 0x5A5A5A5A), (0x80118E24, 4, 0x5A5A5A5A), (0x80118E28, 4, 0x5A5A5A5A), (0x80118E2C, 4, 0x5A5A5A5A),
      (0x801569B0, 2, 0x1234), (0x80156988, 2, 0x4321)]
for dump in (V0, V232):
    vc('video', dump, args=[0], pokes=PZ + [(ADJ, 4, 0), (ON, 4, 0x01010101), (SEL, 4, 0x01000002), (VAL0, 4, 0x80000001), (VAL1, 4, 0x00000102)],
       stubs=RS, note='list view, poisoned words, fifth byte')
    vc('video', dump, args=[0], pokes=PZ + [(ON, 4, 0x01010101), (SEL, 4, 0x01000002)], stubs=RS, note='adjust view, poisoned words')
    vc('videoadj', dump, pokes=PZ + [(ON, 4, 0x01010101), (SEL, 4, 0x01000002), (VAL0, 4, 0x80000001), (VAL1, 4, 0x00000102)],
       stubs=RS + ['800ED66C/0f', '800B74A0/1'], note='poisoned words, fifth byte')
    vc('videoadj', dump, pokes=PZ + [(ON, 4, 0x01010101), (BOX0, 1, 1), (BOX1, 1, 1)], stubs=RS + ['800BE078/6', '800B3B4C:77/8'],
       note='poisoned words, boxes')
