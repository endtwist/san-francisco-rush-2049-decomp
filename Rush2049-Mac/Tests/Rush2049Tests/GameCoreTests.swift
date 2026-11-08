import XCTest
import GameCoreBridge

/// gamecore-in-the-app checks (docs/061). Start states come from the single
/// resources folder, Rush2049-Mac/Resources/start (scripts/make_snapshots.sh).
final class GameCoreTests: XCTestCase {
    static let res = URL(fileURLWithPath: #filePath).deletingLastPathComponent()
        .appendingPathComponent("../../Resources/start").standardized.path
    static let all = Int32(GCB_STEP_INPUT | GCB_STEP_RACE | GCB_STEP_AI)

    override func setUp() { gcb_init() }

    func load(_ name: String) {
        XCTAssertEqual(gcb_load_snapshot("\(Self.res)/snap_\(name).gz"), 8 * 1024 * 1024, name)
    }

    /// Every venue snapshot loads, has the player car and the expected track id.
    func testAllVenuesLoad() {
        let ids: [String: Int16] = ["track2": 24, "track3": 25, "track4": 26, "track5": 27, "track6": 33, "t1_car00": 15]
        for v in ["t1_car00", "track2", "track3", "track4", "track5", "track6",
                  "battle1", "battle2", "battle3", "battle4", "battle5", "battle6", "battle7", "battle8",
                  "stunt1", "stunt2", "stunt3", "stunt4", "obstacle1"] {
            load(v)
            XCTAssertGreaterThanOrEqual(gcb_num_cars(), 1, v)
            if let id = ids[v] { XCTAssertEqual(Int16(gcb_track_id()), id, v) }
        }
    }

    /// Track 1 car variants: XOR images give the selected car body in slot 0.
    func testTrack1CarSelection() {
        for c in 1...12 {
            let x = String(format: "\(Self.res)/snap_t1_car%02d.xor.gz", c)
            XCTAssertEqual(gcb_load_snapshot_xor("\(Self.res)/snap_t1_car00.gz", x), 8 * 1024 * 1024)
            XCTAssertEqual(Int(gcb_car_body(0)), c)
        }
    }

    /// The decompiled physics drives the player car: from the Track 1 start
    /// grid with gas held, after GO the car accelerates along the start
    /// straight (-x) and stays on the road surface (y ~ 531 ft). AI runs so
    /// the grid car ahead drives off (with AI frozen the player rams it).
    func testPlayerDrivesOnTrack1() {
        load("t1_car00")
        var c0 = GcbCar(); gcb_car(0, &c0)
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
        XCTAssertEqual(gcb_load_snapshot_xor("\(Self.res)/snap_t1_car00.gz", "\(Self.res)/snap_t1_car05.xor.gz"), 8 * 1024 * 1024)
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

    /// Audio bridge (docs/063 sec. 5) is linked and renders. No audio task is
    /// submitted by any ported code yet (MusyX engine not native): silence.
    func testAudioBridgeLinkedAndSilent() {
        load("track2")
        gcb_audio_init(48000, 1)
        for _ in 0..<60 { gcb_step(Self.all) }
        var buf = [Float](repeating: 1, count: 2 * 512)
        XCTAssertEqual(gcb_audio_render(&buf, 512), 0, "no frames queued")
        XCTAssertEqual(buf.max(), 0)
        XCTAssertEqual(gcb_audio_tasks(), 0, "no audio task reached the RSP hook")
        XCTAssertGreaterThanOrEqual(gcb_audio_underruns(), 512)
    }

    /// HLE renderer feed (docs/065 phase 2): the captured frame DL is
    /// interpreted and packed ("RDLF" blob for RenderHLE); unchanged content
    /// is not rebuilt (probe hash).
    func testHLEFrameFromMirror() {
        load("track2")
        var h: UInt64 = 0, task: UInt32 = 0, src: Int32 = 0, len = 0
        let n = gcb_hle_frame(&h, &task, &src, &len)
        XCTAssertGreaterThan(n, 100, "draws")
        XCTAssertEqual(src, 2, "VI-displayed task (no ported code submits gfx tasks)")
        XCTAssertGreaterThan(len, 100_000, "packed RDLF frame built")
        let h1 = h, task1 = task
        // DL builders not ported: the HLE source is the captured frame (the RDRAM
        // image as loaded), not the live mirror, whose stale command stream would
        // point at buffers ported per-frame code has since rewritten.
        for _ in 0..<10 { gcb_step(Self.all) }
        XCTAssertEqual(gcb_hle_frame(&h, &task, &src, &len), n, "same draw count")
        XCTAssertEqual(task, task1, "same VI-displayed task")
        XCTAssertEqual(h, h1, "captured frame: content unchanged by ticks")
        XCTAssertEqual(len, 0, "unchanged content is not rebuilt")
    }

    /// Steering through the ROM input chain turns the car.
    func testSteeringTurnsCar() {
        load("track2")
        for f in 0..<120 { gcb_set_pad(0, 0x8000, f > 30 ? 80 : 0, 0); gcb_step(Int32(GCB_STEP_INPUT | GCB_STEP_RACE)) }
        var c = GcbCar(); gcb_car(0, &c)
        XCTAssertGreaterThan(abs(c.vel.2), 10, "lateral (z) velocity after steering")
        XCTAssertGreaterThan(c.steer, 0.5)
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
        let t0 = gcb_race_time()
        for _ in 0..<60 { gcb_set_pad(0, 0x8000, 0, 0); gcb_step(Int32(GCB_STEP_INPUT | GCB_STEP_RACE)) }
        XCTAssertEqual(gcb_race_time() - t0, 1.0, accuracy: 0.001)
        var buf = [GcbText](repeating: GcbText(), count: 64)
        XCTAssertGreaterThan(gcb_hud_text(&buf, 64), 8)
        var mm = [UInt8](repeating: 0, count: 128 * 128); var sz: Int32 = 0
        XCTAssertEqual(gcb_hud_minimap(&mm, Int32(mm.count), &sz), 64)
    }
}
