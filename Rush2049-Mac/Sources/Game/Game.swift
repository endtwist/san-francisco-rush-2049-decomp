import Foundation
import Cocoa
import MetalKit
import GameCoreBridge

// MARK: - Game (docs/061 P9)
//
// Default (batch 12, owner decision docs/056 sec. 9): the game's own power-on boot
// from the resources folder, its own start-up screens and menus, its own race load:
// the decompiled spine (gcb_boot_*, docs/061 P5 / docs/072). The host only feeds
// port-0 pad bytes (PadInput) and draws the game's frames (live renderer).
// GameCore.init sets RUSH_BOOT=1 for this path before gcb_init (the validated boot configuration: no
// snapshot-path hooks); RUSH_VENUE quick start and RUSH_SELFTEST keep the snapshot-path hooks.
//
// Developer quick start: `RUSH_VENUE=<venue key | index> [RUSH_CAR=n]` goes straight
// into a race, started by the game's own code (gcb_standalone_start, docs/075) and
// stepped by gcb_step (GameCore.swift). Timing: the ROM's sim thread runs
// race_sim_step once per 1/60 s tick (docs/064); updateRace runs as many ticks as
// wall time asks for (fixed step 1 tick/frame with RUSH_FIXEDSTEP=1, RUSH_SHOT or
// RUSH_AUTOPILOT, for reproducible runs).

enum GameState { case starting, race, boot }

/// the game's racing states (game state word 0x801174B4): 0x200000 = race frame before GO,
/// 0x400000 = in race (docs/061 sec. 6 rule 3, P5; tools/playable --modes), and no in-race panel up:
/// the state word stays 0x400000 while the pause menu is shown, so a paused race is told by the game's own
/// panel kind 0x801170FC (1 = pause menu, other nonzero = its sub-screens; the game freezes the race sim
/// while it is nonzero). A paused race counts as a menu for the keyboard mapping (docs/134 bug 1).
func gameIsRacing() -> Bool {
    let gs = gcb_game_state()
    return (gs == 0x00200000 || gs == 0x00400000) && gcb_race_panel() == 0
}

class Game {
    var state: GameState = .starting
    var selectedCar = 0
    var selectedVenue = 0
    var startTime: TimeInterval = 0

    var renderer: Renderer
    var inputHandler: SimpleInputHandler?
    var uiOverlay: MenuOverlay?
    var ui = UIState()
    var running = true
    var paused = false
    let core = GameCore.shared
    let env = ProcessInfo.processInfo.environment
    var tickAccum: Double = 0
    var lastTick: CFTimeInterval = 0
    lazy var fixedStep: Bool = env["RUSH_FIXEDSTEP"] == "1" || env["RUSH_SHOT"] != nil || env["RUSH_AUTOPILOT"] == "1"

    /// RUSH_VENUE=<venue key (track1..6, battle1..8, stunt1..4, obstacle1) or index> [RUSH_CAR=<0..12>]: developer quick start
    let quickStart: Bool

    init() {
        renderer = Renderer()
        let e = ProcessInfo.processInfo.environment
        quickStart = e["RUSH_VENUE"] != nil
        if let v = e["RUSH_VENUE"] {
            if let i = Int(v), allVenues.indices.contains(i) { selectedVenue = i }
            else if let i = allVenues.firstIndex(where: { $0.key == v }) { selectedVenue = i }
        }
        if let c = e["RUSH_CAR"], let i = Int(c) { selectedCar = max(0, min(max(romCarNames.count, 1) - 1, i)) }
    }

    var bootScript: [(field: Int, buttons: UInt16, x: Int8, y: Int8, hold: Int)] = []

    func run() {
        startTime = CACurrentMediaTime()
        if quickStart { startRace(); return }
        // pad script (tools/playable/scripts format: FIELD BUTTONS_HEX [X Y] [HOLD]) for unattended runs
        if let p = env["RUSH_BOOT_SCRIPT"], let txt = try? String(contentsOfFile: p, encoding: .utf8) {
            for line in txt.split(separator: "\n") {
                let code = line.split(separator: "#", maxSplits: 1, omittingEmptySubsequences: false).first ?? ""
                let f = code.split(whereSeparator: { $0 == " " || $0 == "\t" })
                guard f.count >= 2, let fl = Int(f[0]), let b = UInt16(f[1], radix: 16) else { continue }
                bootScript.append((fl, b, f.count > 2 ? Int8(f[2]) ?? 0 : 0, f.count > 3 ? Int8(f[3]) ?? 0 : 0, f.count > 4 ? Int(f[4]) ?? 0 : 0))
            }
        }
        state = .boot
        renderer.active = true
        lastTick = CACurrentMediaTime()
        if AppSettings.showExitGame {   // optional extra, not original behaviour (docs/084 sec. 3)
            gcb_set_exit_game_option(1)
            FileHandle.standardError.write(Data("[boot] option Show EXIT GAME on (not original behaviour): MAIN MENU row 9 enabled, it quits to the desktop\n".utf8))
        }
        if AppSettings.online {         // NEW, not original behaviour (docs/103)
            gcb_set_online_option(1)
            FileHandle.standardError.write(Data("[boot] option Online on (NEW, not original behaviour): MAIN MENU row 5 ONLINE opens the online screens (demo data)\n".utf8))
        }
        if AppSettings.unlockAll {      // NEW, not original behaviour (docs/136)
            gcb_set_unlock_all_option(1)
            FileHandle.standardError.write(Data("[boot] option Unlock all on (NEW, not original behaviour): every track, arena, car and car part available (the game's ALL CARS / ALL TRACKS / ALL PARTS); nothing of it is saved\n".utf8))
        }
        // controller accessories (docs/111): RUSH_PAK (default "1:mem": a Controller Pak in controller 1,
        // its 32 KB image in ~/Library/Application Support/Rush2049), before power-on
        let pakDir = PadInput.dataFolder()
        _ = pakDir.withCString { gcb_pak_setup($0) }
        let rc = gcb_boot_start(ResourceFolder.url.path)
        FileHandle.standardError.write(Data("[boot] gcb_boot_start(\(ResourceFolder.url.path)) = \(rc); script steps \(bootScript.count)\n".utf8))
    }

    /// Boot path: one VI field per 1/60 s tick (wall time; fixed step = 1 per frame).
    func updateBoot(held: Set<UInt16>) {
        if gcb_exit_game_requested() != 0 {   // the game ran EXIT GAME (option Show EXIT GAME)
            FileHandle.standardError.write(Data("[boot] EXIT GAME selected: quitting to the desktop\n".utf8))
            NSApp.terminate(nil); return
        }
        var ticks = 1
        if !fixedStep {
            let now = CACurrentMediaTime()
            tickAccum += min(now - lastTick, 0.25)
            lastTick = now
            ticks = Int(tickAccum * 60)
            tickAccum -= Double(ticks) / 60
        }
        for _ in 0..<ticks {
            var pad = PadInput.shared.poll(keys: held, racing: gameIsRacing())
            var bi = GcbBootInfo(); gcb_boot_info(&bi)
            let f = Int(bi.granted)
            for st in bootScript where st.field <= f {
                if st.hold > 0 && f >= st.field + st.hold { pad.buttons = 0 } else { pad.buttons |= st.buttons }
                pad.sx = st.x; pad.sy = st.y
            }
            gcb_set_pad(0, pad.buttons, pad.sx, pad.sy)
            gcb_boot_tick()
            Rumble.shared.update(gcb_rumble(0) != 0)   // Rumble Pak motor -> controller haptics (docs/111)
            if AppSettings.xtrack != nil { gcb_xtrack_guard() }   // DEV-ONLY prototype (no-op unless the swap is active)
            // DEV-ONLY PROTOTYPE, not original (RUSH_XTRACK, docs/094): on the boot path, once a
            // TRACK 1 race is loaded (race state, checkpoint header track id 15 as the standalone
            // TRACK 1 start reports), swap in the arcade road. AI cars keep running here (no
            // per-step AI switch on the boot path) and follow track1's route.
            // (boot: the race runs in state 0x00400000; a new race load re-points the road header,
            // gcb_xtrack_active() turns 0 and the swap is re-applied)
            let gs = gcb_game_state()
            if AppSettings.xtrack != nil && (gs == 0x00200000 || gs == 0x00400000) && gcb_track_id() == 15 && gcb_xtrack_active() == 0 {
                var bi2 = GcbBootInfo(); gcb_boot_info(&bi2)
                FileHandle.standardError.write(Data("[xtrack] boot: TRACK 1 race state at field \(bi2.field): swapping the road\n".utf8))
                if gcb_xtrack_apply(AppSettings.xtrackRoad) != 0 { FileHandle.standardError.write(Data("[xtrack] boot: road swap failed\n".utf8)) }
            }
        }
    }
    func quit() { running = false }

    // MARK: frame

    func update() {
        if let q = env["RUSH_QUIT_AFTER"], let sec = Double(q), CACurrentMediaTime() - startTime > sec {
            NSApp.terminate(nil); return
        }
        let pressed = inputHandler?.pressedKeys ?? []
        let held = inputHandler?.currentKeys ?? []
        if state == .race && pressed.contains(35) { paused.toggle() }                         // P (quick start)
        if paused { return }
        switch state {
        case .starting: break
        case .race: updateRace(pressed: pressed, held: held)
        case .boot: updateBoot(held: held)
        }
        syncUIState()
        uiOverlay?.update(ui)
        Screenshotter.shared.tick(game: self)
    }

    func syncUIState() {
        guard state == .boot else { return }
        ui.hleLabel = renderer.hleLabel ?? "HLE: waiting for the first gfx task"
        var bi = GcbBootInfo(); gcb_boot_info(&bi)
        ui.audioLabel = bi.audio_tasks > 0 ? "AUDIO: THE BOOTED GAME'S RSP AUDIO TASKS -> HIGH-LEVEL MIXER" : "AUDIO: RSP AUDIO TASKS -> HIGH-LEVEL MIXER; THE BOOTED GAME HAS POSTED NONE YET"
        let stubs = (0..<min(Int(bi.stubs), 4)).map { i in String(format: "%08X", withUnsafeBytes(of: bi.stub_addr) { $0.load(fromByteOffset: i * 4, as: UInt32.self) }) }
        ui.debugLine = String(format: "BOOT (game's own spine)  field %u  game frames %u  state %08X  gfx %ld  audio tasks %ld  stubs %d %@  %@",
                              bi.field, bi.frames, bi.state, bi.gfx_tasks, bi.audio_tasks, bi.stubs,
                              stubs.joined(separator: " "), AudioOutput.shared.status)
    }

    // MARK: race (developer quick start, RUSH_VENUE)

    func startRace() {
        let v = allVenues[selectedVenue]
        guard core.load(venue: v, car: selectedCar) else {
            FileHandle.standardError.write(Data("[race] RUSH_VENUE=\(v.key): the venue start failed (resources folder?); quitting\n".utf8))
            NSApp.terminate(nil); return
        }
        core.aiEnabled = env["RUSH_AI"] != "0" && !core.xtrackActive   // DEV-ONLY xtrack prototype: AI off (track1 route)
        core.useHandPhysics = env["RUSH_HANDPHYS"] == "1"
        if let l = env["RUSH_LAPS"], let n = Int(l), n > 0 { core.setLapsToWin(n) }   // the game's own laps option (0x80152734)
        renderer.active = true
        tickAccum = 0; lastTick = CACurrentMediaTime()
        state = .race
        pullState()
    }

    func updateRace(pressed: Set<UInt16>, held: Set<UInt16>) {
        if pressed.contains(15) { startRace(); return }                                         // R: restart venue
        if pressed.contains(4) { core.aiEnabled.toggle() }                                       // H: AI on/off
        if pressed.contains(96) { gcb_live_enable(gcb_live_enabled() != 0 ? 0 : 1) }             // F5: HLE live / captured frame
        if pressed.contains(97) { renderer.interpEnabled.toggle() }                              // F6: draw-time interpolation
        // (I / L are the pad's C-Up / C-Right since batch 12: PadInput)

        // ticks due this frame (60 Hz sim, docs/064)
        var ticks = 1
        if !fixedStep {
            let now = CACurrentMediaTime()
            tickAccum += min(now - lastTick, 0.25)
            lastTick = now
            ticks = Int(tickAccum * 60)
            tickAccum -= Double(ticks) / 60
        }
        for _ in 0..<ticks { raceTick() }
        pullState()
    }

    /// One 1/60 s tick: pad bytes for port 0, then gcb_step (race_sim_step + bridge).
    func raceTick() {
        let held = inputHandler?.currentKeys ?? []

        var pad = PadInput.shared.poll(keys: held, racing: gameIsRacing())
        if env["RUSH_AUTOGAS"] == "1" { pad.buttons |= N64Button.A }   // screenshots / soak runs
        if env["RUSH_AUTOPILOT"] == "1" {                                 // TEST DRIVER (host): steer along the ROM road graph
            pad.buttons |= N64Button.A
            pad.sx = gcb_autopilot_stick(4)
        }
        core.setPad(buttons: pad.buttons, sx: pad.sx, sy: pad.sy)
        core.step()
    }

    /// Debug line + the draw-time interpolation clock.
    func pullState() {
        let pi = core.playerIndex
        // HLE draw-time interpolation clock (docs/061 P6): gcb ticks + the accumulator
        // fraction, same units as gcb_live_frame_tick; fixed-step runs draw the newest
        // frame exactly (no blend)
        renderer.presentTick = fixedStep ? nil : Double(gcb_ticks()) + min(1, max(0, tickAccum * 60))
        let me = core.car(pi).raw
        ui.debugLine = String(format: "%@  car %@  tick %d  gear %d rpm %d  AI %@  faults %d  ports %d  %@  %@  interp %@",
                              allVenues[selectedVenue].name, carName(core.carIndex), core.frame, me.gear, me.rpm,
                              core.aiEnabled ? "on" : "off (dev switch)", core.faults, Int(gcb_registry_size()),
                              AudioOutput.shared.status, core.useHandPhysics ? "handphys" : "",
                              renderer.interpEnabled ? String(format: "on f=%.2f", renderer.hle?.lastFactor ?? 1) : "off")
        ui.hleLabel = renderer.hleLabel
    }

    func togglePause() { paused.toggle() }
}

// MARK: - in-app screenshots (RUSH_SHOT=path.png RUSH_SHOT_FRAME=n [RUSH_SHOT_QUIT=1])

final class Screenshotter {
    static let shared = Screenshotter()
    var view: MTKView?
    var overlay: NSView?
    var pending: String? = nil
    private var frames = 0
    private var shots: [(Int, String)] = []
    private var quitAfter = false

    init() {
        let e = ProcessInfo.processInfo.environment
        // RUSH_SHOT="120:/path/a.png,600:/path/b.png"
        if let s = e["RUSH_SHOT"] {
            shots = s.split(separator: ",").compactMap { part in
                let kv = part.split(separator: ":", maxSplits: 1)
                guard kv.count == 2, let f = Int(kv[0]) else { return nil }
                return (f, String(kv[1]))
            }
        }
        quitAfter = e["RUSH_SHOT_QUIT"] == "1"
    }

    func tick(game: Game) {
        frames += 1
        if let i = shots.firstIndex(where: { $0.0 == frames }) {
            pending = shots[i].1
            shots.remove(at: i)
        }
    }

    /// Called after a frame is committed: read back the drawable + overlay.
    func capture(texture: MTLTexture, overlay: NSView) {
        guard let path = pending else { return }
        pending = nil
        let w = texture.width, h = texture.height
        var bytes = [UInt8](repeating: 0, count: w * h * 4)
        texture.getBytes(&bytes, bytesPerRow: w * 4, from: MTLRegionMake2D(0, 0, w, h), mipmapLevel: 0)
        let cs = CGColorSpaceCreateDeviceRGB()
        guard let ctx = CGContext(data: &bytes, width: w, height: h, bitsPerComponent: 8, bytesPerRow: w * 4, space: cs,
                                  bitmapInfo: CGImageAlphaInfo.premultipliedFirst.rawValue | CGBitmapInfo.byteOrder32Little.rawValue)
        else { return }
        if let rep = overlay.bitmapImageRepForCachingDisplay(in: overlay.bounds) {
            overlay.cacheDisplay(in: overlay.bounds, to: rep)
            if let cg = rep.cgImage { ctx.draw(cg, in: CGRect(x: 0, y: 0, width: w, height: h)) }
        }
        guard let img = ctx.makeImage() else { return }
        let rep = NSBitmapImageRep(cgImage: img)
        try? rep.representation(using: .png, properties: [:])?.write(to: URL(fileURLWithPath: path))
        FileHandle.standardError.write(Data("[shot] \(path)\n".utf8))
        if quitAfter && shots.isEmpty { DispatchQueue.main.async { NSApp.terminate(nil) } }
    }
}
