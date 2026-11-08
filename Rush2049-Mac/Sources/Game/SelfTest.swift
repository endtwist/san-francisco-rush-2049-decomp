import Foundation
import GameCoreBridge
import simd

// MARK: - In-app numeric check (docs/061 sec 4): RUSH_SELFTEST=physics
//
// Same start (Track 1 start grid, car 0 FORMULA 1 pose from the ROM snapshot),
// same input (full gas, no steering, 300 frames = 5 s at 60 Hz):
//   OLD-DECOMP = the pre-fix RushPhysics harness trajectory (docs/028); the
//          old Swift approximation column was removed with Sources/Physics
//          (invented behaviour, moved to Legacy/, docs/061 sec. 0)
//   ROM  = gamecore (decompiled per-car update on the RDRAM mirror)
//   HAND = gamecore with gamecore/physics hand ports for car_pre_phase and
//          car_integrate (GCB_STEP_HANDPHYS) — must equal ROM bit for bit.
// Prints a table and writes CSV to $RUSH_SELFTEST_OUT (if set). Exit 0 iff
// ROM == HAND exactly and the ROM car moved forward on the road.

enum SelfTest {
    static func run() -> Int32 {
        let core = GameCore.shared
        func romRun(hand: Bool) -> [(Float, SIMD3<Float>)] {
            guard core.load(venue: allVenues[0], car: 0) else { return [] }
            core.aiEnabled = true; core.useHandPhysics = hand   // AI on: the grid car ahead drives off
            var out: [(Float, SIMD3<Float>)] = []
            for _ in 0..<300 {
                core.setPad(buttons: N64Button.A, sx: 0, sy: 0); core.step()
                let c = core.car(core.playerIndex); out.append((c.speed, c.pos))
            }
            return out
        }
        let rom = romRun(hand: false), hand = romRun(hand: true)
        guard rom.count == 300, hand.count == 300 else { print("selftest: snapshot load failed"); return 2 }
        let start = romToApp(1905.0, 531.1, 1889.0)   // T1 grid pose of car 0 (app frame)
        // OLD-DECOMP: the pre-fix RushPhysics harness trajectory the old app
        // replayed (decomp_trajectory.json, docs/028: [t, E, U, S] at 30 Hz,
        // straight -E from (1877.98, 1864.41))
        var traj: [[Double]] = []
        if let u = ResourceFolder.file("dev", "decomp_trajectory.json"), let d = try? Data(contentsOf: u),
           let a = try? JSONSerialization.jsonObject(with: d) as? [[Double]] { traj = a }
        func oldDecompDist(_ t: Float) -> Float {
            guard traj.count > 1 else { return .nan }
            let i = min(traj.count - 1, Int((Double(t) * 30).rounded()))
            return Float(traj[0][1] - traj[i][1])
        }
        var csv = "frame,t,old_decomp_dist,rom_speed,rom_x,rom_y,rom_z,hand_equal\n"
        print("frame   t   | OLD-DECOMP dist |  ROM speed  dist | HAND==ROM")
        var allEqual = true
        for f in 0..<300 {
            let eq = rom[f].0 == hand[f].0 && rom[f].1 == hand[f].1
            allEqual = allEqual && eq
            let t = Float(f + 1) / 60
            let dRom = simd_length(rom[f].1 - start)
            csv += "\(f + 1),\(t),\(oldDecompDist(t)),\(rom[f].0),\(rom[f].1.x),\(rom[f].1.y),\(rom[f].1.z),\(eq)\n"
            if (f + 1) % 30 == 0 {
                print(String(format: "%4d %5.2f | %9.1f       | %7.1f %7.1f | %@", f + 1, t, oldDecompDist(t), rom[f].0, dRom, eq ? "yes" : "NO"))
            }
        }
        if let p = ProcessInfo.processInfo.environment["RUSH_SELFTEST_OUT"] { try? csv.write(toFile: p, atomically: true, encoding: .utf8) }
        let moved = rom[299].1.x < start.x - 100 && abs(rom[299].1.z - start.z) < 10
        print("ROM car moved forward on the road: \(moved); HAND ports == wave-1 ports on all 300 frames: \(allEqual); faults: \(core.faults)")
        return (moved && allEqual) ? 0 : 1
    }
}
