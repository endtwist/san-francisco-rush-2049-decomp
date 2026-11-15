/**
 * Protocol simulation: 16 peers over a simulated network (pair latency 30-200 ms, jitter, 2-5 % loss) with a
 * host drop mid-race, a peer drop with AI takeover (and its reconnect), and a forced desync. Every surviving
 * peer must hold the identical canonical input timeline, and its fake game state must equal an independent
 * replay of that timeline.
 */
import { describe, expect, it } from 'vitest';
import { EV_AI_TAKEOVER, EV_HOST_CHANGE, EV_HUMAN_RETURN, EV_PARK, hex64 } from '../lib/protocol/index.js';
import { replay } from './sim/fake-game.js';
import { MatchSim } from './sim/match-sim.js';

const TICKS = 1500; // 25 s of racing

function agreeOnTimeline(sim: MatchSim) {
  const live = sim.livePeers();
  const common = Math.min(...live.map((p) => p.session.log.last));
  const digests = new Set(live.map((p) => hex64(p.session.log.digest(common))));
  return { live, common, digests };
}

describe('16-peer match over a lossy network', () => {
  it.each([2049, 1, 77, 31337, 424242])(
    'seed %i: one canonical timeline through host drop, AI takeover, reconnect and a forced desync',
    (seed) => {
      const sim = new MatchSim({ seats: 16, seed });
      const HOST_DROP = 400,
        PEER_DROP = 700,
        DESYNC = 900,
        PEER_BACK = 1100;

      sim.at(sim.tickTime(HOST_DROP), () => sim.kill(0)); // the host's tab closes
      sim.at(sim.tickTime(PEER_DROP), () => sim.partition(7, true)); // seat 7 loses its connection
      sim.at(sim.tickTime(DESYNC), () => {
        sim.peers[5].game.corruptAt = DESYNC;
      });
      sim.at(sim.tickTime(PEER_BACK), () => sim.partition(7, false)); // seat 7 comes back
      sim.run(sim.tickTime(TICKS) + 600);

      const { live, common, digests } = agreeOnTimeline(sim);
      expect(live.length).toBe(15);
      expect(common).toBeGreaterThan(TICKS - 60);
      expect(digests.size).toBe(1); // every peer holds the same canonical timeline

      // Each peer's (fake) game state at a late confirmed hash tick equals a replay of the agreed log.
      const checkTick = Math.floor((common - 30) / 30) * 30;
      const want = replay(live[0].session.log, checkTick);
      for (const p of live) expect(hex64(p.game.hashAfter(checkTick)), `seat ${p.seat}`).toBe(hex64(want));

      // Host migration: seat 1 (next in the fixed order) took over, and seat 0's car went to a drone.
      const events = live[0].session.log.allEvents();
      const ev = (type: number, seat: number) => events.find((e) => e.type === type && e.seat === seat);
      expect(ev(EV_HOST_CHANGE, 1)).toBeTruthy();
      expect(ev(EV_AI_TAKEOVER, 0)).toBeTruthy();
      for (const p of live) expect(p.session.hostSeat).toBe(1);
      expect(sim.peers[1].session.role).toBe('host');

      // Peer drop: seat 7 became a drone ~dropTimeout after it vanished, and a human again once back.
      const take7 = ev(EV_AI_TAKEOVER, 7)!;
      const back7 = ev(EV_HUMAN_RETURN, 7)!;
      expect(take7.tick).toBeGreaterThan(PEER_DROP);
      expect(take7.tick).toBeLessThan(PEER_DROP + 300);
      expect(back7.tick).toBeGreaterThan(PEER_BACK);
      expect(events.some((e) => e.type === EV_PARK)).toBe(false); // race mode: no parking

      // Forced desync: only seat 5 was ever found in the minority, it re-synced, and hashes agree since.
      const flagged = new Set<number>();
      for (const p of live)
        for (const n of p.notices) if (n.type === 'desync') n.minority.forEach((s) => flagged.add(s));
      expect([...flagged]).toEqual([5]);
      expect(sim.peers[5].game.resyncs).toBeGreaterThanOrEqual(1);
      const lastVerdicts = sim.peers[2].notices.filter((n) => n.type === 'verdict').slice(-5);
      expect(lastVerdicts.length).toBe(5);
      for (const v of lastVerdicts) if (v.type === 'verdict') expect(v.tally.minority).toEqual([]);

      // Every human keeps driving: even the slowest links' inputs reach the timeline (late ones as
      // "repeat last received"), so no seat's pad is frozen.
      for (const p of live) {
        const seen = new Set<number>();
        for (let t = 0; t <= common; t++) seen.add(live[0].session.log.get(t)!.inputs[p.seat]);
        expect(seen.size, `distinct inputs of seat ${p.seat}`).toBeGreaterThan(30);
      }

      // Sanity on the netcode itself.
      const hostStats = sim.peers[1].session.hostStats!;
      expect(hostStats.finalized).toBeGreaterThan(500);
      expect(sim.net.stats.maxPacket).toBeLessThanOrEqual(1200);
      // the network really dropped packets (2-5 % random loss per link, not only the partitioned peers)
      expect(sim.net.stats.lost / sim.net.stats.sent).toBeGreaterThan(0.02);
      const maxDepth = Math.max(...live.map((p) => p.session.stats.maxRollbackDepth));
      expect(maxDepth).toBeGreaterThan(0);
    },
  );

  it('battle mode parks a dropped car instead of handing it to a drone', () => {
    const sim = new MatchSim({ seats: 6, seed: 7, aiTakeover: false });
    sim.at(sim.tickTime(300), () => sim.kill(3));
    sim.run(sim.tickTime(700));
    const { live, digests } = agreeOnTimeline(sim);
    expect(live.length).toBe(5);
    expect(digests.size).toBe(1);
    const events = live[0].session.log.allEvents();
    expect(events.some((e) => e.type === EV_PARK && e.seat === 3)).toBe(true);
    expect(events.some((e) => e.type === EV_AI_TAKEOVER)).toBe(false);
  });

  it('keeps AI-filled and empty seats neutral and never waits for them', () => {
    const kinds = ['human', 'ai', 'human', 'empty', 'ai', 'human'] as const;
    const sim = new MatchSim({ seats: 6, seed: 11, seatKinds: [...kinds] });
    sim.run(sim.tickTime(400));
    const { live, digests, common } = agreeOnTimeline(sim);
    expect(live.length).toBe(3);
    expect(digests.size).toBe(1);
    for (let t = 0; t <= common; t++) {
      const r = live[0].session.log.get(t)!;
      expect(r.inputs[1]).toBe(0);
      expect(r.inputs[3]).toBe(0);
      expect(r.inputs[4]).toBe(0);
    }
  });

  it('is deterministic for a given seed', () => {
    const run = () => {
      const sim = new MatchSim({ seats: 8, seed: 99 });
      sim.at(sim.tickTime(200), () => sim.kill(0));
      sim.run(sim.tickTime(500));
      const { digests, common } = agreeOnTimeline(sim);
      return [...digests][0] + '@' + common;
    };
    expect(run()).toBe(run());
  });
});
