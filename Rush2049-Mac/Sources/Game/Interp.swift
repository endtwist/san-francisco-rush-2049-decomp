import Foundation
import simd

// MARK: - Render interpolation (docs/061 P4.1) — PRESENTATION ONLY
//
// The ROM sim runs at 60 Hz ticks (race_sim_step); the display may run faster
// (ProMotion 120 Hz) or out of phase with the tick clock. Each car keeps the
// pose of its own last two updates and is drawn blended by how far wall time
// has moved past its newest update:
//
//     T = ticks run + accumulator fraction (Game.tickAccum * 60)
//     f = clamp((T - t1) / (t1 - t0), 0, 1),  pose = blend(pose(t0), pose(t1), f)
//
// so every car is drawn exactly one of ITS update intervals behind the sim:
//   - local player: updated every tick (t1 - t0 = 1) -> f = fraction;
//   - AI cars: race_sim_step updates them round-robin with a doubled dt
//     (docs/064), each one every 2nd tick -> blended over 2 ticks from its own
//     last two updates;
//   - a car that did not move (pre-GO, AI off) has nothing to blend.
// An "update" is detected as a change of the car's mirror pose (pos or M); a
// jump larger than `snap` ft (re-placed car, respawn) is not blended.
// The chase camera follows the blended player pose, so it is interpolated too.
// Nothing here is written back: the mirror and the sim never see these values.

struct PoseSample: Equatable {
    var pos: SIMD3<Float>
    var fwd: SIMD3<Float>
    var left: SIMD3<Float>
    var up: SIMD3<Float>
}

final class PoseInterpolator {
    private struct Track { var prev: PoseSample; var cur: PoseSample; var t0: Double; var t1: Double }
    private var tracks: [Int: Track] = [:]
    var snap: Float = 60          // ft: larger jumps are teleports (re-place / respawn)
    var enabled = ProcessInfo.processInfo.environment["RUSH_INTERP"] != "0"

    func reset() { tracks.removeAll() }

    /// After a sim tick: record car i's mirror pose at tick `tick`.
    func record(_ i: Int, _ s: PoseSample, tick: Double) {
        guard var t = tracks[i] else { tracks[i] = Track(prev: s, cur: s, t0: tick - 1, t1: tick); return }
        if s == t.cur { return }                                  // not updated this tick
        if simd_length(s.pos - t.cur.pos) > snap { tracks[i] = Track(prev: s, cur: s, t0: tick - 1, t1: tick); return }
        t.prev = t.cur; t.t0 = t.t1
        t.cur = s; t.t1 = tick
        tracks[i] = t
    }

    /// Blend factor of car i at render time T (ticks).
    func factor(_ i: Int, at T: Double) -> Float {
        guard let t = tracks[i], t.t1 > t.t0 else { return 1 }
        return Float(max(0, min(1, (T - t.t1) / (t.t1 - t.t0))))
    }

    /// Pose of car i to draw at render time T (ticks); nil = no samples.
    func pose(_ i: Int, at T: Double) -> PoseSample? {
        guard let t = tracks[i] else { return nil }
        if !enabled { return t.cur }
        let f = factor(i, at: T)
        if f >= 1 { return t.cur }
        return PoseInterpolator.blend(t.prev, t.cur, f)
    }

    /// Position lerp + rotation slerp (body axes -> quaternion), re-orthonormalised.
    static func blend(_ a: PoseSample, _ b: PoseSample, _ f: Float) -> PoseSample {
        let (qa, ha) = quat(a), (qb, _) = quat(b)
        let q = simd_slerp(qa, qb, f)
        let m = simd_matrix3x3(q)
        return PoseSample(pos: a.pos + (b.pos - a.pos) * f, fwd: m.columns.2 * ha, left: m.columns.0, up: m.columns.1)
    }

    /// Rotation of the body axes; the ROM frame may be left-handed relative to
    /// left x up (romToApp swaps y/z): `hand` = -1 then, fwd = -(left x up).
    private static func quat(_ s: PoseSample) -> (simd_quatf, Float) {
        let l = simd_normalize(s.left)
        let u = simd_normalize(s.up - simd_dot(s.up, l) * l)
        let f = simd_cross(l, u)
        let hand: Float = simd_dot(f, s.fwd) < 0 ? -1 : 1
        return (simd_quatf(simd_float3x3(columns: (l, u, f))), hand)
    }
}
