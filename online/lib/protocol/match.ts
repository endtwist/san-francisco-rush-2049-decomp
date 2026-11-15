import { TICK_MS, type MatchInfo, type SeatKind } from './types.js';

/** The fields of the lobby server's match request (lib/server/rooms.ts MatchRequest) the protocol uses. */
export interface MatchRequestLike {
  matchId: string;
  seatCount: number;
  seats: { seat: number; kind: SeatKind }[];
  hostSeat: number;
  migrationOrder: number[];
  aiTakeover: boolean;
  startAt: number;
  startTick: number;
}

/**
 * Turn the server's match request into the protocol's MatchInfo. `serverToHostOffsetMs` is the host's
 * estimate of (its clock - server clock) (e.g. from the HTTP Date header or a round trip to /api/health);
 * peers then sync to the host clock over the data channel.
 */
export function matchInfoFromRequest(m: MatchRequestLike, serverToHostOffsetMs = 0): MatchInfo {
  const kinds: SeatKind[] = Array.from({ length: m.seatCount }, () => 'empty');
  for (const s of m.seats) kinds[s.seat] = s.kind;
  return {
    matchId: m.matchId,
    seatCount: m.seatCount,
    seatKinds: kinds,
    hostSeat: m.hostSeat,
    migrationOrder: [...m.migrationOrder],
    aiTakeover: m.aiTakeover,
    startMs: m.startAt + serverToHostOffsetMs - m.startTick * TICK_MS,
  };
}
