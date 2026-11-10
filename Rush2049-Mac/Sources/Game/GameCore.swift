import Foundation
import GameCoreBridge

// MARK: - gamecore session (docs/061)
//
// The game runs on gamecore's 8 MB RDRAM mirror. A session starts from an
// in-race RDRAM image captured from the real ROM (Resources/snap_*.gz, see
// scripts/make_snapshots.sh for provenance) and then every frame runs the
// decompiled code through GameCoreBridge.gcb_step: input chain -> per-car
// update (ROM physics + ROM AI) -> race logic (clock, checkpoints, laps,
// places). Swift only feeds pads, reads state, and draws.

enum VenueKind: String { case race = "RACE", battle = "BATTLE", stunt = "STUNT", obstacle = "OBSTACLE" }

struct Venue {
    let name: String        // display name
    let mesh: String        // <mesh>_mesh.json + <mesh>_textures.json
    let snapshot: String    // snap_<snapshot>.gz
    let kind: VenueKind
    let note: String        // provenance of the start state
}

let allVenues: [Venue] = [
    Venue(name: "TRACK 1", mesh: "track1", snapshot: "t1_car00", kind: .race, note: "start grid, pre-GO (docs/050 car_NN_race)"),
    Venue(name: "TRACK 2", mesh: "track2", snapshot: "track2", kind: .race, note: "in race t=13.1s (docs/050)"),
    Venue(name: "TRACK 3", mesh: "track3", snapshot: "track3", kind: .race, note: "in race t=12.9s (docs/050)"),
    Venue(name: "TRACK 4", mesh: "track4", snapshot: "track4", kind: .race, note: "in race t=11.4s (rdram_T4)"),
    Venue(name: "TRACK 5", mesh: "track5", snapshot: "track5", kind: .race, note: "in race t=13.1s (docs/050)"),
    Venue(name: "TRACK 6", mesh: "track6", snapshot: "track6", kind: .race, note: "in race t=13.2s (docs/050)"),
] + (1...8).map { Venue(name: "BATTLE \($0)", mesh: "battle\($0)", snapshot: "battle\($0)", kind: .battle, note: "battle t=13s (docs/050)") }
  + (1...4).map { Venue(name: "STUNT \($0)", mesh: "stunt\($0)", snapshot: "stunt\($0)", kind: .stunt, note: "stunt t=0.5s (docs/053)") }
  + [Venue(name: "OBSTACLE 1", mesh: "obstacle1", snapshot: "obstacle1", kind: .obstacle, note: "t=0.7s (docs/053)")]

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
    var useHandPhysics = false     // GCB_STEP_HANDPHYS: gamecore/physics hand ports for pre_phase + integrate
    var frame = 0

    private init() {
        gcb_init()
        // cartridge (PI) reads of the decompiled code -> <resources>/data (MANIFEST.txt;
        // written once by tools/playable/make_resources.py): no ROM image is opened
        let nres = gcb_resources_init(ResourceFolder.url.path)
        FileHandle.standardError.write(Data((nres >= 0
            ? "[resources] data/: \(nres) cartridge ranges mapped (boot.bin + raw resources)\n"
            : "[resources] data/MANIFEST.txt missing: run tools/playable/make_resources.py \(ResourceFolder.url.path)\n").utf8))
        // char widths for the HUD text sink: ROM font metrics (big: ids 1/4, small: 12)
        let f = ROMFont.shared; f.loadIfNeeded()
        for (id, small) in [(1, false), (4, false), (12, true), (2, true)] {
            var w = [Int32](repeating: 8, count: 128)
            for c in 32..<127 { w[c] = Int32(f.width(of: String(UnicodeScalar(UInt8(c))), small: small).rounded()) }
            gcb_set_char_widths(Int32(id), w)
        }
    }

    /// Start-state images live in <resources>/start (ResourceFolder).
    static func resourceURL(_ name: String, _ ext: String) -> URL? { ResourceFolder.file("start", "\(name).\(ext)") }

    /// Load a venue's start state. On Track 1 every car has its own captured
    /// start grid (car index 0..12); other venues run the car that was
    /// captured there (gcb_car_body(0) tells which).
    @discardableResult
    func load(venue v: Venue, car: Int) -> Bool {
        venue = v
        var ok = false
        if v.mesh == "track1" {
            let c = max(0, min(12, car))
            guard let base = Self.resourceURL("snap_t1_car00", "gz") else { return fail("snap_t1_car00.gz missing") }
            if c == 0 {
                ok = gcb_load_snapshot(base.path) == 8 * 1024 * 1024
            } else if let x = Self.resourceURL(String(format: "snap_t1_car%02d.xor", c), "gz") {
                ok = gcb_load_snapshot_xor(base.path, x.path) == 8 * 1024 * 1024
            }
        } else if let u = Self.resourceURL("snap_\(v.snapshot)", "gz") {
            ok = gcb_load_snapshot(u.path) == 8 * 1024 * 1024
        }
        if !ok { return fail("snapshot load failed for \(v.name)") }
        menuStateLoaded = false
        carIndex = Int(gcb_car_body(Int32(gcb_player_car())))
        frame = 0
        loaded = true
        log("[gamecore] \(v.name): \(v.note); player car body \(carIndex) (\(carName(carIndex))), cars \(gcb_num_cars()), track id \(gcb_track_id())")
        return true
    }

    /// Menus: the main-menu RDRAM image with the menu song playing
    /// (Resources/start/snap_menu_music.gz, docs/061 P5). From here the
    /// decompiled MusyX engine plays the music (gcb_audio_vi_tick per tick).
    /// Not a race: `loaded` stays false.
    private(set) var menuStateLoaded = false
    @discardableResult
    func loadMenuState() -> Bool {
        loaded = false
        guard let u = Self.resourceURL("snap_menu_music", "gz"), gcb_load_snapshot(u.path) == 8 * 1024 * 1024 else {
            menuStateLoaded = false
            log("[gamecore] menu state snap_menu_music.gz missing: menus are silent (scripts/make_snapshots.sh)")
            return false
        }
        menuStateLoaded = true
        log("[gamecore] menu state loaded (main menu, song 6): menu music from the decompiled MusyX engine")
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

    var raceTime: Float { gcb_race_time() }
    var lapsToWin: Int { Int(gcb_laps_to_win()) }
    func setLapsToWin(_ n: Int) { gcb_set_laps_to_win(Int32(n)) }
    var faults: Int { Int(gcb_fault_count()) }
    var lastFault: String { String(cString: gcb_last_fault()) }

    func hudText() -> [GcbText] {
        var buf = [GcbText](repeating: GcbText(), count: 64)
        let n = Int(gcb_hud_text(&buf, 64))
        return Array(buf.prefix(n))
    }

    func minimap() -> (size: Int, pix: [UInt8])? {
        var buf = [UInt8](repeating: 0, count: 128 * 128)
        var size: Int32 = 0
        let r = gcb_hud_minimap(&buf, Int32(buf.count), &size)
        guard r > 0 else { return nil }
        return (Int(size), Array(buf.prefix(Int(size * size))))
    }

    func minimapProject(romX: Float, romZ: Float, size: Int) -> CGPoint? {
        var c: Float = 0, r: Float = 0
        guard gcb_minimap_project(romX, romZ, Int32(size), &c, &r) != 0 else { return nil }
        return CGPoint(x: CGFloat(c), y: CGFloat(r))
    }
}

func carName(_ i: Int) -> String { (0..<romCarNames.count).contains(i) ? romCarNames[i] : "CAR \(i)" }

/// Car names = the game's own text, read at run time (nothing compiled in):
/// the ROM's car-name pointer table at 0x80110D70 (-> strings 0x8011FA5C..,
/// docs/050) in the Track 1 start image Resources/start/snap_t1_car00.gz,
/// one entry per Track 1 car start state present (snap_t1_car00 + carNN.xor).
/// The live mirror is not touched (gcb_snapshot_read).
let romCarNames: [String] = {
    guard let base = GameCore.resourceURL("snap_t1_car00", "gz") else { return [] }
    var n = 1
    while GameCore.resourceURL(String(format: "snap_t1_car%02d.xor", n), "gz") != nil { n += 1 }
    let lo: UInt32 = 0x80110000, size = 0x10000
    var buf = [UInt8](repeating: 0, count: size)
    guard gcb_snapshot_read(base.path, lo, &buf, size) == size else { return [] }
    func r32(_ a: UInt32) -> UInt32 { let o = Int(a - lo); return buf[o..<o+4].reduce(0) { $0 << 8 | UInt32($1) } }
    return (0..<n).compactMap { i in
        let p = r32(0x80110D70 + UInt32(i) * 4)
        guard p >= lo, p < lo + UInt32(size) else { return nil }
        let o = Int(p - lo)
        return String(decoding: buf[o...].prefix { $0 != 0 }.prefix(24), as: UTF8.self)
    }
}()
