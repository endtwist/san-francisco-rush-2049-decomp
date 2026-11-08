import Foundation
import simd

// MARK: - AI Opponent (ROM-decompiled driver, doc 032)
//
// The game's AI driver (0x800E4B58) gives each car:
//   - a ROUTE from the route table @0x8012E5E8 (4 full-lap node lists,
//     s16 E/U/S feet + per-node target speed + flag)
//   - a throttle = integral speed controller (decompiled 1:1 below):
//       want  = nodeTargetSpeed * 1.4667 * difficulty
//       err   = want - |vel|  (halved when positive)
//       intB += err * 0.183;  gas = clamp(intA, 0, 1) -> gasFlag
//   - node advance via wrapped index (wrap = lap)
// This Swift port runs that law on the exported route data
// (ai_routes_track1.json — the ROM's own racing lines).

struct AIRouteNode {
    var e: Float, u: Float, s: Float   // feet
    var speed: Float                      // target speed (raw node byte)
    var flag: Int
}

struct AIRoute {
    var nodes: [AIRouteNode]
    var totalLength: Float

    static func load() -> [AIRoute] {
        var url = Bundle.module.url(forResource: "ai_routes_track1", withExtension: "json")
        if url == nil {
            let dev = URL(fileURLWithPath: "Sources/Resources/ai_routes_track1.json")
            if FileManager.default.fileExists(atPath: dev.path) { url = dev }
        }
        guard let u = url, let data = try? Data(contentsOf: u),
              let arr = try? JSONSerialization.jsonObject(with: data) as? [[String: Any]] else {
            FileHandle.standardError.write(Data("[ai] route data not found\n".utf8))
            return []
        }
        var routes: [AIRoute] = []
        for r in arr {
            var nodes: [AIRouteNode] = []
            if let ns = r["nodes"] as? [[String: Any]] {
                for n in ns {
                    nodes.append(AIRouteNode(
                        e: f32((n["e"] as? NSNumber)?.doubleValue ?? 0),
                        u: f32((n["u"] as? NSNumber)?.doubleValue ?? 0),
                        s: f32((n["s"] as? NSNumber)?.doubleValue ?? 0),
                        speed: f32((n["spd"] as? NSNumber)?.doubleValue ?? 180),
                        flag: (n["flg"] as? NSNumber)?.intValue ?? 2))
                }
            }
            var len: Float = 0
            for i in 0..<max(1, nodes.count - 1) {
                let a = nodes[i], b = nodes[i + 1]
                len += ((a.e-b.e)*(a.e-b.e) + (a.u-b.u)*(a.u-b.u) + (a.s-b.s)*(a.s-b.s)).squareRoot()
            }
            routes.append(AIRoute(nodes: nodes, totalLength: len))
        }
        FileHandle.standardError.write(Data("[ai] loaded \(routes.count) routes\n".utf8))
        return routes
    }
}

class AICar {
    var route: AIRoute
    var routeIdx: Int
    var nodeIdx: Int = 0          // ai_state +0x24
    var progress: Float = 0        // interp param within node pair
    var distance: Float = 0       // accumulated (for position ranking)
    var laps: Int = 0

    // world state (same frame as CarPhysics: x=E, y=S, z=U)
    var pos = SIMD3<Float>(0, 0, 0)
    var heading: Float = 0         // yaw about U
    var speed: Float = 0          // ft/s along route
    var lateral: Float = 0        // lane offset (ft), perpendicular to route

    // ROM throttle controller state (ai_driver.c)
    var intA: Float = 0
    var intB: Float = 0
    let difficulty: Float         // 0x801161D4 table {0.8, 1.0, 1.25, 1.5}

    let speedScale: Float = 1.05      // 0x80124468
    let nodeSpeedScale: Float = 1.4667 // 0x80124454
    let intGain: Float = 0.183        // 0x8012446C

    init(route: AIRoute, routeIdx: Int, difficulty: Float) {
        self.route = route
        self.routeIdx = routeIdx
        self.difficulty = difficulty
    }

    func node(at i: Int) -> AIRouteNode {
        route.nodes[i % route.nodes.count]
    }

    /// ai_throttle_control (0x800E5074..0x800E52C4), decompiled 1:1.
    /// gasFlag = intB (0x80153F68[ai]) clamped to [0,1]; intA (0x80153F48)
    /// is the overshoot/brake side-accumulator.
    func throttleControl(targetSpeed: Float) -> Float {
        let want = targetSpeed * nodeSpeedScale * difficulty * speedScale
        var err = want - speed
        if err > 0 { err *= 0.5 }
        intB += err * intGain
        if intB < -0.75 {
            intA -= (intB + 0.75) / 4.0
        } else {
            intA = 0
        }
        if intB < 0 { intB = 0 }
        if intB > 1 { intB = 1 }
        if intA > 1 { intA = 1 }
        return intB
    }

    /// One physics tick (dt = 1/30, the ROM's dt)
    func step(dt: Float) {
        guard route.nodes.count > 1 else { return }

        // current + next node (wrapped = lap), target speed from node byte
        let cur = node(at: nodeIdx)
        let nxt = node(at: nodeIdx + 1)
        let segLen = max(0.5, simd_distance(
            SIMD3(cur.e, cur.s, cur.u), SIMD3(nxt.e, nxt.s, nxt.u)))

        // throttle -> speed (engine stand-in calibrated to the RDRAM-observed
        // AI world speeds: ~234 ft/s per 0.5 s trajectory steps; terminal
        // velocity at gas=1 ≈ 267 ft/s, matching want ≈ 264)
        let gas = throttleControl(targetSpeed: cur.speed)
        speed += (gas * 40.0 - 0.15 * speed) * dt
        if speed < 0 { speed = 0 }

        // advance along the route
        let d = speed * dt
        progress += d / segLen
        distance += d
        while progress >= 1 {
            progress -= 1
            nodeIdx += 1
            if nodeIdx >= route.nodes.count {
                nodeIdx = 0
                laps += 1
            }
        }

        // interpolate waypoint (the ROM lerps node[i] -> node[wrapped])
        let a = node(at: nodeIdx)
        let b = node(at: nodeIdx + 1)
        let t = progress
        pos = SIMD3(
            a.e + (b.e - a.e) * t,
            a.s + (b.s - a.s) * t,
            a.u + (b.u - a.u) * t)
        // heading: direction of travel in the E/S plane (phi),
        // world x=E, y=S, z=U
        let dx = b.e - a.e, dy = b.s - a.s
        heading = atan2(dy, dx)
        // lane offset: shift perpendicular to the direction of travel
        // (route spread: 7 cars on 4 routes need lane separation)
        if lateral != 0 {
            let len = max(0.001, (dx*dx + dy*dy).squareRoot())
            pos.x += -dy / len * lateral
            pos.y += dx / len * lateral
        }
    }

    /// Race ranking: total distance covered (laps + partial)
    var rankMetric: Float { distance }
}
