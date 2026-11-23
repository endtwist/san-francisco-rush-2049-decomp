import Foundation
import QuartzCore
import GameCoreBridge

// MARK: - gamecore session
//
// The game runs on its own native state. A session starts from the game's OWN code: power-on boot from the resources folder, the game's
// title / main menu / players / SELECT MODE screens, the SELECT TRACK + car-select outputs, then the game's own race load
// (gcb_boot_start on a host thread, one VI field per tick; the developer quick start makes the menu choices by pad presses,
// gcb_boot_quickstart). No RAM snapshot, no ROM. Swift only feeds pads, reads state, and draws.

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
    /// the HOST dev switch "AI off" (H key / RUSH_AI=0): car updates of cars that are not human are skipped while it is off
    var aiEnabled = true { didSet { gcb_set_ai_enabled(aiEnabled ? 1 : 0) } }

    private init() {
        gcb_init()
        // cartridge (PI) reads of the decompiled code -> <resources>/data (MANIFEST.txt;
        // written once by tools/playable/make_resources.py): no ROM image is opened
        let nres = gcb_resources_init(ResourceFolder.url.path)
        FileHandle.standardError.write(Data((nres >= 0
            ? "[resources] data/: \(nres) cartridge ranges mapped (boot.bin + raw resources)\n"
            : "[resources] data/MANIFEST.txt missing: run tools/playable/make_resources.py \(ResourceFolder.url.path)\n").utf8))
    }

    func log(_ s: String) { FileHandle.standardError.write(Data((s + "\n").utf8)) }

    func car(_ i: Int) -> CoreCar {
        var g = GcbCar()
        gcb_car(Int32(i), &g)
        let p = g.pos, m = g.M
        // body axis k in world = row k of the stored M (verified on 3 dumps:
        // T3 car moving +z with M = I; T2 car moving -x has row2 = (-1,0,0))
        let r0 = romToApp(m.0, m.1, m.2), r1 = romToApp(m.3, m.4, m.5), r2 = romToApp(m.6, m.7, m.8)
        return CoreCar(pos: romToApp(p.0, p.1, p.2), fwd: r2, left: r0, up: r1, speed: g.speed, raw: g)
    }

    func setLapsToWin(_ n: Int) { gcb_set_laps_to_win(Int32(n)) }
    var faults: Int { Int(gcb_fault_count()) }
    var lastFault: String { String(cString: gcb_last_fault()) }

    var numCars: Int { Int(gcb_num_cars()) }
    var playerIndex: Int { Int(gcb_player_car()) }
}

func carName(_ i: Int) -> String { (0..<romCarNames.count).contains(i) ? romCarNames[i] : "CAR \(i)" }

/// Car names = the game's own text, read at run time (nothing compiled in):
/// the car-name pointer table at 0x80110D70 (-> strings 0x8011FA5C.., references/tracks-and-roads.md)
/// in the game's initial data section (resources folder, gcb_resource_ram_read; no boot run). The table ends where its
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
