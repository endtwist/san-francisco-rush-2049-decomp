import Foundation
import QuartzCore
import GameCoreBridge

// MARK: - gamecore session
//
// The game runs on gamecore's 8 MB RDRAM mirror. A session starts from the
// game's OWN code: power-on boot from the resources folder, the
// game's title / main menu / players / SELECT MODE screens, the SELECT TRACK +
// car-select outputs, then the game's own race load up to the first race frame
// (gcb_standalone_start; no RAM snapshot, no ROM). Then every frame runs the
// decompiled code through GameCoreBridge.gcb_step: input chain -> per-car
// update (ROM physics + ROM AI) -> race logic (clock, checkpoints, laps,
// places). Swift only feeds pads, reads state, and draws.

enum VenueKind: String { case race = "RACE", battle = "BATTLE", stunt = "STUNT", obstacle = "OBSTACLE" }

struct Venue {
    let name: String        // display name
    let key: String         // RUSH_VENUE / self-test key: track1..6, battle1..8, stunt1..4, obstacle1
    let index: Int          // the game's venue index (SELECT TRACK, s8 0x8014978C)
    let kind: VenueKind
}

/// The 19 venues in the game's own index order (0-5 tracks, 6-13 battle arenas,
/// 14-17 stunt arenas, 18 obstacle course; references/rom-and-resources.md).
let allVenues: [Venue] = (1...6).map { Venue(name: "TRACK \($0)", key: "track\($0)", index: $0 - 1, kind: .race) }
  + (1...8).map { Venue(name: "BATTLE \($0)", key: "battle\($0)", index: $0 + 5, kind: .battle) }
  + (1...4).map { Venue(name: "STUNT \($0)", key: "stunt\($0)", index: $0 + 13, kind: .stunt) }
  + [Venue(name: "OBSTACLE 1", key: "obstacle1", index: 18, kind: .obstacle)]

/// The standalone start: the request for a venue / the menus.
func standaloneRequest(venue: Int, car: Int) -> GcbStandaloneReq {
    var rq = GcbStandaloneReq(); gcb_standalone_venue(Int32(venue), Int32(car), &rq); return rq
}
func standaloneRequest(stop: Int32) -> GcbStandaloneReq {
    var rq = GcbStandaloneReq(); rq.stop = stop; return rq
}
func gcbError(_ i: GcbStandaloneInfo) -> String {
    withUnsafeBytes(of: i.error) { String(decoding: $0.prefix { $0 != 0 }, as: UTF8.self) }
}

/// ROM -> app frame. ROM world: x east, y up, z south. App: x east, y = ROM z, z up.
@inline(__always) func romToApp(_ x: Float, _ y: Float, _ z: Float) -> SIMD3<Float> { SIMD3(x, z, y) }

struct CoreCar {
    var pos: SIMD3<Float>       // app frame
    var fwd: SIMD3<Float>       // body nose axis, app frame
    var left: SIMD3<Float>      // body x axis, app frame
    var up: SIMD3<Float>        // body up axis, app frame
    var speed: Float            // ft/s
    var raw: GcbCar
}

final class GameCore {
    static let shared = GameCore()
    private(set) var venue: Venue = allVenues[0]
    private(set) var carIndex: Int = 0
    private(set) var loaded = false
    var aiEnabled = true
    private(set) var xtrackActive = false   // DEV-ONLY prototype (RUSH_XTRACK) applied to this session
    var useHandPhysics = false     // GCB_STEP_HANDPHYS: game/physics hand ports for pre_phase + integrate
    var frame = 0

    private init() {
        // gcb_init reads RUSH_BOOT once: "1" = the threaded boot path's configuration (no snapshot-path
        // hooks: hi_sp_task 0x8000DF80, gc_sound_cmd_attach). The default app run IS the boot path
        // (Game.run without RUSH_VENUE), so it gets exactly the validated RUSH_BOOT=1 configuration.
        // The snapshot-path modes keep the hooks: the RUSH_VENUE quick start (gcb_standalone_start +
        // gcb_step) and the RUSH_SELFTEST runs. An explicit RUSH_BOOT in the environment is left alone.
        let env = ProcessInfo.processInfo.environment
        if env["RUSH_BOOT"] == nil && env["RUSH_VENUE"] == nil && env["RUSH_SELFTEST"] == nil {
            setenv("RUSH_BOOT", "1", 1)
        }
        gcb_init()
        // cartridge (PI) reads of the decompiled code -> <resources>/data (MANIFEST.txt;
        // written once by tools/playable/make_resources.py): no ROM image is opened
        let nres = gcb_resources_init(ResourceFolder.url.path)
        FileHandle.standardError.write(Data((nres >= 0
            ? "[resources] data/: \(nres) cartridge ranges mapped (boot.bin + raw resources)\n"
            : "[resources] data/MANIFEST.txt missing: run tools/playable/make_resources.py \(ResourceFolder.url.path)\n").utf8))
    }

    /// Start a venue from the game's own code: power-on boot, the
    /// game's own menus driven by pad presses for this venue and car (references/front-end-screens.md
    /// sec. 10), the game's own race load; the session
    /// starts on the first race frame (pre-GO grid). car = the game's car index
    /// (0-12, the car-name table order).
    @discardableResult
    func load(venue v: Venue, car: Int) -> Bool {
        venue = v
        var rq = standaloneRequest(venue: v.index, car: max(0, min(max(romCarNames.count, 1) - 1, car)))
        var info = GcbStandaloneInfo()
        let t0 = CACurrentMediaTime()
        guard gcb_standalone_start(ResourceFolder.url.path, &rq, &info) == 0 else {
            return fail("standalone start failed for \(v.name): \(gcbError(info))")
        }
        menuStateLoaded = false
        // DEV-ONLY PROTOTYPE, not original (AppSettings.xtrack, references/arcade-and-dreamcast-editions.md): arcade TRACK8 road on TRACK 1
        xtrackActive = false
        if AppSettings.xtrack != nil && v.key == "track1" {
            if gcb_xtrack_apply(AppSettings.xtrackRoad) == 0 { xtrackActive = true; aiEnabled = false }
            else { log("[xtrack] road swap failed (\(AppSettings.xtrackRoad)); plain TRACK 1") }
        }
        carIndex = Int(gcb_car_body(Int32(gcb_player_car())))
        frame = 0
        loaded = true
        log(String(format: "[gamecore] %@: started by the game's own race load (field %u, %u game frames, state %08X, %.2f s); player car body %d (%@), cars %d, track id %d",
                   v.name, info.field, info.frames, info.state, CACurrentMediaTime() - t0, carIndex, carName(carIndex), gcb_num_cars(), gcb_track_id()))
        return true
    }

    /// Menus: the game's own main menu (references/rom-and-resources.md: power-on boot from the
    /// resources folder to the main menu, the menu song started by the game).
    /// From here the decompiled MusyX engine plays the music (gcb_audio_vi_tick
    /// per tick). Not a race: `loaded` stays false.
    private(set) var menuStateLoaded = false
    @discardableResult
    func loadMenuState() -> Bool {
        loaded = false
        var rq = standaloneRequest(stop: Int32(GCB_SA_MAINMENU))
        var info = GcbStandaloneInfo()
        guard gcb_standalone_start(ResourceFolder.url.path, &rq, &info) == 0 else {
            menuStateLoaded = false
            log("[gamecore] main menu start failed: \(gcbError(info)): menus are silent")
            return false
        }
        menuStateLoaded = true
        log(String(format: "[gamecore] main menu reached by the game's own boot (field %u, %u game frames): menu music from the decompiled MusyX engine", info.field, info.frames))
        return true
    }
    /// One VI frame of the audio side without the sim (menus).
    func audioTick() { gcb_audio_vi_tick() }

    private func fail(_ s: String) -> Bool { log("[gamecore] ERROR: \(s)"); loaded = false; return false }
    func log(_ s: String) { FileHandle.standardError.write(Data((s + "\n").utf8)) }

    func setPad(buttons: UInt16, sx: Int8, sy: Int8) { gcb_set_pad(0, buttons, sx, sy) }

    func step() {
        guard loaded else { return }
        var flags = Int32(GCB_STEP_INPUT | GCB_STEP_RACE)
        if aiEnabled { flags |= Int32(GCB_STEP_AI) }
        if useHandPhysics { flags |= Int32(GCB_STEP_HANDPHYS) }
        gcb_step(flags)
        if xtrackActive { gcb_xtrack_guard() }   // DEV-ONLY prototype: track1 respawn -> back onto the SF loop
        frame += 1
    }

    var numCars: Int { Int(gcb_num_cars()) }
    var playerIndex: Int { Int(gcb_player_car()) }

    func car(_ i: Int) -> CoreCar {
        var g = GcbCar()
        gcb_car(Int32(i), &g)
        let p = g.pos, m = g.M
        // body axis k in world = row k of the stored M (verified on 3 dumps:
        // T3 car moving +z with M = I; T2 car moving -x has row2 = (-1,0,0))
        let r0 = romToApp(m.0, m.1, m.2), r1 = romToApp(m.3, m.4, m.5), r2 = romToApp(m.6, m.7, m.8)
        return CoreCar(pos: romToApp(p.0, p.1, p.2), fwd: r2, left: r0, up: r1, speed: g.speed, raw: g)
    }

    func body(ofCar i: Int) -> Int {
        let slot = Int(gcb_rs16(0x8014A250 + UInt32(i) * 0x808 + 0x7C6))
        return Int(gcb_car_body(Int32(max(0, slot))))
    }

    func setLapsToWin(_ n: Int) { gcb_set_laps_to_win(Int32(n)) }
    var faults: Int { Int(gcb_fault_count()) }
    var lastFault: String { String(cString: gcb_last_fault()) }

}

func carName(_ i: Int) -> String { (0..<romCarNames.count).contains(i) ? romCarNames[i] : "CAR \(i)" }

/// Car names = the game's own text, read at run time (nothing compiled in):
/// the car-name pointer table at 0x80110D70 (-> strings 0x8011FA5C.., references/tracks-and-roads.md)
/// in the game's initial data section (resources folder, gcb_resource_ram_read;
/// no snapshot, the live mirror is not touched). The table ends where its
/// entries stop pointing at strings of the image data (13 cars; the next word
/// is a float).
let romCarNames: [String] = {
    let lo: UInt32 = 0x80110000, size = 0x10000
    var buf = [UInt8](repeating: 0, count: size)
    guard gcb_resource_ram_read(ResourceFolder.url.path, lo, &buf, size) == size else { return [] }
    func r32(_ a: UInt32) -> UInt32 { let o = Int(a - lo); return buf[o..<o+4].reduce(0) { $0 << 8 | UInt32($1) } }
    var out: [String] = []
    for i in 0..<64 {
        let p = r32(0x80110D70 + UInt32(i) * 4)
        guard p >= lo, p < lo + UInt32(size) else { break }
        let o = Int(p - lo)
        let s = buf[o...].prefix { $0 != 0 }.prefix(24)
        guard !s.isEmpty, s.allSatisfy({ $0 >= 0x20 && $0 < 0x7F }) else { break }
        out.append(String(decoding: s, as: UTF8.self))
    }
    return out
}()
