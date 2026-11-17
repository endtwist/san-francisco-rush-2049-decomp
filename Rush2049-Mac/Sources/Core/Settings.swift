import Foundation

// MARK: - App settings for the optional, non-original extras
//
// Off by default; with every option off the game behaves as the ROM does.
// Each option is read from the environment first, then from the user defaults
// of the app (`defaults write Rush2049 <key> -bool YES`).
enum AppSettings {
    private static func flag(env: String, key: String) -> Bool {
        if let e = ProcessInfo.processInfo.environment[env] { return e == "1" }
        return UserDefaults.standard.bool(forKey: key)
    }

    /// "Show EXIT GAME" (NOT original behaviour): the MAIN MENU's hidden row 9 is
    /// enabled and selecting it quits to the desktop (gcb_set_exit_game_option).
    /// The game's own main menu runs on the boot path (the default app run; not the RUSH_VENUE quick start).
    /// RUSH_SHOW_EXIT_GAME=1, or the user default ShowExitGame.
    static var showExitGame: Bool { flag(env: "RUSH_SHOW_EXIT_GAME", key: "ShowExitGame") }

    /// "Online" (NEW, NOT original behaviour; references/front-end-screens.md): the MAIN MENU's hidden row 5 becomes
    /// ONLINE and opens the online screens (ONLINE / BROWSE ROOMS / CREATE ROOM / ROOM LOBBY /
    /// RACE RESULTS), drawn by the game's own menu code; demo data only, no networking yet.
    /// Boot path only. RUSH_ONLINE=1, or the user default Online.
    static var online: Bool { flag(env: "RUSH_ONLINE", key: "Online") }

    /// "Unlock all" (NEW, NOT original behaviour; references/unlocks-and-cheats.md): every track, stunt arena, OBSTACLE, battle
    /// arena, car, circuit and car part is available from the start, through the game's own ALL CARS /
    /// ALL TRACKS / ALL PARTS cheat switches (gcb_set_unlock_all_option). Nothing of it is saved on the
    /// Controller Pak. Boot path only. RUSH_UNLOCK_ALL=1, or the user default UnlockAll.
    static var unlockAll: Bool { flag(env: "RUSH_UNLOCK_ALL", key: "UnlockAll") }

    /// DEV-ONLY PROTOTYPE, NOT ORIGINAL (references/arcade-and-dreamcast-editions.md xtrack): RUSH_XTRACK=sf. When TRACK 1
    /// is loaded, its road (collision) resource is swapped for the converted arcade
    /// TRACK8 road (gcb_xtrack_apply), AI is off, and the renderer hides track1's world
    /// and draws the arcade TRACK8 glTF (tools/xtrack/proto_glb.py) at the game's camera.
    /// Env only (no user default); unset = the ROM-faithful game, nothing changes.
    static let xtrack: String? = {   // read once (checked every boot tick)
        let e = ProcessInfo.processInfo.environment["RUSH_XTRACK"]
        return (e == nil || e!.isEmpty || e == "0") ? nil : e
    }()
    /// converted road (tools/xtrack/road_convert.py) and course GLB (tools/xtrack/proto_glb.py)
    static var xtrackRoad: String { ProcessInfo.processInfo.environment["RUSH_XTRACK_ROAD"] ?? "/tmp/xtrack-out/track8_sf_road.bin" }
    static var xtrackGLB: String { ProcessInfo.processInfo.environment["RUSH_XTRACK_GLB"] ?? "/tmp/xtrack-proto/track8_sf.glb" }
}
