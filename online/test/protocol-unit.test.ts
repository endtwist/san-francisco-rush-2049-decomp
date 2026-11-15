import { describe, expect, it } from 'vitest';
import {
  BUTTON_MASK,
  CanonLog,
  ClockSync,
  EV_AI_TAKEOVER,
  EV_HOST_CHANGE,
  EV_HUMAN_RETURN,
  HostTimeline,
  MSG_CANON,
  MSG_HASH,
  MSG_HELLO,
  MSG_INPUT,
  MSG_PING,
  MSG_PONG,
  MSG_VERDICT,
  NetSession,
  PROTOCOL_VERSION,
  Predictor,
  STICK_LIMIT,
  WireError,
  buildMigrationOrder,
  canonSize,
  decode,
  encode,
  fnv1a64,
  isValidInput,
  nextHostCandidate,
  nextSeatAfter,
  outranks,
  packInput,
  tallyVotes,
  unpackInput,
  type CanonTick,
  type MatchInfo,
  type Msg,
  type SeatKind,
} from '../lib/protocol/index.js';

const H = (n: number): SeatKind[] => Array.from({ length: n }, () => 'human');

describe('inputs', () => {
  it('packs and unpacks buttons and signed stick values', () => {
    for (const [b, x, y] of [
      [0, 0, 0],
      [BUTTON_MASK, -80, 80],
      [0x12345, 5, -5],
      [1, -128, 127],
    ]) {
      expect(unpackInput(packInput(b, x, y))).toEqual({ buttons: b, x, y });
    }
  });
  it('rejects unknown button bits and impossible sticks', () => {
    expect(isValidInput(packInput(BUTTON_MASK, STICK_LIMIT, -STICK_LIMIT))).toBe(true);
    expect(isValidInput(packInput(1 << 19, 0, 0))).toBe(false);
    expect(isValidInput(packInput(0, STICK_LIMIT + 1, 0))).toBe(false);
    expect(isValidInput(-1)).toBe(false);
    expect(isValidInput(1.5)).toBe(false);
  });
});

describe('wire format', () => {
  const tick = (t: number, n: number): CanonTick => ({
    tick: t,
    inputs: Array.from({ length: n }, (_, s) => packInput(s * 3 + t, s - 8, 8 - s)),
    substituted: 0b101,
    events: [],
  });
  const msgs: Msg[] = [
    {
      t: MSG_INPUT,
      seat: 3,
      epoch: 2,
      next: 100,
      first: 101,
      inputs: [packInput(7, 1, -1), packInput(0, 0, 0)],
    },
    {
      t: MSG_CANON,
      epoch: 1,
      base: 7,
      seatCount: 16,
      ticks: [
        tick(10, 16),
        {
          ...tick(11, 16),
          events: [
            { type: EV_AI_TAKEOVER, seat: 4 },
            { type: EV_HOST_CHANGE, seat: 1 },
          ],
        },
      ],
    },
    { t: MSG_HELLO, seat: 15, epoch: 65535, next: 0 },
    { t: MSG_HASH, seat: 2, tick: 900, hash: 0xdeadbeef01234567n },
    {
      t: MSG_VERDICT,
      epoch: 3,
      tick: 30,
      votes: [
        { seat: 0, hash: 1n },
        { seat: 5, hash: (1n << 64n) - 1n },
      ],
    },
    { t: MSG_PING, seq: 9, t0: 1234.5 },
    { t: MSG_PONG, seq: 9, t0: -1.25, hostClock: 1e12 + 0.5 },
  ];
  it('round-trips every message type', () => {
    for (const m of msgs) {
      const b = encode(m);
      expect(b[0]).toBe(PROTOCOL_VERSION);
      expect(decode(b)).toEqual(m);
    }
  });
  it('rejects other versions, truncation, trailing bytes and bad seats', () => {
    const b = encode(msgs[0]);
    const v = b.slice();
    v[0] = 99;
    expect(() => decode(v)).toThrow(WireError);
    expect(() => decode(b.slice(0, b.length - 1))).toThrow(WireError);
    expect(() => decode(new Uint8Array([...b, 0]))).toThrow(WireError);
    const s = b.slice();
    s[2] = 16;
    expect(() => decode(s)).toThrow(WireError);
    expect(() => decode(new Uint8Array([PROTOCOL_VERSION, 200]))).toThrow(WireError);
  });
  it('fits 12 ticks of 16 seats in one datagram', () => {
    const m: Msg = {
      t: MSG_CANON,
      epoch: 0,
      base: 0,
      seatCount: 16,
      ticks: Array.from({ length: 12 }, (_, i) => tick(i, 16)),
    };
    expect(encode(m).length).toBe(canonSize(16, 12));
    expect(canonSize(16, 12)).toBeLessThan(1150);
  });
});

describe('FNV-1a 64', () => {
  it('matches the reference vectors', () => {
    expect(fnv1a64(new Uint8Array())).toBe(0xcbf29ce484222325n);
    expect(fnv1a64(new TextEncoder().encode('a'))).toBe(0xaf63dc4c8601ec8cn);
    expect(fnv1a64(new TextEncoder().encode('foobar'))).toBe(0x85944171f73967e8n);
  });
});

describe('host timeline', () => {
  const mk = (kinds: SeatKind[] = H(3), maxLateTicks = 3) => {
    const log = new CanonLog(kinds.length, kinds);
    return { log, host: new HostTimeline(log, 0, { inputDelay: 2, maxLateTicks }) };
  };

  it('finalises a tick as soon as every connected human has sent it', () => {
    const { host } = mk();
    host.submit(0, 0, 10);
    host.submit(1, 0, 11);
    expect(host.advance(0)).toEqual([]);
    host.submit(2, 0, 12);
    const out = host.advance(0);
    expect(out).toHaveLength(1);
    expect(out[0]).toMatchObject({ tick: 0, inputs: [10, 11, 12], substituted: 0 });
  });

  it('repeats the last input at the deadline and records the substitution', () => {
    const { host } = mk();
    for (let s = 0; s < 3; s++) host.submit(s, 0, 50 + s);
    host.advance(0);
    host.submit(0, 1, 60);
    host.submit(1, 1, 61); // seat 2 is late
    expect(host.advance(3)).toEqual([]); // waits until tick 1 + maxLate
    const [t1] = host.advance(4);
    expect(t1).toMatchObject({ tick: 1, inputs: [60, 61, 52], substituted: 0b100 });
    expect(host.submit(2, 1, 70)).toBe('stale');
    // the late input is still the newest pad of seat 2: it is what "repeat last" uses next
    host.submit(0, 2, 80);
    host.submit(1, 2, 81);
    const [t2] = host.advance(5);
    expect(t2).toMatchObject({ tick: 2, inputs: [80, 81, 70], substituted: 0b100 });
  });

  it('does not wait for disconnected seats, and never finalises far beyond the host clock', () => {
    const { host } = mk();
    host.setConnected(2, false);
    for (let t = 0; t < 10; t++) {
      host.submit(0, t, 1);
      host.submit(1, t, 2);
    }
    const out = host.advance(1);
    expect(out.map((r) => r.tick)).toEqual([0, 1, 2, 3]); // up to hostTick + inputDelay
  });

  it('discards invalid inputs and keeps the first copy of a tick', () => {
    const { host } = mk();
    expect(host.submit(0, 0, packInput(1 << 20, 0, 0))).toBe('invalid');
    expect(host.submit(0, 0, 5)).toBe('ok');
    expect(host.submit(0, 0, 6)).toBe('dup');
    expect(host.submit(0, 9999, 6)).toBe('too-early');
    expect(host.stats.invalid[0]).toBe(1);
  });

  it('stamps queued events on the next tick; drones and returns change who is waited for', () => {
    const { host, log } = mk();
    host.queueEvent({ type: EV_AI_TAKEOVER, seat: 2 });
    host.queueEvent({ type: EV_AI_TAKEOVER, seat: 2 }); // dedup
    host.submit(0, 0, 1);
    host.submit(1, 0, 2);
    const [t0] = host.advance(0); // seat 2 is a drone now: not waited for
    expect(t0.events).toEqual([{ type: EV_AI_TAKEOVER, seat: 2 }]);
    expect(t0.inputs[2]).toBe(0);
    expect(log.kindsAfter(0)).toEqual(['human', 'human', 'ai']);
    host.queueEvent({ type: EV_HUMAN_RETURN, seat: 2 });
    host.submit(0, 1, 1);
    host.submit(1, 1, 2);
    expect(host.advance(1)).toEqual([]); // seat 2 is human again from tick 1: wait for it
    host.submit(2, 1, 7);
    expect(host.advance(1)[0].inputs).toEqual([1, 2, 7]);
    expect(host.cancelEvent(EV_AI_TAKEOVER, 2)).toBe(false);
  });

  it('never waits for AI-filled or empty seats', () => {
    const { host } = mk(['human', 'ai', 'empty']);
    host.submit(0, 0, 4);
    expect(host.advance(0)[0].inputs).toEqual([4, 0, 0]);
  });
});

describe('canonical log and prediction', () => {
  it('buffers out-of-order ticks and fills the gap', () => {
    const log = new CanonLog(2, H(2));
    const r = (t: number, a = t): CanonTick => ({ tick: t, inputs: [a, a], substituted: 0, events: [] });
    expect(log.add(r(1), 0).result).toBe('ahead');
    expect(log.add(r(2), 0).result).toBe('ahead');
    const res = log.add(r(0), 0);
    expect(res.result).toBe('new');
    expect(res.filled.map((x) => x.tick)).toEqual([0, 1, 2]);
    expect(log.next).toBe(3);
    expect(log.add(r(1), 0).result).toBe('dup');
    expect(log.add(r(1, 9), 0).result).toBe('stale'); // same epoch cannot rewrite history
    expect(log.add(r(1, 9), 1).result).toBe('conflict'); // a newer host epoch can
    expect(log.get(1)!.inputs).toEqual([9, 9]);
  });

  it('predicts repeat-last and flags the first mispredicted tick', () => {
    const log = new CanonLog(3, H(3));
    const pred = new Predictor(log, 0);
    log.add({ tick: 0, inputs: [1, 2, 3], substituted: 0, events: [] }, 0);
    const local = (t: number) => 100 + t;
    expect(pred.inputsFor(0, local)).toMatchObject({ canonical: true, inputs: [1, 2, 3] });
    expect(pred.inputsFor(1, local)).toMatchObject({ canonical: false, inputs: [101, 2, 3] });
    expect(pred.inputsFor(2, local)).toMatchObject({ canonical: false, inputs: [102, 2, 3] });
    expect(pred.confirm({ tick: 1, inputs: [101, 2, 3], substituted: 0, events: [] })).toBe(false);
    expect(pred.confirm({ tick: 2, inputs: [102, 5, 3], substituted: 0, events: [] })).toBe(true);
    pred.inputsFor(3, local);
    expect(
      pred.confirm({
        tick: 3,
        inputs: [103, 2, 3],
        substituted: 0,
        events: [{ type: EV_AI_TAKEOVER, seat: 2 }],
      }),
    ).toBe(true);
    expect(pred.predictedCount).toBe(0);
  });
});

describe('desync vote', () => {
  it('finds the minority', () => {
    const t = tallyVotes([
      { seat: 0, hash: 1n },
      { seat: 1, hash: 1n },
      { seat: 2, hash: 2n },
      { seat: 3, hash: 1n },
    ]);
    expect(t).toEqual({ majority: 1n, agree: [0, 1, 3], minority: [2], tieBroken: false });
  });
  it('breaks ties toward the earliest seat in the migration order', () => {
    const t = tallyVotes(
      [
        { seat: 4, hash: 7n },
        { seat: 2, hash: 9n },
      ],
      [2, 4],
    );
    expect(t.majority).toBe(9n);
    expect(t.minority).toEqual([4]);
    expect(t.tieBroken).toBe(true);
  });
  it('is unanimous when all agree', () => {
    expect(
      tallyVotes([
        { seat: 0, hash: 5n },
        { seat: 1, hash: 5n },
      ]).minority,
    ).toEqual([]);
  });
});

describe('host migration order', () => {
  it('starts at the host and lists human seats in cyclic seat order', () => {
    expect(buildMigrationOrder(['ai', 'human', 'human', 'empty', 'human'], 2)).toEqual([2, 4, 1]);
    expect(nextSeatAfter([1, 2, 5, 7], 5)).toBe(7);
    expect(nextSeatAfter([1, 2, 5, 7], 7)).toBe(1);
    expect(nextSeatAfter([3], 3)).toBe(null);
  });
  it('picks the next human seat after the current host, skipping failed and non-human seats', () => {
    const order = [0, 1, 2, 3];
    const kinds: SeatKind[] = ['human', 'ai', 'human', 'human'];
    expect(nextHostCandidate(order, 0, kinds, new Set([0]))).toBe(2);
    expect(nextHostCandidate(order, 2, kinds, new Set([0, 2]))).toBe(3);
    expect(nextHostCandidate(order, 3, kinds, new Set([0, 2, 3]))).toBe(null);
    expect(outranks(order, 1, 3)).toBe(true);
  });
});

describe('clock sync', () => {
  it('uses the lowest-RTT sample', () => {
    const c = new ClockSync();
    c.addSample(0, 1000, 100); // rtt 100 -> offset 1000 + 50 - 100 = 950
    c.addSample(200, 1250, 220); // rtt 20 -> offset 1250 + 10 - 220 = 1040
    expect(c.offset).toBe(1040);
    expect(c.rtt).toBe(20);
    c.rebase();
    expect(c.offset).toBe(1040);
    c.freeze(5);
    expect(c.offset).toBe(5);
  });
});

describe('session (two peers, perfect link)', () => {
  const match: MatchInfo = {
    matchId: 'm',
    seatCount: 3,
    seatKinds: ['human', 'human', 'ai'],
    hostSeat: 0,
    migrationOrder: [0, 1],
    aiTakeover: true,
    startMs: 100,
  };
  const pair = (config = {}) => {
    const a = new NetSession({ match, seat: 0, now: 0, config });
    const b = new NetSession({ match, seat: 1, now: 0, config });
    const net = { up: true };
    const pump = (now: number) => {
      for (const s of [a, b]) {
        s.setLocalInput(packInput(s.seat + 1, 0, 0), now);
        s.takeRollback();
        for (let t = s.predictor.simTick + 1; t <= s.targetTick(now); t++) s.inputsFor(t);
        for (const o of s.update(now)) if (net.up) (o.to === 0 ? a : b).receive(s.seat, o.bytes, now + 1);
      }
    };
    return { a, b, net, pump };
  };

  it('host and peer agree, and the peer gets its car back after an AI takeover', () => {
    // A long host timeout keeps the peer from claiming the host role during the outage.
    const { a, b, net, pump } = pair({ hostTimeoutMs: 10_000 });
    let now = 0;
    for (; now < 1000; now += 5) pump(now);
    expect(a.log.last).toBeGreaterThan(40);
    expect(b.log.digest(b.log.last)).toBe(a.log.digest(b.log.last));
    expect(a.log.get(10)!.inputs).toEqual([packInput(1, 0, 0), packInput(2, 0, 0), 0]);

    net.up = false; // seat 1 vanishes for longer than dropTimeoutMs (2 s)
    for (; now < 3500; now += 5) pump(now);
    net.up = true;
    for (; now < 4500; now += 5) pump(now);
    const ev = a.log.allEvents();
    expect(ev.find((e) => e.type === EV_AI_TAKEOVER && e.seat === 1)).toBeTruthy();
    expect(ev.find((e) => e.type === EV_HUMAN_RETURN && e.seat === 1)).toBeTruthy();
    expect(b.log.digest(b.log.last)).toBe(a.log.digest(b.log.last));
    expect(b.hostSeat).toBe(0);
    expect(a.role).toBe('host');
  });

  it('a 2-player split resolves to the higher host epoch when the link returns', () => {
    const { a, b, net, pump } = pair();
    let now = 0;
    for (; now < 1000; now += 5) pump(now);
    net.up = false; // both sides go on alone: b claims the host role (epoch 1), a keeps epoch 0
    for (; now < 4000; now += 5) pump(now);
    expect(b.role).toBe('host');
    expect(b.epoch).toBe(1);
    net.up = true;
    for (; now < 5000; now += 5) pump(now);
    expect(a.role).toBe('peer');
    expect(a.hostSeat).toBe(1);
    expect(a.log.digest(b.log.last)).toBe(b.log.digest(b.log.last));
    const ev = b.log.allEvents();
    expect(ev.find((e) => e.type === EV_HOST_CHANGE && e.seat === 1)).toBeTruthy();
    expect(ev.find((e) => e.type === EV_HUMAN_RETURN && e.seat === 0)).toBeTruthy();
  });

  it('counts and drops garbage packets', () => {
    const a = new NetSession({ match, seat: 0, now: 0 });
    a.receive(1, new Uint8Array([1, 2, 3]), 0);
    a.receive(0, encode({ t: MSG_PING, seq: 1, t0: 0 }), 0); // from itself
    expect(a.stats.badPackets).toBe(2);
  });
});
