import XCTest
import GameCoreBridge

/// gamecore-in-the-app checks (docs/061). Every start state comes from the
/// game's own code (docs/075): power-on boot from the single resources folder
/// Rush2049-Mac/Resources, the game's menus, the game's race load
/// (gcb_standalone_start); no RAM snapshot.
final class GameCoreTests: XCTestCase {
    static let res = URL(fileURLWithPath: #filePath).deletingLastPathComponent()
        .appendingPathComponent("../../Resources").standardized.path
    static let all = Int32(GCB_STEP_INPUT | GCB_STEP_RACE | GCB_STEP_AI)
    static let venues = ["track1": 0, "track2": 1, "track3": 2, "track4": 3, "track5": 4, "track6": 5,
                         "battle1": 6, "battle2": 7, "battle3": 8, "battle4": 9, "battle5": 10, "battle6": 11, "battle7": 12, "battle8": 13,
                         "stunt1": 14, "stunt2": 15, "stunt3": 16, "stunt4": 17, "obstacle1": 18]

    override func setUp() { gcb_init(); gcb_resources_init(Self.res) }   // cartridge reads -> Resources/data

    /// the game's own start of a venue (first race frame), car c
    func load(_ name: String, car: Int32 = 0) {
        var rq = GcbStandaloneReq(); gcb_standalone_venue(Int32(Self.venues[name]!), car, &rq)
        var info = GcbStandaloneInfo()
        XCTAssertEqual(gcb_standalone_start(Self.res, &rq, &info), 0, name)
        XCTAssertEqual(info.state, 0x200000, "\(name): first race frame")
    }
    /// tick to GO (state 0x400000) with gas held
    func toGo() {
        for _ in 0..<900 where gcb_ru32(0x801174B4) & 0x400000 == 0 { gcb_set_pad(0, 0x8000, 0, 0); gcb_step(Self.all) }
        XCTAssertNotEqual(gcb_ru32(0x801174B4) & 0x400000, 0, "GO reached")
    }

    /// Every venue starts, has the player car and the expected track id.
    func testAllVenuesLoad() {
        let ids: [String: Int16] = ["track2": 24, "track3": 25, "track4": 26, "track5": 27, "track6": 33, "track1": 15]
        for v in Self.venues.keys.sorted() {
            load(v)
            XCTAssertGreaterThanOrEqual(gcb_num_cars(), 1, v)
            if let id = ids[v] { XCTAssertEqual(Int16(gcb_track_id()), id, v) }
        }
    }

    /// Track 1 car selection: the car-select outputs give the selected car body in slot 0.
    func testTrack1CarSelection() {
        for c in 0...12 {
            load("track1", car: Int32(c))
            XCTAssertEqual(Int(gcb_car_body(0)), c)
        }
    }

    /// The decompiled physics drives the player car: from the Track 1 start
    /// grid with gas held, after GO the car accelerates along the start
    /// straight (-x) and stays on the road surface (y ~ 531 ft). AI runs so
    /// the grid car ahead drives off (with AI frozen the player rams it).
    func testPlayerDrivesOnTrack1() {
        load("track1")
        var c0 = GcbCar(); gcb_car(0, &c0)
        toGo()
        for _ in 0..<240 { gcb_set_pad(0, 0x8000, 0, 0); gcb_step(Int32(GCB_STEP_INPUT | GCB_STEP_RACE | GCB_STEP_AI)) }
        var c1 = GcbCar(); gcb_car(0, &c1)
        XCTAssertLessThan(c1.pos.0, c0.pos.0 - 100, "car moved west along the start straight")
        XCTAssertGreaterThan(c1.speed, 60)
        XCTAssertEqual(c1.pos.1, c0.pos.1, accuracy: 10)
        XCTAssertEqual(Float(gcb_ru32(0x8014A250 + 0x710)), gcb_race_time() * 60, accuracy: 1.5, "frame counter = race clock x 60")
    }

    /// Full race, AI ON (the ROM sim step's AI round-robin runs): the test
    /// driver (road-graph autopilot, pad input only) runs one lap of Track 1
    /// with car 5; the ROM race logic counts the checkpoints, sets laps = 1,
    /// locks a place and records a finish time. The pre-docs/064 version ran
    /// with AI frozen (a host switch the ROM does not have); it is gone.
    func testOneLapFinishAIOn() {
        load("track1", car: 5)
        gcb_set_laps_to_win(1)
        let skipped0 = gcb_ai_skipped()
        var c = GcbCar()
        for _ in 0..<(60 * 120) {
            gcb_set_pad(0, 0x8000, gcb_autopilot_stick(4), 0)
            gcb_step(Self.all)
            gcb_car(0, &c)
            if c.finished == 1 { break }
        }
        print("one-lap AI on: finished \(c.finished) lap \(c.lap) place \(c.place) time \(c.finishTime) faults \(gcb_fault_count()) ai-skipped \(gcb_ai_skipped())")
        XCTAssertEqual(c.finished, 1)
        XCTAssertEqual(c.lap, 1)
        XCTAssertTrue((0..<6).contains(c.place))
        XCTAssertGreaterThan(c.finishTime, 60)
        XCTAssertLessThan(c.finishTime, 110)
        XCTAssertEqual(gcb_ai_skipped() - skipped0, 0, "AI switch untouched")
    }

    /// race_sim_step (0x800E6AF8, gamecore/race V3) is the per-tick driver:
    /// one gcb_step = one ROM tick (ticks 0x80143FF4 += 1, race clock = ticks
    /// x tick length 0x8002AFB8); AI cars are stepped by the ROM round-robin,
    /// so an AI car's timebase +0x710 trails the tick counter by at most the
    /// schedule period, and the player's equals it.
    func testSimStepDrivesTicks() {
        load("track2")
        toGo()
        let t0 = Int32(bitPattern: gcb_ru32(0x80143FF4))
        for _ in 0..<30 { gcb_set_pad(0, 0x8000, 0, 0); gcb_step(Self.all) }
        let t1 = Int32(bitPattern: gcb_ru32(0x80143FF4))
        XCTAssertEqual(t1 - t0, 30)
        XCTAssertEqual(gcb_race_time(), Float(t1) * gcb_rf32(0x8002AFB8), accuracy: 1e-4)
        let pl = Int(gcb_player_car())
        XCTAssertEqual(Int32(bitPattern: gcb_ru32(0x8014A250 + UInt32(pl) * 0x808 + 0x710)), t1)
        for i in 0..<Int(gcb_num_cars()) where i != pl {
            let f = Int32(bitPattern: gcb_ru32(0x8014A250 + UInt32(i) * 0x808 + 0x710))
            XCTAssertLessThanOrEqual(t1 - f, 3, "AI car \(i) stepped by the round-robin")
        }
    }

    /// Audio (docs/061 P5): gcb_step drives the decompiled MusyX engine once per
    /// tick (gc_audio_vi_tick). Menus: the main-menu image plays the menu song
    /// (tasks every frame, non-silent output, no guarded fault). Race: the
    /// engine keeps posting a task every frame on the start image, no fault.
    func testAudioDrivenPerTick() throws {
        gcb_audio_init(48000, 1)
        XCTAssertGreaterThanOrEqual(gcb_resources_init(Self.res), 2, "Resources/data: sample bank + boot ipl3 sections")
        var rq = GcbStandaloneReq(); rq.stop = Int32(GCB_SA_MAINMENU)
        var info = GcbStandaloneInfo()
        XCTAssertEqual(gcb_standalone_start(Self.res, &rq, &info), 0, "the game's main menu")
        let t0 = gcb_audio_tasks(), f0 = gcb_audio_faults()
        var buf = [Float](repeating: 0, count: 2 * 4096)
        var peak: Float = 0, frames = 0
        for _ in 0..<120 {
            gcb_audio_vi_tick()
            while true { let n = Int(gcb_audio_render(&buf, 4096)); frames += n; for i in 0..<(2 * n) { peak = max(peak, abs(buf[i])) }; if n < 4096 { break } }
        }
        XCTAssertGreaterThanOrEqual(gcb_audio_tasks() - t0, 119, "one audio task per VI frame")
        XCTAssertGreaterThan(frames, 120 * 790, "48 kHz frames queued (800 per VI frame)")
        XCTAssertGreaterThan(peak, 0.01, "menu music is not silent")
        XCTAssertEqual(gcb_audio_faults(), f0)
        load("track2")
        let t1 = gcb_audio_tasks()
        for _ in 0..<60 { gcb_step(Self.all) }
        XCTAssertEqual(gcb_audio_faults(), f0, "no guarded fault in the race audio ticks")
        // the live gfx task is completed by the host (scheduler + RCP), so the scheduler
        // queue never fills and the audio thread posts its task every frame
        XCTAssertGreaterThanOrEqual(gcb_audio_tasks() - t1, 59, "race music: one audio task per VI frame")
    }

    /// HLE renderer feed, CAPTURED mode (live off): the start image's
    /// VI-displayed task is interpreted and packed ("RDLF" blob for RenderHLE);
    /// unchanged content is not rebuilt (probe hash).
    func testHLECapturedFrame() {
        gcb_live_enable(0)
        defer { gcb_live_enable(1) }
        load("track2")
        var h: UInt64 = 0, task: UInt32 = 0, src: Int32 = 0, len = 0
        let n = gcb_hle_frame(&h, &task, &src, &len)
        XCTAssertGreaterThan(n, 50, "draws (the frame the VI shows at the first race frame: 76 on Track 2)")
        XCTAssertEqual(src, 2, "VI-displayed task of the captured image")
        XCTAssertGreaterThan(len, 100_000, "packed RDLF frame built")
        let h1 = h, task1 = task
        for _ in 0..<10 { gcb_step(Self.all) }
        XCTAssertEqual(gcb_hle_frame(&h, &task, &src, &len), n, "same draw count")
        XCTAssertEqual(task, task1, "same VI-displayed task")
        XCTAssertEqual(h, h1, "captured frame: content unchanged by ticks")
        XCTAssertEqual(len, 0, "unchanged content is not rebuilt")
    }

    /// HLE LIVE (docs/065 sec. 16): gcb_step runs the game's own per-frame
    /// gfx-task build once per game frame (every 2nd tick); every build is a
    /// new frame (race clock in the HUD list advances), no faults, and the
    /// interpreter stays fast on every frame (TMEM-bounded loads).
    func testHLELiveFrames() {
        gcb_live_enable(1)
        load("track2")
        var h: UInt64 = 0, task: UInt32 = 0, src: Int32 = 0, len = 0
        var hashes = Set<UInt64>()
        let t0 = Date()
        for i in 0..<40 {
            gcb_set_pad(0, 0x8000, 0, 0)
            gcb_step(Self.all)
            if i % 2 == 1 {
                XCTAssertGreaterThan(gcb_hle_frame(&h, &task, &src, &len), 100, "draws, tick \(i)")
                XCTAssertEqual(src, 1, "live task")
                hashes.insert(h)
            }
        }
        var li = GcbLiveInfo(); gcb_live_info(&li)
        XCTAssertEqual(li.frames, 20, "one build per game frame")
        XCTAssertEqual(li.faults, 0)
        XCTAssertGreaterThanOrEqual(hashes.count, 15, "frames change as the game runs")
        XCTAssertLessThan(Date().timeIntervalSince(t0), 20, "20 live builds + interpretations")
    }

    /// Draw-time HLE interpolation (docs/065 sec. 17): consecutive live frames,
    /// t = 1 == frame N+1's packed vertices, t = 0 == frame N on identical
    /// geometry, blending never touches the mirror; one frame sync per game frame.
    func testHLEInterpolationEndpoints() {
        gcb_live_enable(1)
        load("track2")
        var prev: UnsafeMutableRawPointer? = nil
        var pairs = 0, t0v = 0
        let fs0 = gcb_framesync_calls()
        for i in 0..<24 {
            gcb_set_pad(0, 0x8000, 0, 0)
            gcb_step(Self.all)
            guard i % 2 == 1 else { continue }
            var h: UInt64 = 0, task: UInt32 = 0, src: Int32 = 0
            XCTAssertGreaterThan(gcb_hle_probe(&h, &task, &src), 100)
            var blob: UnsafeMutablePointer<UInt8>? = nil; var len = 0; var bh: UnsafeMutableRawPointer? = nil
            _ = gcb_hle_build_ex(gcb_hle_snapshot(), task, &blob, &len, &bh)
            if let p = prev, let c = bh, let b = blob {
                let before = gcb_mirror_hash()
                var st = GcbBlendStats(); gcb_hle_blend_match(p, c, &st)
                var ck = GcbBlendCheck()
                let ov = Int(UnsafeRawPointer(b).load(fromByteOffset: 52, as: UInt32.self))
                gcb_hle_blend_check(p, c, b + ov, &ck)
                XCTAssertEqual(ck.t1_diff, 0, "t=1 == frame N+1")
                XCTAssertEqual(ck.t0_diff, 0, "t=0 == frame N")
                XCTAssertEqual(ck.mid_nonfinite, 0)
                XCTAssertEqual(gcb_mirror_hash(), before, "blending never touches game memory")
                XCTAssertGreaterThan(st.by_identity, st.xforms / 2)
                pairs += 1; t0v += Int(ck.t0_verts)
            }
            gcb_hle_free(blob)
            if let p = prev { gcb_hle_blend_free(p) }
            prev = bh
        }
        if let p = prev { gcb_hle_blend_free(p) }
        XCTAssertEqual(pairs, 11)
        XCTAssertGreaterThan(t0v, 1000)
        XCTAssertEqual(gcb_framesync_calls() - fs0, 12, "ROM frame sync 0x800C9AE0 once per game frame")
    }

    /// Steering through the ROM input chain turns the car: from GO, 90 ticks of
    /// gas, then 60 ticks of gas + stick right; the heading (body nose axis = row 2
    /// of M) turns by more than 10 degrees, a run without the stick by less than 2.
    func testSteeringTurnsCar() {
        func heading(_ steer: Int8) -> (Float, Float) {
            load("track2")
            toGo()
            for _ in 0..<90 { gcb_set_pad(0, 0x8000, 0, 0); gcb_step(Int32(GCB_STEP_INPUT | GCB_STEP_RACE)) }
            var a = GcbCar(); gcb_car(0, &a)
            for _ in 0..<60 { gcb_set_pad(0, 0x8000, steer, 0); gcb_step(Int32(GCB_STEP_INPUT | GCB_STEP_RACE)) }
            var b = GcbCar(); gcb_car(0, &b)
            let d = max(-1, min(1, a.M.6 * b.M.6 + a.M.7 * b.M.7 + a.M.8 * b.M.8))
            return (acos(d) * 180 / .pi, b.steer)
        }
        let (turned, steer) = heading(80), (straight, _) = heading(0)
        XCTAssertGreaterThan(turned, 10, "heading change with the stick (deg)")
        XCTAssertLessThan(straight, 2, "heading change without the stick (deg)")
        XCTAssertGreaterThan(steer, 0.5)
    }

    /// Hand ports (gamecore/physics car_pre_phase + car_integrate) and the
    /// wave-1 ports of the same ROM functions give the same trajectory.
    func testHandPhysicsMatchesPortedPhysics() {
        func run(_ hand: Bool) -> [Float] {
            load("track3")
            var out: [Float] = []
            for _ in 0..<180 {
                gcb_set_pad(0, 0x8000, 20, 0)
                gcb_step(Int32(GCB_STEP_INPUT | GCB_STEP_RACE) | (hand ? Int32(GCB_STEP_HANDPHYS) : 0))
                var c = GcbCar(); gcb_car(0, &c); out += [c.pos.0, c.pos.1, c.pos.2]
            }
            return out
        }
        let a = run(false), b = run(true)
        XCTAssertEqual(a, b, "bit-identical trajectory")
    }

    /// Race logic: the race clock advances 1/60 s per step and HUD text comes out.
    func testRaceClockAndHud() {
        load("track2")
        toGo()
        let t0 = gcb_race_time()
        for _ in 0..<60 { gcb_set_pad(0, 0x8000, 0, 0); gcb_step(Int32(GCB_STEP_INPUT | GCB_STEP_RACE)) }
        XCTAssertEqual(gcb_race_time() - t0, 1.0, accuracy: 0.001)
        var buf = [GcbText](repeating: GcbText(), count: 64)
        XCTAssertGreaterThan(gcb_hud_text(&buf, 64), 8)
        var mm = [UInt8](repeating: 0, count: 128 * 128); var sz: Int32 = 0
        XCTAssertEqual(gcb_hud_minimap(&mm, Int32(mm.count), &sz), 64)
    }
}
