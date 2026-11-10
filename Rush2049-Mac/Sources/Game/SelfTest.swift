import Foundation
import GameCoreBridge
import simd
import QuartzCore
import Metal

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

// MARK: - RUSH_SELFTEST=interp: render interpolation (Interp.swift, presentation only)
//
// Real ticks on the Track 2 start image (AI on, full gas): every car's pose is
// recorded after each tick exactly as Game.updateRace does. Checks:
//   1. update cadence seen in the mirror: the player changes every tick, each
//      AI car every 2nd tick (race_sim_step round-robin with double dt);
//   2. blend endpoints: f = 0 gives the previous update's pose, f -> 1 the newest
//      (player: T = t1 + frac; AI: over its own 2-tick interval);
//   3. mid-interval positions lie on the segment between the two updates and
//      orientation stays orthonormal;
//   4. nothing is written back: the mirror is byte-identical with and without
//      querying interpolated poses (run twice, compare final car states).
extension SelfTest {
    static func interp() -> Int32 {
        let core = GameCore.shared
        var runNo = 0
        func run(query: Bool) -> (ok: Bool, final: [SIMD3<Float>], hashes: [UInt64], log: String) {
            runNo += 1
            guard core.load(venue: allVenues[1], car: 0) else { return (false, [], [], "load failed") }
            var hashes: [UInt64] = [gcb_mirror_hash()]
            core.aiEnabled = true
            let ip = PoseInterpolator()
            var lastChange = [Int: [Int]]()
            var ok = true, log = ""
            func rec() {
                for i in 0..<core.numCars {
                    let c = core.car(i)
                    ip.record(i, PoseSample(pos: c.pos, fwd: c.fwd, left: c.left, up: c.up), tick: Double(core.frame))
                }
            }
            rec()
            var prevPos = (0..<core.numCars).map { core.car($0).pos }
            for _ in 0..<120 {
                core.setPad(buttons: N64Button.A, sx: 0, sy: 0); core.step(); rec()
                for i in 0..<core.numCars {
                    let p = core.car(i).pos
                    if p != prevPos[i] { lastChange[i, default: []].append(core.frame) }
                    prevPos[i] = p
                }
                if query {
                    for i in 0..<core.numCars {
                        let cur = core.car(i)
                        let T1 = Double(core.frame)
                        guard let a = ip.pose(i, at: T1 + 1e-9), let b = ip.pose(i, at: T1 + 100) else { continue }
                        // f -> 1 far ahead: newest pose exactly
                        if b.pos != cur.pos { ok = false; log += "car \(i): f=1 pose != mirror\n" }
                        // mid-interval: on the segment, orthonormal axes
                        if let m = ip.pose(i, at: T1 + 0.5) {
                            let d1 = simd_length(m.pos - a.pos) + simd_length(b.pos - m.pos), d0 = simd_length(b.pos - a.pos)
                            if abs(d1 - d0) > 1e-3 * max(1, d0) { ok = false; log += "car \(i): mid not on segment\n" }
                            let o = abs(simd_dot(m.fwd, m.left)) + abs(simd_dot(m.fwd, m.up)) + abs(simd_length(m.fwd) - 1)
                            if o > 1e-3 { ok = false; log += "car \(i): axes not orthonormal (\(o))\n" }
                        }
                    }
                }
                hashes.append(gcb_mirror_hash())   // all 8 MB after the tick (and after any queries)
                if let d = ProcessInfo.processInfo.environment["RUSH_SELFTEST_DUMPDIR"], hashes.count <= 3 {
                    gcb_save_snapshot("\(d)/interp_q\(query ? 1 : 0)_r\(runNo)_t\(hashes.count - 1).bin")
                }
            }
            let pi = core.playerIndex
            for (i, ticks) in lastChange.sorted(by: { $0.key < $1.key }) {
                let gaps = zip(ticks.dropFirst(), ticks).map { $0 - $1 }
                let hist = Dictionary(grouping: gaps, by: { $0 }).mapValues { $0.count }
                log += "car \(i)\(i == pi ? " (player)" : ""): \(ticks.count) updates, tick gaps \(hist.sorted { $0.key < $1.key })\n"
                // player: every tick; AI: every 2nd tick (round-robin, double dt)
                let want = i == pi ? 1 : 2
                if gaps.count > 10 && (hist[want] ?? 0) < gaps.count * 8 / 10 { ok = false; log += "  unexpected cadence (want \(want))\n" }
            }
            return (ok, (0..<core.numCars).map { core.car($0).pos }, hashes, log)
        }
        // control: the same run without queries twice must already agree (run-to-run determinism)
        let a = run(query: true), b = run(query: false), c = run(query: false)
        let determ = b.hashes == c.hashes
        if !determ { print("interp: CONTROL failed: two identical runs without queries differ (first after tick \(zip(b.hashes, c.hashes).enumerated().first { $0.element.0 != $0.element.1 }?.offset ?? -1))") }
        // presentation only: the whole 8 MB mirror is byte-identical (FNV-1a 64 of
        // every byte) after every one of the 120 ticks, with and without queries
        let firstDiff = zip(a.hashes, b.hashes).enumerated().first { $0.element.0 != $0.element.1 }?.offset
        let pure = a.hashes.count == b.hashes.count && a.hashes.count == 121 && firstDiff == nil && a.final == b.final
        print(a.log, terminator: "")
        print("interp: blend checks \(a.ok ? "ok" : "FAILED"); presentation only (all 8 MB of the mirror identical with/without queries after each of \(a.hashes.count - 1) ticks): \(pure)\(firstDiff.map { " (first difference after tick \($0))" } ?? "")")
        return a.ok && b.ok && pure && determ ? 0 : 1
    }
}

// MARK: - RUSH_SELFTEST=audio: menu music from the decompiled MusyX engine (docs/061 P5)
//
// Exactly the app's path, headless: the resources folder (gcb_resources_init:
// sample bank = data/009.bin, no ROM image), the main-menu start image
// (GameCore.loadMenuState -> snap_menu_music.gz = dumps/musyx/rec/menuwav/
// rdram_f02400), then per VI frame gcb_audio_vi_tick() and the 48 kHz ring
// drained as tools/audio/native does. Writes $RUSH_SELFTEST_OUT (default
// /tmp/rush_selftest_audio48.wav). With RUSH_AUDIO_REF=<native48.wav of
// tools/audio/native/prove.sh, same frame count> the two must be identical
// sample for sample. Frames: RUSH_SELFTEST_FRAMES (default 2400 = 40 s).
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

// MARK: - RUSH_SELFTEST=walls: cars stop at walls (0x800C5644 face contact, docs/067 sec. 10)
//
// The docs/067 end-to-end run inside the app: start image, AI on, full throttle,
// 900 ticks (stunt 1: stick +50 from tick 200). Asserted per venue: the tick-880
// position equals docs/067 sec. 10's "port t=880" column within 0.01 per axis
// (the table prints 2 decimals: 0.005 rounding + margin) and the player stays
// inside the venue (y above the -199.5 bay floor every car fell to while
// 0x800C5644 was a stub).
extension SelfTest {
    static func walls() -> Int32 {
        let core = GameCore.shared
        let cases: [(String, Int, Int8, SIMD3<Float>)] = [
            ("battle1", 0, 0, SIMD3(-520.37, -13.73, 231.39)), ("battle4", 0, 0, SIMD3(365.98, -10.80, -445.70)),
            ("obstacle1", 0, 0, SIMD3(5252.15, 160.65, -3731.08)), ("stunt1", 200, 50, SIMD3(750.53, 0.52, -387.26)),
            ("track2", 0, 0, SIMD3(1706.22, 150.52, -2699.61))]
        var ok = true
        print("venue      tick-880 position (ROM x, y, z)      speed faults | docs/067 port t=880")
        for (name, after, sx, ref) in cases {
            guard let v = allVenues.first(where: { $0.mesh == name }), core.load(venue: v, car: 0) else { print("\(name): load failed"); ok = false; continue }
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
            ok = ok && inside && atRef
            print(String(format: "%@ (%9.2f, %8.2f, %9.2f) %6.1f %5d | (%.2f, %.2f, %.2f) max dev %.4f %@  %@", name.padding(toLength: 10, withPad: " ", startingAt: 0) as NSString,
                         at880.pos.0, at880.pos.1, at880.pos.2, at880.speed, core.faults - f0, ref.x, ref.y, ref.z, dev,
                         atRef ? "== docs/067" : "DIFFERS from docs/067",
                         inside ? "inside (min y \(String(format: "%.1f", minY)))" : "FELL OUT (min y \(minY))"))
        }
        return ok ? 0 : 1
    }
}

// MARK: - RUSH_SELFTEST=framesync: the ROM frame sync 0x800C9AE0 in gcb_step (docs/061 P6, docs/073 sec. 8)
//
// Track 2 start image, AI on, full gas, 600 ticks (300 game frames), HLE live on.
// Per game frame gcb_step runs the frame sync 0x800C9AE0 (ROM port) with the main
// thread played around its blocking wait. Checks after every tick:
//   - the G_SETTILESIZE word at 0x803417E0 (Track 2 texture scroll record, docs/073
//     sec. 8) keeps its opcode byte 0xF2 (the stray F3 carry needed the raw tick
//     count in the field delta 0x8002EB98);
//   - after each game frame viUpdateTime's field delta is 2 (osScDeltaTime / seconds per field);
//   - one frame sync and one served blocking wait per game frame, every live
//     frame built and ended, 0 faults.
// With GCB_NO_FRAMESYNC=1 (dev switch: no frame sync at all) the same run must
// show the stray word (RUSH_SELFTEST_EXPECT_STRAY=1 inverts the verdict): the
// check discriminates.
extension SelfTest {
    static func framesync() -> Int32 {
        let env = ProcessInfo.processInfo.environment
        let expectStray = env["RUSH_SELFTEST_EXPECT_STRAY"] == "1"
        let core = GameCore.shared
        guard let v = allVenues.first(where: { $0.mesh == "track2" }), core.load(venue: v, car: 0) else { print("framesync: load failed"); return 2 }
        gcb_live_enable(1)
        core.aiEnabled = true
        let a = UInt32(0x803417E0)
        let w0 = gcb_ru32(a)
        let fs0 = gcb_framesync_calls(), bl0 = gcb_framesync_blocks(), f0 = core.faults
        var li0 = GcbLiveInfo(); gcb_live_info(&li0)
        var stray = 0, firstStray = -1, badDelta = 0, deltas = [UInt32: Int]()
        for t in 1...600 {
            core.setPad(buttons: N64Button.A, sx: 0, sy: 0); core.step()
            let w = gcb_ru32(a)
            if w >> 24 != 0xF2 { stray += 1; if firstStray < 0 { firstStray = t; print(String(format: "framesync: tick %d: word at %08X = %08X (opcode byte %02X)", t, a, w, w >> 24)) } }
            // viUpdateTime's field delta, as osScDeltaTime 0x8002EB94 / seconds per field 0x8002AFB8 (0x8002EB98
            // itself is overwritten with the raw counter by the frame end 0x800EDACC, as in the ROM)
            if t % 2 == 0 {
                let d = UInt32((gcb_rf32(0x8002EB94) / gcb_rf32(0x8002AFB8)).rounded())
                deltas[d, default: 0] += 1; if d != 2 && t > 2 { badDelta += 1 }   // first frame: the start image's own last-tick phase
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
        let ok = stray == 0 && badDelta == 0 && fs == 300 && bl == 300 && frames >= 299 && li.faults == 0 && faults == 0
        return ok ? 0 : 1
    }
}

// MARK: - RUSH_SELFTEST=hleinterp: draw-time HLE interpolation (docs/065 sec. 17, docs/061 P6)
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
            guard let v = allVenues.first(where: { $0.mesh == name }) else { print("hleinterp: no venue \(name)"); return 2 }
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
