import Foundation
import GameCoreBridge
import simd
import QuartzCore
import Metal

// MARK: - In-app numeric check: RUSH_SELFTEST=physics
//
// Same start (Track 1 first race frame, car 0 FORMULA 1, the game's own race
// load: references/rom-and-resources.md), same input (full gas, no steering, 480 ticks = 8 s at 60 Hz;
// GO comes ~3.5 s after the first race frame):
//   OLD-DECOMP = the pre-fix RushPhysics harness trajectory; the
//          old Swift approximation column was removed with Sources/Physics
//          (invented behaviour, moved to Legacy/ and deleted in batch 12)
//   ROM  = gamecore (decompiled per-car update on the RDRAM mirror)
//   HAND = gamecore with game/physics hand ports for car_pre_phase and
//          car_integrate (GCB_STEP_HANDPHYS) — must equal ROM bit for bit.
// Prints a table and writes CSV to $RUSH_SELFTEST_OUT (if set). Exit 0 iff
// ROM == HAND exactly and the ROM car moved forward on the road.

enum SelfTest {
    static func run() -> Int32 {
        let core = GameCore.shared
        let n = 480
        func romRun(hand: Bool) -> [(Float, SIMD3<Float>)] {
            guard core.load(venue: allVenues[0], car: 0) else { return [] }
            core.aiEnabled = true; core.useHandPhysics = hand   // AI on: the grid car ahead drives off
            var out: [(Float, SIMD3<Float>)] = []
            for _ in 0..<n {
                core.setPad(buttons: N64Button.A, sx: 0, sy: 0); core.step()
                let c = core.car(core.playerIndex); out.append((c.speed, c.pos))
            }
            return out
        }
        let rom = romRun(hand: false), hand = romRun(hand: true)
        guard rom.count == n, hand.count == n else { print("selftest: venue start failed"); return 2 }
        let start = romToApp(1905.0, 531.1, 1889.0)   // T1 grid pose of car 0 (app frame)
        // OLD-DECOMP: the pre-fix RushPhysics harness trajectory the old app
        // replayed (decomp_trajectory.json, : [t, E, U, S] at 30 Hz,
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
        for f in 0..<n {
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
        let moved = rom[n - 1].1.x < start.x - 100 && abs(rom[n - 1].1.z - start.z) < 10
        print("ROM car moved forward on the road: \(moved); HAND ports == wave-1 ports on all \(n) frames: \(allEqual); faults: \(core.faults)")
        return (moved && allEqual) ? 0 : 1
    }
}

// MARK: - RUSH_SELFTEST=interp: the live view's draw-time interpolation clock
//
// Ported to the live renderer when the extracted-mesh view and its per-car pose
// interpolator were removed ( "One renderer"). The
// blending of the game's own vertices is RUSH_SELFTEST=hleinterp; this test covers
// the part HLEView adds on the display side: LiveBlendClock (Renderer.swift, the
// same code the view runs) fed with the real live frames of a session.
// Real ticks on Track 2 (the game's own start, references/rom-and-resources.md; AI on, full gas, ticked to
// GO = state 0x400000 first), live frame build on, 240 ticks; after every tick the
// app's probe (gcb_hle_probe, as HLEView.update) and a 120 Hz display (two
// refreshes per tick: T = gcb ticks + 0 and + 0.5). Checks:
//   1. cadence: a new live game frame every 2nd tick (the game frame = 2 sim
//      ticks, references/car-physics.md), all of them source 1 (LIVE) of one session;
//   2. endpoints with no arrival lag (frames pushed when they end): f = 0 at the
//      newest frame's end tick, f = 1 one frame interval later; f in [0, 1] and
//      non-decreasing between frames;
//   3. arrival lag: frames pushed 1.5 ticks after they end (a slow off-thread
//      build): the lag estimate converges to 1.5 and each pair then starts at
//      f = 0 (+- 0.05) instead of jumping;
//   4. sessions never blend: after a new start (core.load) the first pair across
//      the two sessions is not pairable (factor nil);
//   5. presentation only: all 8 MB of the mirror (FNV-1a 64) identical after every
//      tick with and without the probes / clock queries, plus a control run.
extension SelfTest {
    static func interp() -> Int32 {
        let core = GameCore.shared
        typealias Stamp = LiveBlendClock.Stamp
        struct Out { var hashes: [UInt64] = []; var stamps: [Stamp] = []; var ok = true; var log = "" }
        func run(query: Bool, lag: Double) -> Out? {
            guard let v = allVenues.first(where: { $0.key == "track2" }), core.load(venue: v, car: 0) else { return nil }
            core.aiEnabled = true
            gcb_live_enable(1)
            for _ in 0..<900 where gcb_ru32(0x801174B4) & 0x400000 == 0 { core.setPad(buttons: N64Button.A, sx: 0, sy: 0); core.step() }
            var o = Out()
            o.hashes.append(gcb_mirror_hash())
            var clk = LiveBlendClock()
            var lastTick = gcb_live_frame_tick()
            var pending: [Stamp] = []          // frames "being built" (arrival lag)
            var prevF: Double? = nil
            var pairs = 0, starts: [Double] = []
            for _ in 0..<240 {
                core.setPad(buttons: N64Button.A, sx: 0, sy: 0); core.step()
                if query {
                    let tk = gcb_live_frame_tick()
                    var h: UInt64 = 0, task: UInt32 = 0, src: Int32 = 0
                    let draws = gcb_hle_probe(&h, &task, &src)      // the view's probe, every refresh in live mode
                    if tk != lastTick {
                        lastTick = tk
                        if draws <= 0 || src != 1 { o.ok = false; o.log += "interp: live frame at tick \(tk): probe draws \(draws) source \(src) (want LIVE)\n" }
                        let st = Stamp(tick: tk, source: src, session: gcb_session())
                        o.stamps.append(st)
                        pending.append(st)
                    }
                    for half in [0.0, 0.5] {                         // two display refreshes per tick (120 Hz)
                        let T = Double(gcb_ticks()) + half
                        clk.present(T)
                        while let f = pending.first, Double(f.tick) + lag <= T + 1e-9 {
                            // the outgoing pair reaches f = 1 one frame interval (+ the lag) after its newer frame ended
                            if clk.pairable, let p = clk.prev, let c = clk.cur, let k1 = clk.factor(at: Double(2 * c.tick - p.tick) + clk.arrivalLag), abs(k1 - 1) > 1e-9 {
                                o.ok = false; o.log += "interp: f one interval after tick \(c.tick) = \(k1), want 1\n"
                            }
                            pending.removeFirst(); clk.push(f); pairs += clk.pairable ? 1 : 0
                            prevF = nil
                            if let k = clk.factor(at: T) { starts.append(k) }
                        }
                        guard let k = clk.factor(at: T), let p = clk.prev, let c = clk.cur else { continue }
                        if !(0...1).contains(k) { o.ok = false; o.log += "interp: f = \(k) out of [0, 1]\n" }
                        if let pf = prevF, k < pf - 1e-12 { o.ok = false; o.log += "interp: f went back \(pf) -> \(k) at T \(T)\n" }
                        prevF = k
                        if lag == 0 {   // endpoints: exact
                            let want = min(1, max(0, (T - Double(c.tick)) / Double(c.tick - p.tick)))
                            if abs(k - want) > 1e-12 { o.ok = false; o.log += "interp: f(\(T)) = \(k), want \(want)\n" }
                            if T == Double(c.tick) && k != 0 { o.ok = false; o.log += "interp: f at the frame's end tick = \(k), want 0\n" }
                        }
                    }
                }
                o.hashes.append(gcb_mirror_hash())
            }
            if query {
                let gaps = zip(o.stamps.dropFirst(), o.stamps).map { $0.tick - $1.tick }
                let hist = Dictionary(grouping: gaps, by: { $0 }).mapValues { $0.count }
                let sessions = Set(o.stamps.map { $0.session }).count
                o.log += String(format: "interp: lag %.1f: %d live frames, tick gaps %@, %d session(s), %d pairs; lag estimate %.3f",
                                lag, o.stamps.count, "\(hist.sorted { $0.key < $1.key })", sessions, pairs, clk.arrivalLag)
                if gaps.count < 100 || (hist[2] ?? 0) < gaps.count * 9 / 10 || sessions != 1 { o.ok = false; o.log += "  UNEXPECTED CADENCE (want a frame every 2 ticks, one session)" }
                if lag > 0 {
                    let late = starts.suffix(starts.count / 2)   // after the estimate settled
                    let worst = late.map { abs($0) }.max() ?? 1
                    o.log += String(format: "; pair start f (second half) max %.3f", worst)
                    if abs(clk.arrivalLag - lag) > 0.05 || worst > 0.05 { o.ok = false; o.log += "  LAG NOT ABSORBED" }
                }
                o.log += "\n"
            }
            return o
        }
        guard let a = run(query: true, lag: 0), let d = run(query: true, lag: 1.5), let b = run(query: false, lag: 0), let c = run(query: false, lag: 0) else {
            print("interp: load failed"); return 2
        }
        print(a.log + d.log, terminator: "")
        // 4. sessions never blend: the last frame of one session, then the first of a new one
        var x = LiveBlendClock()
        if let last = a.stamps.last { x.push(last) }
        _ = run(query: false, lag: 0)
        x.push(Stamp(tick: (a.stamps.last?.tick ?? 0) + 2, source: 1, session: gcb_session()))
        let sessOK = !x.pairable && x.factor(at: 1e9) == nil && gcb_session() != a.stamps.last?.session
        print("interp: frames of two sessions never blend: \(sessOK)")
        let determ = b.hashes == c.hashes
        let firstDiff = zip(a.hashes, b.hashes).enumerated().first { $0.element.0 != $0.element.1 }?.offset
        let pure = a.hashes.count == 241 && a.hashes == b.hashes && d.hashes == b.hashes
        print("interp: presentation only (all 8 MB of the mirror identical with/without the view's probes and clock after each of 240 ticks): \(pure)\(firstDiff.map { " (first difference after tick \($0))" } ?? "") (control \(determ ? "deterministic" : "NOT deterministic"))")
        let ok = a.ok && d.ok && sessOK && pure && determ
        print("interp: \(ok ? "PASS" : "FAIL")")
        return ok ? 0 : 1
    }
}

// MARK: - RUSH_SELFTEST=audio: menu music from the decompiled MusyX engine ( P5)
//
// Exactly the app's path, headless: the resources folder (gcb_resources_init:
// sample bank, no ROM image), the game's own main menu (GameCore.loadMenuState:
// power-on boot from the resources folder to the main menu at field 410, the
// menu song started by the game itself; references/rom-and-resources.md), then per VI frame
// gcb_audio_vi_tick() and the 48 kHz ring drained as tools/audio/native does.
// Writes $RUSH_SELFTEST_OUT (default /tmp/rush_selftest_audio48.wav). With
// RUSH_AUDIO_REF=<a 48 kHz reference from the same start state, same frame
// count> the two must be identical sample for sample (the native proof of
// tools/audio/native/prove.sh starts from the emulator's field 2400 instead).
// Frames: RUSH_SELFTEST_FRAMES (default 2400 = 40 s).
extension SelfTest {
    static func audio() -> Int32 {
        let env = ProcessInfo.processInfo.environment
        let frames = Int(env["RUSH_SELFTEST_FRAMES"] ?? "") ?? 2400
        let core = GameCore.shared
        gcb_audio_init(48000, 1)        // GC_MIX_INTERP_SINC, as AudioOutput
        guard core.loadMenuState() else { print("audio: menu state missing"); return 2 }
        var pcm = [Int16](); pcm.reserveCapacity(frames * 800 * 2 + 8192)
        var buf = [Float](repeating: 0, count: 8192)
        let t0 = CACurrentMediaTime()
        var peak: Float = 0
        for _ in 0..<frames {
            core.audioTick()
            while true {
                let got = Int(gcb_audio_render(&buf, 4096))
                for i in 0..<(2 * got) {
                    let x = buf[i] * 32768; peak = max(peak, abs(buf[i]))
                    pcm.append(Int16(max(-32768, min(32767, x < 0 ? x - 0.5 : x + 0.5))))
                }
                if got < 4096 { break }
            }
        }
        let dt = CACurrentMediaTime() - t0
        var d = Data()
        func u32(_ v: UInt32) { var x = v.littleEndian; d.append(Data(bytes: &x, count: 4)) }
        func u16(_ v: UInt16) { var x = v.littleEndian; d.append(Data(bytes: &x, count: 2)) }
        d.append("RIFF".data(using: .ascii)!); u32(36 + UInt32(pcm.count * 2)); d.append("WAVEfmt ".data(using: .ascii)!)
        u32(16); u16(1); u16(2); u32(48000); u32(48000 * 4); u16(4); u16(16)
        d.append("data".data(using: .ascii)!); u32(UInt32(pcm.count * 2))
        pcm.withUnsafeBytes { d.append(contentsOf: $0) }
        let out = env["RUSH_SELFTEST_OUT"] ?? "/tmp/rush_selftest_audio48.wav"
        try? d.write(to: URL(fileURLWithPath: out))
        print(String(format: "audio: %d VI frames, %ld audio tasks, %d frames @48k, peak %.3f, %ld audio faults, %.2f s (%.1fx real time) -> %@",
                     frames, gcb_audio_tasks(), pcm.count / 2, peak, gcb_audio_faults(), dt, Double(frames) / 60 / dt, out))
        var ok = gcb_audio_tasks() >= frames - 1 && peak > 0.01 && gcb_audio_faults() == 0
        if let ref = env["RUSH_AUDIO_REF"] {
            guard let r = try? Data(contentsOf: URL(fileURLWithPath: ref)) else { print("audio: cannot read \(ref)"); return 2 }
            let same = r == d
            var firstDiff = -1
            if !same { for i in 0..<min(r.count, d.count) where r[i] != d[i] { firstDiff = i; break } }
            print("audio: identical to \(ref) (\(r.count) bytes): \(same)\(same ? "" : " (sizes \(d.count)/\(r.count), first differing byte \(firstDiff))")")
            ok = ok && same
        }
        return ok ? 0 : 1
    }
}

// MARK: - RUSH_SELFTEST=walls: cars stop at walls (0x800C5644 face contact, references/car-physics.md/061 P7)
//
// The references/car-physics.md end-to-end run inside the app: the game's own start (first race
// frame after the game's race load, car 0; references/rom-and-resources.md), AI on, full throttle, 900
// ticks (stunt 1: stick +50 from tick 200). Asserted per venue: the tick-880
// position equals the reference below within 0.01 per axis, and the player stays
// inside the venue (y above the -199.5 bay floor every car fell to while
// 0x800C5644 was a stub).
// Reference: tools/gate/walls_rom.sh from the same start with
// the face contact 0x800C5644, the car-reset check 0x800CF69C and the car reset
// 0x800E543C run as ROM code in mipsi gives the same trajectories (every 20th
// tick, 4 decimals; dumps/standalone/walls_rom.txt == walls_port.txt) as the
// production ports. obstacle1 re-derived the same way after the start became
// the real OBSTACLE mode, and again in batch 11 once the animated-object
// task 0x800C0AC0 was registered (the old value was measured with obstacle 1's moving
// obstacles frozen: the task was a silent stub): ROM=800C5644:iii,800CF69C,800E543C:ii,800C0AC0:ii
// gives the same trajectory as the ports at every 20th tick in all five venues
// (dumps/int11/walls_rom.txt == walls_port.txt).
// (The  P7 references were measured from the old
// mid-race start snapshots and no longer apply.)
extension SelfTest {
    static func walls() -> Int32 {
        let core = GameCore.shared
        let cases: [(String, Int, Int8, SIMD3<Float>)] = [
            ("battle1", 0, 0, SIMD3(-530.3752, -13.7386, 230.9771)),
            ("battle4", 0, 0, SIMD3(-334.8482, -10.8014, -306.6339)),
            ("obstacle1", 0, 0, SIMD3(1.6136, -1.6979, 23.0457)),     // OBSTACLE mode 5 via CHEATS; re-derived batch 11 with the animation task 0x800C0AC0 registered and also run as ROM code: dumps/int11/walls_rom.txt == walls_port.txt
            ("stunt1", 200, 50, SIMD3(290.0857, 71.6910, -922.9639)),
            ("track2", 0, 0, SIMD3(1258.3375, 153.3345, -2366.4429))]
        var ok = true
        print("venue      tick-880 position (ROM x, y, z)      speed faults | reference (ROM-checked, references/rom-and-resources.md)")
        for (name, after, sx, ref) in cases {
            guard let v = allVenues.first(where: { $0.key == name }), core.load(venue: v, car: 0) else { print("\(name): load failed"); ok = false; continue }
            core.aiEnabled = true
            var at880 = GcbCar(), minY: Float = 1e9
            let f0 = core.faults
            for t in 0..<900 {
                core.setPad(buttons: N64Button.A, sx: t >= after ? sx : 0, sy: 0); core.step()
                var g = GcbCar(); gcb_car(Int32(core.playerIndex), &g)
                minY = min(minY, g.pos.1)
                if t == 880 { at880 = g }
            }
            let inside = minY > -150
            let tol: Float = 0.01
            let dev = max(abs(at880.pos.0 - ref.x), abs(at880.pos.1 - ref.y), abs(at880.pos.2 - ref.z))
            let atRef = dev <= tol
            let faults = core.faults - f0
            ok = ok && inside && atRef && faults == 0
            print(String(format: "%@ (%9.2f, %8.2f, %9.2f) %6.1f %5d | (%.4f, %.4f, %.4f) max dev %.4f %@  %@", name.padding(toLength: 10, withPad: " ", startingAt: 0) as NSString,
                         at880.pos.0, at880.pos.1, at880.pos.2, at880.speed, faults, ref.x, ref.y, ref.z, dev,
                         atRef ? "OK" : "DIFFERS",
                         inside ? "inside (min y \(String(format: "%.1f", minY)))" : "FELL OUT (min y \(minY))"))
        }
        print("walls: \(ok ? "PASS" : "FAIL")")
        return ok ? 0 : 1
    }
}

// MARK: - RUSH_SELFTEST=framesync: the ROM frame sync 0x800C9AE0 in gcb_step ( P6)
//
// Track 2 from the game's own start (first race frame, references/rom-and-resources.md), AI on, full gas,
// 600 ticks (300 game frames), HLE live on.
// Per game frame gcb_step runs the frame sync 0x800C9AE0 (ROM port) with the main
// thread played around its blocking wait. Checks after every tick:
//   - the G_SETTILESIZE word at 0x803417E0 (Track 2 texture scroll record, 
//     sec. 8) keeps its opcode byte 0xF2 (the stray F3 carry needed the raw tick
//     count in the field delta 0x8002EB98);
//   - after each game frame viUpdateTime's field delta is 2 (osScDeltaTime / seconds per field);
//   - one frame sync and one served blocking wait per game frame, every live
//     frame built and ended, 0 faults;
//   - the main thread ( P7, tools/gate/main_thread_oracle.c): every wait's
//     retrace branch taken, no field between frames in which the ROM branch would
//     have been taken, the frame phase found on the first tick, the field delta 2
//     from the second frame on (the first frame's delta is the boot run's own phase
//     at the stop point: the fields since the boot's last frame end; the ROM's own
//     first frames after the race load have 2, 2, 5, 2.. (emulator, references/rom-and-resources.md));
//     per game frame the frame index 0x8015F72D flips and the live task alternates
//     between the two task records (A, B, A, B: the double buffer), the done toggle
//     0x801161CC flips once per frame from the second frame on (one gfx task done per
//     frame; the start state can hold the boot's last task-done message, taken in
//     the first frame's wait) and 0x80115BCC (not the main thread's) keeps its start
//     value.
// With GCB_NO_FRAMESYNC=1 (dev switch: no frame sync at all) the same run must
// show the stray word (RUSH_SELFTEST_EXPECT_STRAY=1 inverts the verdict): the
// check discriminates.
extension SelfTest {
    static func framesync() -> Int32 {
        let env = ProcessInfo.processInfo.environment
        let expectStray = env["RUSH_SELFTEST_EXPECT_STRAY"] == "1"
        let core = GameCore.shared
        guard let v = allVenues.first(where: { $0.key == "track2" }), core.load(venue: v, car: 0) else { print("framesync: load failed"); return 2 }
        gcb_live_enable(1)
        core.aiEnabled = true
        let a = UInt32(0x803417E0)
        let w0 = gcb_ru32(a)
        let fs0 = gcb_framesync_calls(), bl0 = gcb_framesync_blocks(), f0 = core.faults
        var li0 = GcbLiveInfo(); gcb_live_info(&li0)
        var stray = 0, firstStray = -1, badDelta = 0, deltas = [UInt32: Int]()
        let idx0 = gcb_ru8(0x8015F72D), tog0 = gcb_ru32(0x801161CC), other0 = gcb_ru32(0x80115BCC)
        var lastFrames = li0.frames, framesSeen = 0, badIdx = 0, badTask = 0, badTog = 0, prevTog = tog0
        var tasks: [UInt32] = []
        let ft0 = gcb_framesync_notaken(), fe0 = gcb_framesync_early()
        for t in 1...600 {
            core.setPad(buttons: N64Button.A, sx: 0, sy: 0); core.step()
            var lt = GcbLiveInfo(); gcb_live_info(&lt)
            if lt.frames != lastFrames {
                lastFrames = lt.frames; framesSeen += 1
                // after frame k (1-based) the index has flipped k times; from frame 2 on the done
                // toggle flips once per frame (frame k-1's task done message is taken in frame k's wait)
                if gcb_ru8(0x8015F72D) != idx0 ^ UInt8(framesSeen & 1) { badIdx += 1 }
                let tog = gcb_ru32(0x801161CC)
                if framesSeen >= 2 && tog == prevTog { badTog += 1; if badTog <= 3 { print(String(format: "framesync: frame %d (tick %d): done toggle 0x801161CC did not flip (%08X)", framesSeen, t, tog)) } }
                prevTog = tog
                tasks.append(lt.task)
                if tasks.count >= 3 && (tasks[tasks.count - 1] != tasks[tasks.count - 3] || tasks[tasks.count - 1] == tasks[tasks.count - 2]) { badTask += 1 }
            }
            let w = gcb_ru32(a)
            if w >> 24 != 0xF2 { stray += 1; if firstStray < 0 { firstStray = t; print(String(format: "framesync: tick %d: word at %08X = %08X (opcode byte %02X)", t, a, w, w >> 24)) } }
            // viUpdateTime's field delta, as osScDeltaTime 0x8002EB94 / seconds per field 0x8002AFB8 (0x8002EB98
            // itself is overwritten with the raw counter by the frame end 0x800EDACC, as in the ROM)
            if t % 2 == 0 {
                let d = UInt32((gcb_rf32(0x8002EB94) / gcb_rf32(0x8002AFB8)).rounded())
                deltas[d, default: 0] += 1; if d != 2 && t > 2 { badDelta += 1 }   // from the second frame
            }
        }
        var li = GcbLiveInfo(); gcb_live_info(&li)
        let fs = gcb_framesync_calls() - fs0, bl = gcb_framesync_blocks() - bl0, faults = core.faults - f0
        let frames = li.frames - li0.frames
        print(String(format: "framesync: start word %08X; ticks with a stray opcode byte: %d (first %d); field delta after game frames: %@ ; frame syncs %ld, served waits %ld, live frames %ld (faults %ld), gcb faults %d",
                     w0, stray, firstStray, deltas.sorted { $0.key < $1.key }.map { "\($0.key)x\($0.value)" }.joined(separator: " "), fs, bl, frames, li.faults, faults))
        if expectStray {
            let ok = stray > 0
            print("framesync: control (GCB_NO_FRAMESYNC=1): stray word reproduced: \(ok)")
            return ok ? 0 : 1
        }
        let notaken = gcb_framesync_notaken() - ft0, early = gcb_framesync_early() - fe0
        var mt = [Int](repeating: 0, count: 4)
        do { var c: (Int, Int, Int, Int) = (0, 0, 0, 0); withUnsafeMutablePointer(to: &c) { $0.withMemoryRebound(to: Int.self, capacity: 4) { gcb_main_thread_counts($0) } }; mt = [c.0, c.1, c.2, c.3] }
        let other = gcb_ru32(0x80115BCC)
        print(String(format: "framesync: main thread: phase %d, waits not taken %ld, early fields %ld, messages so far 2750/done/retrace/other %d/%d/%d/%d; frames seen %d: frame index wrong %d, task not alternating %d (tasks %@), done toggle 0x801161CC wrong %d, 0x80115BCC %08X -> %08X",
                     gcb_framesync_phase(), notaken, early, mt[0], mt[1], mt[2], mt[3], framesSeen, badIdx, badTask,
                     Set(tasks).sorted().map { String(format: "%08X", $0) }.joined(separator: ","), badTog, other0, other))
        let ok = stray == 0 && badDelta == 0 && fs == 300 && bl == 300 && frames >= 299 && li.faults == 0 && faults == 0
            && notaken == 0 && early == 0 && gcb_framesync_phase() >= 0 && framesSeen >= 299 && badIdx == 0 && badTask == 0
            && Set(tasks).count == 2 && badTog == 0 && other == other0
        print("framesync: \(ok ? "PASS" : "FAIL")")
        return ok ? 0 : 1
    }
}

// MARK: - RUSH_SELFTEST=hleinterp: draw-time HLE interpolation (references/display-lists-and-textures.md/061 P6)
//
// Real live frames (the game's own frame build, HLE live) on a start image, AI on,
// full gas, 160 ticks (80 game frames). Every new game frame is interpreted with
// gcb_hle_build_ex exactly as the app's HLE view does; the newest two are kept and
// matched (gcb_hle_blend_match). Per frame pair:
//   1. t = 1: the blended vertex records are byte-identical to the RDLF vertex
//      section rdl_pack_frame wrote for frame N+1;
//   2. t = 0: on every matched, unsnapped transform pair whose vertices are the
//      same model vertices in the same order, the blended positions are
//      bit-identical to frame N's;
//   3. t = 0.25 / 0.5 / 0.75 (a 120 Hz display): all values finite;
//   4. game memory: FNV-1a 64 of all 8 MB after every tick is identical between a
//      run that blends (match + four blend queries per frame) and one that only
//      builds frames (interpolation off), plus a control (two runs without).
// Venues: RUSH_SELFTEST_VENUES (default track2,stunt1,battle1). RUSH_SELFTEST_DUMPDIR:
// archive the first consecutive pair of live snapshots (frame N, N+1) per venue for
// tools/render/test_blend.c, and render N / N+1 / blend t=0,0.5,1 PNGs (offscreen).
extension SelfTest {
    static func hleinterp() -> Int32 {
        let env = ProcessInfo.processInfo.environment
        let core = GameCore.shared
        let venues = (env["RUSH_SELFTEST_VENUES"] ?? "track2,stunt1,battle1").split(separator: ",").map(String.init)
        let dumpDir = env["RUSH_SELFTEST_DUMPDIR"]
        var allOK = true
        for name in venues {
            guard let v = allVenues.first(where: { $0.key == name }) else { print("hleinterp: no venue \(name)"); return 2 }
            struct Tot { var pairs = 0, t1Bytes = 0, t1Diff = 0, t0Pairs = 0, t0Verts = 0, t0Diff = 0, midVerts = 0, midBad = 0
                         var xf = 0, id = 0, slot = 0, unm = 0, snap = 0, s2d = 0, blended = 0, verts = 0
                         var near = 0, vRect = 0, vUnm = 0, vSnap = 0 }
            func run(blend: Bool, save: Bool) -> (hashes: [UInt64], tot: Tot)? {
                guard core.load(venue: v, car: 0) else { return nil }
                gcb_live_enable(1)
                core.aiEnabled = true
                var hashes: [UInt64] = [gcb_mirror_hash()]
                var prev: (UnsafeMutableRawPointer?, Data)? = nil
                var lastTick = gcb_live_frame_tick()
                var tot = Tot()
                var saved = 0
                for _ in 0..<160 {
                    core.setPad(buttons: N64Button.A, sx: 0, sy: 0); core.step()
                    let tk = gcb_live_frame_tick()
                    if tk != lastTick {
                        lastTick = tk
                        var h: UInt64 = 0, task: UInt32 = 0, src: Int32 = 0
                        guard gcb_hle_probe(&h, &task, &src) > 0, src == 1, let snap = gcb_hle_snapshot() else { continue }
                        if save, let d = env["RUSH_SELFTEST_DUMPALL"] { gcb_hle_save_snapshot(snap, "\(d)/\(name)_\(tk).bin.gz") }   // dev: every live frame
                        if save, saved < 2, let d = dumpDir {
                            gcb_hle_save_snapshot(snap, "\(d)/\(name)_live_\(saved == 0 ? "a" : "b").bin.gz"); saved += 1
                        }
                        var blob: UnsafeMutablePointer<UInt8>? = nil; var len = 0
                        var bh: UnsafeMutableRawPointer? = nil
                        _ = gcb_hle_build_ex(snap, task, &blob, &len, &bh)
                        let data = blob.map { Data(bytes: $0, count: len) } ?? Data()
                        gcb_hle_free(blob)
                        if blend, let p = prev, let pb = p.0, let cb = bh {
                            var st = GcbBlendStats()
                            gcb_hle_blend_match(pb, cb, &st)
                            tot.pairs += 1; tot.xf += Int(st.xforms); tot.id += Int(st.by_identity); tot.slot += Int(st.by_slot)
                            tot.unm += Int(st.unmatched); tot.snap += Int(st.snapped); tot.s2d += Int(st.screen2d); tot.near += Int(st.by_nearest)
                            // RDLF vertex section of frame N+1 (header +52 = offset, +16 = count)
                            let ov = data.withUnsafeBytes { Int($0.load(fromByteOffset: 52, as: UInt32.self)) }
                            var ck = GcbBlendCheck()
                            data.withUnsafeBytes { gcb_hle_blend_check(pb, cb, $0.baseAddress!.assumingMemoryBound(to: UInt8.self) + ov, &ck) }
                            tot.t1Bytes += Int(ck.t1_bytes); tot.t1Diff += Int(ck.t1_diff); tot.t0Pairs += Int(ck.t0_pairs)
                            tot.t0Verts += Int(ck.t0_verts); tot.t0Diff += Int(ck.t0_diff); tot.midVerts += Int(ck.mid_verts); tot.midBad += Int(ck.mid_nonfinite)
                            // a 120 Hz display between the two frames
                            let n = Int(gcb_hle_blend_nverts(cb)) * 40
                            var buf = [UInt8](repeating: 0, count: max(n, 1))
                            for t in [Float(0.25), 0.5, 0.75] {
                                var s2 = GcbBlendStats()
                                _ = gcb_hle_blend_verts(pb, cb, t, &buf, n, &s2)
                                if t == 0.5 {
                                    tot.blended += Int(s2.verts_blended); tot.verts += Int(s2.verts)
                                    tot.vRect += Int(s2.verts_rect); tot.vUnm += Int(s2.verts_unmatched); tot.vSnap += Int(s2.verts_snapped)
                                }
                            }
                            if save, tot.pairs == 1, let d = dumpDir, let fb = try? RHLEFrame(packed: data), let fa = try? RHLEFrame(packed: p.1),
                               let r = RHLERenderer(device: MTLCreateSystemDefaultDevice()!, colorFormat: .bgra8Unorm, depthFormat: .depth32Float, resources: ResourceFolder.url) {
                                func png(_ f: RHLEFrame, _ verts: Data?, _ tag: String) -> [UInt8]? {
                                    guard let px = r.render(f, width: 640, height: 476, vertices: verts) else { return nil }
                                    _ = RHLEImage.writePNG(URL(fileURLWithPath: "\(d)/\(name)_\(tag).png"), w: 640, h: 476, rgba: px); return px
                                }
                                func vt(_ t: Float) -> Data { var b = [UInt8](repeating: 0, count: n); var s3 = GcbBlendStats(); _ = gcb_hle_blend_verts(pb, cb, t, &b, n, &s3); return Data(b) }
                                let pa = png(fa, nil, "frameN"), pbx = png(fb, nil, "frameN1")
                                let p0 = png(fb, vt(0), "blend_t0"), _ = png(fb, vt(0.5), "blend_t05"), p1 = png(fb, vt(1), "blend_t1")
                                if let p1 = p1, let pbx = pbx { print("hleinterp: \(name): image blend t=1 == frame N+1: \(p1 == pbx)") }
                                if let p0 = p0, let pa = pa {
                                    let mae = zip(p0, pa).reduce(0.0) { $0 + abs(Double($1.0) - Double($1.1)) } / Double(p0.count)
                                    print(String(format: "hleinterp: %@: image blend t=0 vs frame N: MAE %.3f (frame N+1 vs N: %.3f; textures/colours are N+1's)", name, mae,
                                                 zip(pbx ?? [], pa).reduce(0.0) { $0 + abs(Double($1.0) - Double($1.1)) } / Double(pa.count)))
                                }
                            }
                        }
                        if let p = prev, let pb = p.0 { gcb_hle_blend_free(pb) }
                        prev = (bh, data)
                    }
                    hashes.append(gcb_mirror_hash())
                }
                if let p = prev, let pb = p.0 { gcb_hle_blend_free(pb) }
                return (hashes, tot)
            }
            guard let a = run(blend: true, save: dumpDir != nil || env["RUSH_SELFTEST_DUMPALL"] != nil), let b = run(blend: false, save: false), let c = run(blend: false, save: false) else {
                print("hleinterp: \(name): load failed"); return 2
            }
            let t = a.tot
            let determ = b.hashes == c.hashes, pure = a.hashes == b.hashes && a.hashes.count == 161
            let ok = t.pairs >= 70 && t.t1Diff == 0 && t.t1Bytes > 0 && t.t0Verts > 0 && t.t0Diff == 0 && t.midBad == 0 && pure && determ
            print(String(format: "hleinterp: %@: %d frame pairs; states %d: identity %d, nearest instance %d, slot %d, unmatched %d, snapped %d, HUD/2D %d; t=1 bytes %d differ %d; t=0 identical-geometry pairs %d, vertices %d, not bit-identical %d; t=0.5 vertices %d: blended %d, screen-space rects %d, unmatched %d, snapped %d, non-finite %d; game memory identical with/without interpolation (161 hashes): %@ (control %@) -> %@",
                         name, t.pairs, t.xf, t.id, t.near, t.slot, t.unm, t.snap, t.s2d, t.t1Bytes, t.t1Diff, t.t0Pairs, t.t0Verts, t.t0Diff, t.verts, t.blended, t.vRect, t.vUnm, t.vSnap, t.midBad,
                         pure ? "yes" : "NO", determ ? "deterministic" : "NOT deterministic", ok ? "PASS" : "FAIL"))
            allOK = allOK && ok
        }
        return allOK ? 0 : 1
    }
}

// MARK: - RUSH_SELFTEST=crash: wreck -> explosion -> wreck timer -> respawn
//
// The 'drop' wreck of tools/gate/crash_capture.py, in the app: the game's own start (TRACK 1,
// car 0, first race frame, references/rom-and-resources.md), no input; when the player car's clock car+0x714 reaches
// the value the ROM capture had at its poke (-3.0167 s, pre-GO, the car at rest on its grid
// spot) the car is lifted 600 ft (the same write: f32 car+0x230 += 600), then 640 ticks.
// The ROM reference (dumps/crash10/drop.crf.gz, the emulator from power-on, polls 1365..1590)
// is a stationary pre-GO car on both sides (references/rom-and-resources.md: the start is the ROM's), so the
// wreck chain can be compared per car-clock tick:
//   crash byte car+0x640 set at car clock 2.716667 (crash detection 0x800E0B20, landing),
//   wreck state rec+0x358 = 1 at 2.733334 (wreck timer 0x800D138C), respawn at 6.25
//   (0x800E543C -> 0x800D3B28: car+0x6C4 = 1, crash byte cleared), the car placed at
//   6.283334 (1308.0338, 527.9786, 1867.6000) and its next three positions (+-0.01 ft);
//   explosion: within 0.5 s of the crash the player's effect record 0x80154660 + slot*0x190
//   holds the ROM's four explosion entity handles (+0, +0x54, +0xA8, +0xFC; ROM: 6 ticks
//   after the crash, for ~0.7 s) and the fire entity (+0x150, until the respawn): run by the
//   game loop's PhysicsObjectList_Update 0x800B0868 that gcb_step calls after the race frame
//   update. RUSH_SELFTEST_CRASH_EXPLOSION=0 reports it without asserting.
// Live renderer (HLE live on): the live frames built between the crash and the respawn are
// counted, and the draws attributed to explosion objects (OBJS names containing "EXPLO")
// reported; RUSH_SELFTEST_DUMPDIR=D also renders the live frames 0.4 s and 0.9 s after the
// crash offscreen to D/crash_*.png (compare: the emulator's screenshots, references/race-rules.md).
// Exit 0 iff every assertion holds.
extension SelfTest {
    static func crash() -> Int32 {
        let env = ProcessInfo.processInfo.environment
        let core = GameCore.shared
        guard let v = allVenues.first(where: { $0.key == "track1" }), core.load(venue: v, car: 0) else { print("crash: load failed"); return 2 }
        core.aiEnabled = true
        gcb_live_enable(1)
        let slot = UInt32(core.playerIndex)
        let car = 0x8014A250 + slot * 0x808, rec = 0x80152818 + slot * 0x3B8, fx = 0x80154660 + slot * 0x190
        func f32(_ a: UInt32) -> Float { Float(bitPattern: gcb_ru32(a)) }
        func s8(_ a: UInt32) -> Int8 { Int8(truncatingIfNeeded: gcb_ru32(a & ~3) >> (24 - 8 * (a & 3))) }
        func s16(_ a: UInt32) -> Int16 { Int16(truncatingIfNeeded: gcb_ru32(a & ~3) >> (16 - 8 * (a & 2))) }
        func near(_ a: Float, _ b: Float, _ e: Float) -> Bool { abs(a - b) <= e }
        let f0 = core.faults
        var dropped = false
        var tCrash: Float? = nil, tState1: Float? = nil, tRespawn: Float? = nil
        var placed: [Float: SIMD3<Float>] = [:]
        var fxHandles = 0, fxFire = false, fxChecked = false
        var liveFrames = 0, explosionDraws = 0, lastLive = gcb_live_frame_tick()
        var explosionNames = Set<String>()
        var shots = [Float(0.4): false, Float(0.9): false]
        let dumpDir = env["RUSH_SELFTEST_DUMPDIR"]
        for _ in 0..<1100 {
            if !dropped && f32(car + 0x714) > -3.025 {   // the capture's poke: addf car+0x230 600 at car clock -3.016667
                gcb_wf32(car + 0x230, f32(car + 0x230) + 600); dropped = true
            }
            core.setPad(buttons: 0, sx: 0, sy: 0); core.step()
            let t = f32(car + 0x714)
            if tCrash == nil && s8(car + 0x640) != 0 { tCrash = t }
            if tState1 == nil && s8(rec + 0x358) == 1 { tState1 = t }
            if tRespawn == nil && tCrash != nil && s16(car + 0x6C4) == 1 { tRespawn = t }
            if let r = tRespawn, t > r + 0.02, t < r + 0.1 { placed[(t * 60).rounded() / 60] = SIMD3(f32(car + 0x22C), f32(car + 0x230), f32(car + 0x234)) }
            if let c = tCrash, !fxChecked, t <= c + 0.5 {   // ROM: filled 6 ticks after the crash, freed after ~0.7 s
                fxHandles = max(fxHandles, [0, 0x54, 0xA8, 0xFC].filter { gcb_ru32(fx + UInt32($0)) != 0xFFFF_FFFF }.count)
                fxFire = fxFire || gcb_ru32(fx + 0x150) != 0xFFFF_FFFF
                if t >= c + 0.5 { fxChecked = true }
            }
            // live frames between the crash and the respawn
            let tk = gcb_live_frame_tick()
            if let c = tCrash, tRespawn == nil, tk != lastLive {
                lastLive = tk
                var h: UInt64 = 0, task: UInt32 = 0, src: Int32 = 0
                if gcb_hle_probe(&h, &task, &src) > 0, src == 1, let snap = gcb_hle_snapshot() {
                    var blob: UnsafeMutablePointer<UInt8>? = nil; var len = 0
                    _ = gcb_hle_build(snap, task, &blob, &len)
                    let data = blob.map { Data(bytes: $0, count: len) } ?? Data()
                    gcb_hle_free(blob)   // the build frees the snapshot copy
                    if let fr = try? RHLEFrame(packed: data) {
                        liveFrames += 1
                        let ex = fr.draws.filter { fr.objectName(ofDraw: $0).uppercased().contains("EXPLO") }
                        explosionDraws += ex.count
                        for d in ex { explosionNames.insert(fr.objectName(ofDraw: d)) }
                        for (at, done) in shots where !done && t >= c + at {
                            shots[at] = true
                            if let d = dumpDir, let r = RHLERenderer(device: MTLCreateSystemDefaultDevice()!, colorFormat: .bgra8Unorm, depthFormat: .depth32Float, resources: ResourceFolder.url),
                               let px = r.render(fr, width: 640, height: 476, vertices: nil) {
                                _ = RHLEImage.writePNG(URL(fileURLWithPath: "\(d)/crash_\(String(format: "%.1f", at))s.png"), w: 640, h: 476, rgba: px)
                            }
                        }
                    }
                }
            } else if tk != lastLive { lastLive = tk }
            if let r = tRespawn, t > r + 0.2 { break }
        }
        let faults = core.faults - f0
        let refPlaced: [(Float, SIMD3<Float>)] = [(6.283334, SIMD3(1308.0338, 527.9786, 1867.6000)), (6.300000, SIMD3(1307.0681, 527.9470, 1867.6000)),
                                                  (6.316667, SIMD3(1306.1028, 527.9050, 1867.6000)), (6.333333, SIMD3(1305.1379, 527.8528, 1867.6000))]
        let eps: Float = 0.0005
        let okCrash = tCrash.map { near($0, 2.716667, eps) } ?? false
        let okState = tState1.map { near($0, 2.733334, eps) } ?? false
        let okResp = tRespawn.map { near($0, 6.25, eps) } ?? false
        var okPlace = true
        for (t, p) in refPlaced {
            let q = placed.first(where: { near($0.key, t, 0.002) })?.value
            let dev = q.map { max(abs($0.x - p.x), abs($0.y - p.y), abs($0.z - p.z)) } ?? .infinity
            okPlace = okPlace && dev <= 0.01
            print(String(format: "crash: car clock %.4f  ours %@  ROM (%.4f, %.4f, %.4f)  max dev %.4f", t,
                         q.map { String(format: "(%.4f, %.4f, %.4f)", $0.x, $0.y, $0.z) } ?? "missing", p.x, p.y, p.z, dev))
        }
        let okFx = fxHandles == 4 && fxFire
        print(String(format: "crash: crash byte at car clock %@ (ROM 2.7167) %@; wreck state 1 at %@ (ROM 2.7333) %@; respawn at %@ (ROM 6.2500) %@",
                     tCrash.map { String(format: "%.4f", $0) } ?? "never", okCrash ? "OK" : "DIFFERS",
                     tState1.map { String(format: "%.4f", $0) } ?? "never", okState ? "OK" : "DIFFERS",
                     tRespawn.map { String(format: "%.4f", $0) } ?? "never", okResp ? "OK" : "DIFFERS"))
        print("crash: respawn placement \(okPlace ? "OK" : "DIFFERS"); explosion: \(fxHandles)/4 entity handles + fire \(fxFire ? "yes" : "no") (ROM 4 + yes) \(okFx ? "OK" : "MISSING")")
        print("crash: live renderer: \(liveFrames) live frames between crash and respawn, \(explosionDraws) draws of explosion objects \(explosionNames.sorted()); faults \(faults)")
        let strictFx = env["RUSH_SELFTEST_CRASH_EXPLOSION"] != "0"
        if !okFx && !strictFx { print("crash: explosion not asserted (RUSH_SELFTEST_CRASH_EXPLOSION=0)") }
        let ok = okCrash && okState && okResp && okPlace && (okFx || !strictFx) && faults == 0 && liveFrames > 0
        print("crash: \(ok ? "PASS" : "FAIL")")
        return ok ? 0 : 1
    }
}
