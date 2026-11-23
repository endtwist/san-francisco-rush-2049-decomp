import XCTest
import GameCoreBridge

/// The game in the app: every start state comes from the game's own code (power-on boot from the single resources folder
/// Rush2049-Mac/Resources, the game's menus, the game's race load); there is no RAM snapshot. The boot is exclusive per process, so the
/// whole session is one test.
final class GameCoreTests: XCTestCase {
    static let res = URL(fileURLWithPath: #filePath).deletingLastPathComponent()
        .appendingPathComponent("../../Resources").standardized.path

    override func setUp() { gcb_init(); gcb_resources_init(Self.res) }   // cartridge reads -> Resources/data

    /// grant `n` VI fields and wait until the boot thread has run them
    func tick(_ n: Int) {
        for _ in 0..<n {
            let granted = gcb_boot_tick()
            var info = GcbBootInfo()
            repeat { usleep(200); gcb_boot_info(&info) } while info.running != 0 && Int(info.field) < granted
        }
    }

    /// TRACK 1, car 0 (FORMULA 1): the game's own menus driven by pad presses reach the first race frame (state 0x200000) and the GO state
    /// (0x400000); the game builds its frames (gfx tasks reach the HLE feed) and plays its audio tasks; the fault guard stays quiet.
    func testQuickStartReachesTheRace() {
        gcb_boot_quickstart(0, 0)
        XCTAssertEqual(gcb_boot_start(Self.res), 0)
        var info = GcbBootInfo()
        var fields = 0
        while fields < 3000 {
            tick(1); fields += 1
            gcb_boot_info(&info)
            if info.state & 0x200000 != 0 { break }
        }
        XCTAssertNotEqual(info.state & 0x200000, 0, "the first race frame within 3000 fields")
        XCTAssertGreaterThan(gcb_num_cars(), 0)
        XCTAssertEqual(gcb_track_id(), 15, "TRACK 1")
        for _ in 0..<900 {   // gas held until GO
            gcb_set_pad(0, 0x8000, 0, 0)
            tick(1)
            if gcb_game_state() & 0x400000 != 0 { break }
        }
        XCTAssertNotEqual(gcb_game_state() & 0x400000, 0, "GO reached")
        tick(120)
        gcb_boot_info(&info)
        XCTAssertGreaterThan(info.gfx_tasks, 0, "gfx tasks started")
        XCTAssertGreaterThan(info.audio_tasks, 0, "audio tasks started")
        var hash: UInt64 = 0, task: UInt32 = 0, source: Int32 = 0
        XCTAssertGreaterThan(gcb_hle_probe(&hash, &task, &source), 0, "the HLE feed interprets the frame")
        XCTAssertEqual(source, 3)
        var car = GcbCar()
        gcb_car(gcb_player_car(), &car)
        XCTAssertGreaterThan(car.speed, 0, "the player's car drives with gas held")
        XCTAssertEqual(gcb_fault_count(), 0, "no fault: \(String(cString: gcb_last_fault()))")
    }
}
