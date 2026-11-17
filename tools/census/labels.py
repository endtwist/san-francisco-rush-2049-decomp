"""Content labels for the 183 ROM resources + the static load sites that compute each id.
Every label is backed by the decoded content (object/section names, string tables) and the
load-site expression; see references/rom-and-resources.md."""

LANG = ['english', 'spanish', 'italian', 'german', 'dutch', 'french']   # by string-table content
FONTS = ['monaco9', 'quiver16', 'quiver12', 'quiver7', 'quiver20', 'hud_p16', 'hud_p12', 'hud_p7',
         'hud_p20', 'hud_p24', 'aero_plain12', 'aero_plain10', 'aero_plain7', 'aero_plain16', 'geneva10', 'aero_plain7b']
CARS = ['FORMULA_1', '8-BALL', 'ROCKET_ZX', 'MAGNUM', 'SUPER_GT', 'BRUISER', 'LOCUST_LX', 'GX-2',
        'MINI_XS', 'VENOM', 'CRUSHER', 'EURO_LX', 'PANTHER']
LEVELS = ['TRACK1', 'TRACK2', 'TRACK3', 'TRACK4', 'TRACK5', 'TRACK6', 'DM1', 'DM2', 'DM3', 'DM4', 'DM5',
          'DM6', 'DM7', 'DM8', 'STUNT1', 'STUNT2', 'STUNT3', 'STUNT4', 'OBSTACLE1']

FIXED = {
    6: ('audio', 'musyx_bank_a', 'MusyX sound data (LZSS)', 'loaded once by audio init 0x800A5BB8 caller'),
    7: ('audio', 'musyx_bank_b', 'MusyX sound data (LZSS)', ''),
    8: ('audio', 'musyx_bank_c', 'MusyX sound data (LZSS)', ''),
    9: ('audio', 'musyx_samples', 'raw sample data, random-access PI DMA by the audio engine', 'method 0: never decoded, fetched in pieces'),
    54: ('frontend', 'fe_menu_art', 'OBJS (buttons, backgrounds, cursor)', ''),
    55: ('frontend', 'empty_objs_stub', 'OBJS container with zero objects (0x58 bytes)', 'loaded by 0x800CAD00 (id 0x37)'),
    56: ('frontend', 'fe_garage', 'OBJS (car-select parts: ENGINE/FRAME/TIRE/TRANS, turntable, SHEEN0-10)', ''),
    57: ('frontend', 'fe_trophies', 'OBJS (gold/silver/bronze trophy models, RUSH2049G/S)', ''),
    58: ('frontend', 'fe_options_widgets', 'OBJS (sliders, arrows, bars, CONTROLS_LG/SM)', ''),
    59: ('frontend', 'fe_screen_frames', 'OBJS (title bars, frames, BACKWARDON/MIRRORON/SKULLON icons)', ''),
    60: ('frontend', 'fe_track_icons', 'OBJS (TRK_* track-select icons)', ''),
    61: ('race', 'fx_explosions', 'OBJS (NEXPLOSION 1-30, SMOKE, FIRE)', ''),
    62: ('race', 'race_fx_hud', 'OBJS (coin glow, GEOMEXPSPHERE, arrows, countdown)', ''),
    63: ('battle', 'battle_hud', 'OBJS (BCOIN_*, HEALTHBAR, AMMOCOUNT)', ''),
    64: ('race', 'hud_gauges_lg', 'OBJS (TACHOMETER_LG, RADAR_LG, MAP_LG, ODOMETER...)', ''),
    65: ('race', 'hud_player_logo', 'OBJS (PLR_LOGO)', ''),
    66: ('race', 'hud_gauges_md', 'OBJS (MAP_MD, RADAR_MD, TACHOMETER_MD/SM) - split screen', ''),
    67: ('stunt', 'stunt_icons', 'OBJS (STNT_* trick icons)', ''),
    68: ('race', 'coins', 'OBJS (GOLDCOIN, SILVERCOIN)', ''),
    69: ('race', 'results_screen', 'OBJS textures only (LAPBG, NAMEBG, RECNUMBS, SCORETITLE, ALPHABG)', 'CUT: no code requests id 0x45'),
    76: ('battle', 'battle_weapons', 'OBJS (WEP_*, WEPICON_*, WFX_*, WPR_*)', ''),
    77: ('race', 'wings_flames', 'OBJS (WINGSWING1-3, WINGSFLAME1-3, flame colours)', ''),
    78: ('race', 'flags_triggers_full', 'OBJS (F1FLAG 28-47 start flag animation, F2FLAG, TRIGGERON/OFF)', '8 MB variant (see 79)'),
    79: ('race', 'flags_triggers_lite', 'OBJS (F2FLAG, TRIGGERON/OFF only)', '4 MB (no Expansion Pak) variant of 78'),
    80: ('race', 'wheels_rims_full', 'OBJS (WHEELWHEEL1_LOD + RIM01-21, RIMB1-3)', '8 MB variant (see 81)'),
    81: ('race', 'wheels_rims_lite', 'OBJS (WHEELWHEEL1_LOD + RIM14, RIMB1)', '4 MB variant of 80'),
}

def label_for(i):
    if i in (37, 53): return dict(group='font', name=('font_' if i == 37 else 'fontmetrics_') + FONTS[15], format='font 15: near-copy of font 12 (atlas 93 bytes differ, metrics identical)',
                                  note='CUT: no font-setter call passes font 15')
    if 0 <= i <= 5: return dict(group='text', name='strings_' + LANG[i], format='deflate string table (655 strings)')
    if i in FIXED:
        g, n, f, note = FIXED[i]; return dict(group=g, name=n, format=f, note=note)
    if 10 <= i <= 21: return dict(group='audio', name='song%02d' % (i - 10), format='MusyX song (LZSS)', note='0x800979A0: id = song + 10')
    if 22 <= i <= 37: return dict(group='font', name='font_' + FONTS[i - 22], format='OBJS font atlas (FONT object)')
    if 38 <= i <= 53: return dict(group='font', name='fontmetrics_' + FONTS[i - 38], format='font metrics/glyph table for font id %d' % (i - 16))
    if 70 <= i <= 75: return dict(group='race', name='hud_text_' + LANG[i - 70], format='OBJS textures (1STPLACE..8th, ENDPLACE, GAMEOVER, BONUSTIME, GEAR, WRONGWAY) localized',
                                  note='CUT: no code requests ids 0x46-0x4B')
    if 82 <= i <= 87: return dict(group='level', name='props_TRACK%d' % (i - 81), format='OBJS shared prop catalog (coins, cones, gondola/train objects)')
    if 88 <= i <= 100: return dict(group='car', name='car%02d_%s' % (i - 88, CARS[i - 88]), format='OBJS car model (CAR%dFRAME1/HOOD/SHEEN/PALETTE)' % (i - 87))
    if 101 <= i <= 119: return dict(group='level', name='geom_' + LEVELS[i - 101], format='OBJS level geometry + textures')
    if 120 <= i <= 138: return dict(group='level', name='place_' + LEVELS[i - 120], format='placement/instance table (hdr ptr,4,1,hdr+0x20,name[16])')
    if 139 <= i <= 157: return dict(group='level', name='road_' + LEVELS[i - 139], format='road/collision/path file')
    if 158 <= i <= 176: return dict(group='level', name='route_' + LEVELS[i - 158], format='drone/AI route file')
    if 177 <= i <= 182: return dict(group='level', name='route_back_' + LEVELS[i - 177], format='drone/AI route file, BACKWARD option (flag 0x80152570)')
    return dict(group='unknown', name='unknown', format='?')

def _r(lo, hi, site, expr):
    return {i: [dict(site=site, expr=expr)] for i in range(lo, hi + 1)}

STATIC_REFS = {}
def _add(d):
    for k, v in d.items(): STATIC_REFS.setdefault(k, []).extend(v)
_add(_r(0, 5, '0x800A519C', 'id = *(u8*)0x8002E860 (language 0..5)'))
_add({6: [dict(site='0x800A5E2C', expr='id = 6')], 7: [dict(site='0x800A5E80', expr='id = 7')], 8: [dict(site='0x800A5ED4', expr='id = 8')]})
_add(_r(10, 21, '0x800979EC', 'id = song + 10 (sound-thread command 0x800993DC)'))
_add(_r(22, 37, '0x800B42A4', 'id = 0x16 + font'))
_add(_r(38, 53, '0x800B4254', 'id = 0x26 + font'))
_add({54: [dict(site='0x800C9388', expr='id = 0x36 via 0x800C9334')], 58: [dict(site='0x800C9390', expr='id = 0x3A via 0x800C9334')],
      59: [dict(site='0x800C9398', expr='id = 0x3B via 0x800C9334')], 55: [dict(site='0x800CAD00', expr='id = 0x37')],
      56: [dict(site='0x800CA99C', expr='id = 0x38 (flags 0x801174B4 & 0x100)')], 57: [dict(site='0x800CA970', expr='id = 0x39 (flags 0x801174B4 & 0x4000)')],
      60: [dict(site='0x800CAA2C', expr='id = 0x3C (flags 0x801174B4 & 0x80)')],
      61: [dict(site='0x800BBF44', expr='id = 0x3D'), dict(site='ovl_a 0x803A1038', expr='id = 0x3D')],
      62: [dict(site='0x800BBEEC', expr='id = 0x3E'), dict(site='ovl_a 0x803A0FF8', expr='id = 0x3E')],
      63: [dict(site='0x800BC010', expr='id = 0x3F if mode 0x8014A110 == 6 (battle)')],
      64: [dict(site='0x800BBF74', expr='id = 0x40')], 65: [dict(site='0x800BBFE0', expr='id = 0x41')],
      66: [dict(site='0x800BBFA4', expr='id = 0x42 if players 0x80151AD0 >= 2')],
      67: [dict(site='0x800BC03C', expr='id = 0x43 if mode == 4 (stunt)')],
      68: [dict(site='0x800BBE1C', expr='id = 0x44 if 0x80156994')],
      76: [dict(site='0x800BBDE4', expr='id = 0x4C if mode == 6 or 6 <= level < 14')],
      77: [dict(site='0x800BBEBC', expr='id = 0x4D'), dict(site='0x800BBED4', expr='id = 0x4D')],
      78: [dict(site='0x800BBE44', expr='id = 0x4E if level == 0x12'), dict(site='0x800BBE88', expr='id = 0x4E')],
      79: [dict(site='0x800BBEBC', expr='id = 0x4F (else branch of 0x800BBE70)')],
      80: [dict(site='0x800BBF2C', expr='id = 0x50'), dict(site='ovl_a 0x803A1020/0x803A1074', expr='id = 0x50')],
      81: [dict(site='0x800BBF5C', expr='id = 0x51 if track 0x8014978C < 6 ...'), dict(site='ovl_a 0x803A1088', expr='id = 0x51')]})
_add(_r(82, 87, '0x800BBEA8', 'id = 0x52 + track (0x8014978C)'))
_add(_r(88, 100, '0x800BB4F8', 'id = 0x58 + car (race grid loop, 13 cars)'))
_add(_r(88, 100, '0x800BB604', 'id = 0x58 + car (v1)'))
_add({36: [dict(site='ovl_a 0x803A700C/0x803A72B0', expr='font 14 via 0x800B42F0')], 52: [dict(site='ovl_a 0x803A700C/0x803A72B0', expr='font 14 via 0x800B42F0')]})
_add(_r(88, 100, 'ovl_a 0x80390CD4', 'id = 0x58 + car (car select)'))
_add(_r(101, 119, '0x800BB9E4', 'id = 0x65 + level'))
_add(_r(120, 138, '0x800BBA68', 'id = 0x78 + level'))
_add(_r(139, 157, '0x800BBC00', 'id = 0x8B + level'))
_add(_r(158, 176, '0x800BBCE0', 'id = 0x9E + level (flag 0x80152570 == 0)'))
_add(_r(158, 163, 'ovl_a 0x8038D0F0', 'id = 0x9E + s5, 0 <= s5 < 6'))
_add(_r(177, 182, '0x800BBCE0', 'id = 0xB1 + level (flag 0x80152570 != 0)'))
