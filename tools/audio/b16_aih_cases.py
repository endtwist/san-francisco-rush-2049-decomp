"""audio_interrupt_handler 0x800BB140 designed lines (batch 16 lane A, references/audio-musyx.md)"""
I = 'inject=80007270' + ':0' * 200
HUGE = ','.join('w:%X:7FFFF000' % (0x8002E6E0 + 4 * m) for m in range(13))
EVEN = ','.join('w:%X:7FFFF000' % (0x8002E6E0 + 4 * m) for m in range(0, 13, 2))
def car(k, v): return 'b:%X:%X' % (0x8014A250 + k * 0x808 + 0x7CC, v)
lines = []
def L(sess, stub94, patch, why, regs=''):
    st = 'stub=80097798/5:1234,80097694/2:%s,8039156C' % stub94
    p = (' patch=' + patch) if patch else ''
    r = (' regs=' + regs) if regs else ''
    lines.append('entry audio_interrupt_handler ${W2CAP}/%s/audio_interrupt_handler_0.bin.gz ${W2CAP}/%s/audio_interrupt_handler_0.regs%s %s %s%s  # %s' % (sess, sess, r, I, st, p, why))
for s in ('idle', 'menus', 'race'):
    L(s, 'FFFFFFFF', '', 'whole shuffle: resource request / residency check stubbed (logged), every lock answered')
L('idle', 'FFFFFFFF', '', 'a0 != 0: the overlay routine 0x8039156C (stubbed, logged) and return', regs='a0:1')
L('race', 'FFFFFFFF', '', 'a0 != 0 on the race capture', regs='a0:2')
L('idle', 'FFFFFFFF', 'w:801174B4:0', 'flag 8 clear: every car present (+0x7CC == 1)')
L('menus', 'FFFFFFFF', 'w:801174B4:0,' + car(1, 0) + ',' + car(2, 2) + ',' + car(4, 2), 'flag 8 clear: car 1 absent (0), cars 2 / 4 marked 2 (the lock path of absent cars)')
L('race', 'FFFFFFFF', 'w:801174B4:0,' + ','.join(car(k, 2) for k in range(6)), 'flag 8 clear, every car marked 2')
L('race', 'FFFFFFFF', 'w:801174B4:0,' + ','.join(car(k, 2) for k in range(6)) + ',' + HUGE, 'every car marked 2 and no model fits in the free memory: the search loop of 0x800BB584 runs out')
L('idle', 'FFFFFFFF', HUGE, 'no model fits: residency check fails (-1) for all 13, then the random pick among loaded models')
L('menus', '0', HUGE, 'no model fits but the residency check finds each resident (0): first model kept')
L('race', 'FFFFFFFF', EVEN, 'even models do not fit: the search moves to the next odd model')
L('idle', '0', EVEN, 'even models do not fit, residency check 0')
L('idle', 'FFFFFFFF', 'w:8011735C:00000002', 'other random seed: slot collisions retried')
L('idle', 'FFFFFFFF', 'w:8011735C:00000001,' + EVEN, 'seed 1 with even models too big')
L('idle', 'FFFFFFFF', 'w:801174B4:0,' + car(0, 0) + ',' + car(3, 2) + ',' + EVEN, 'car 0 absent, car 3 marked 2, even models too big')
L('idle', 'FFFFFFFF', HUGE + ',h:8014A108:FFFF', 'no model fits and the loaded-model count 0x8014A108 below the requests (-1): the random pick loop over the cars runs')
L('race', 'FFFFFFFF', HUGE + ',h:8014A108:FFFF,w:8011735C:00000003', 'same on the race capture, seed 3')
# kill-directed: the lock's free-memory sum is 0x360A60 on the three captures, so a model size of 0x360860 (+ 512) is exactly
# the free memory: available == needed separates < from <= (first check) and >= from > (second search loop)
EXACT = ','.join('w:%X:360860' % (0x8002E6E0 + 4 * m) for m in range(13))
EXACT_BUT1 = ','.join('w:%X:%s' % (0x8002E6E0 + 4 * m, '7FFFF000' if m == 1 else '360860') for m in range(13))
L('idle', 'FFFFFFFF', EXACT, 'every model needs exactly the free memory: the first check (available < needed) is false, load at once')
L('menus', '0', EXACT_BUT1, 'the first drawn model (1) does not fit, the others need exactly the free memory: the second search loop loads model 2 (available >= needed)')
L('race', 'FFFFFFFF', 'w:801174B4:0,' + car(0, 0) + ',' + ','.join(car(k, 2) for k in range(1, 6)) + ',' + HUGE + ',b:80153E89:85,b:80153E8A:77,b:80153E8B:66,b:80153E8C:55,w:8013FEF4:11223344,b:80276E54:1,b:80308D54:1,b:804DECD4:1', 'car 0 absent keeps its model byte 0x85, cars 1..5 marked 2, every heap block in use (free 0 < 0x200): they take car 0 entry and 0x800BB02C matches the byte 0x85 (passed on as u8)')
print('\n'.join(lines))
