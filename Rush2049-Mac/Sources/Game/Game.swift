import Foundation
import Cocoa
import MetalKit
import GameCoreBridge

// MARK: - Game (docs/061)
//
// Menus: title -> MAIN MENU (decompiled draw, RushFrontend) -> START GAME mode
// list (decompiled input handler 0x80399D10) -> SELECT CAR (13 ROM cars) ->
// SELECT TRACK (debug venue list: 6 tracks, 8 battle arenas, 4 stunt arenas,
// OBSTACLE 1) -> race. The ROM's own car/track select screens are not wired
// (their ovl1 code is not driven here): those two lists are a debug selector.
//
// Race: everything is gamecore on the RDRAM mirror (GameCore.swift). Swift
// feeds port-0 pad bytes and draws what the mirror says. Timing: the ROM's sim
// thread runs race_sim_step once per 1/60 s tick (docs/064); updateRace runs
// as many ticks as wall time asks for (fixed step 1 tick/frame with
// RUSH_FIXEDSTEP=1, RUSH_SHOT or RUSH_AUTOPILOT, for reproducible runs).

enum GameState { case menu, mainMenu, modeSelect, carSelect, trackSelect, race, results, paused }

class Game {
    var state: GameState
    var selectedCar: Int
    var selectedVenue: Int
    var startTime: TimeInterval = 0

    var renderer: Renderer
    var width = 1920, height = 1080
    var inputHandler: SimpleInputHandler?
    var uiOverlay: MenuOverlay?
    var ui = UIState()
    var running = true
    var paused = false
    var selectedMode = 0
    let core = GameCore.shared
    let env = ProcessInfo.processInfo.environment
    var finishFrame: Int? = nil
    var tickAccum: Double = 0
    var lastTick: CFTimeInterval = 0
    lazy var fixedStep: Bool = env["RUSH_FIXEDSTEP"] == "1" || env["RUSH_SHOT"] != nil || env["RUSH_AUTOPILOT"] == "1"

    init() {
        state = .menu
        selectedCar = 0
        selectedVenue = 0
        renderer = Renderer(width: width, height: height)

        // RUSH_VENUE=<mesh name or index>, RUSH_CAR=<0..12>: skip the menus
        if let v = env["RUSH_VENUE"] {
            if let i = Int(v), allVenues.indices.contains(i) { selectedVenue = i }
            else if let i = allVenues.firstIndex(where: { $0.mesh == v }) { selectedVenue = i }
        }
        if let c = env["RUSH_CAR"], let i = Int(c) { selectedCar = max(0, min(max(romCarNames.count, 1) - 1, i)) }
    }

    func run() { startTime = CACurrentMediaTime() }
    func quit() { running = false }

    // MARK: frame

    func update() {
        if paused { return }
        let pressed = inputHandler?.pressedKeys ?? []
        let held = inputHandler?.currentKeys ?? []

        switch state {
        case .menu:
            if env["RUSH_AUTORACE"] == "1" || env["RUSH_VENUE"] != nil { startRace(); break }
            updateTitleScreen(pressed: pressed)
        case .mainMenu: updateMainMenu(pressed: pressed)
        case .modeSelect: updateModeSelect(pressed: pressed, held: held)
        case .carSelect: updateCarSelect(pressed: pressed)
        case .trackSelect: updateTrackSelect(pressed: pressed)
        case .race: updateRace(pressed: pressed, held: held)
        case .results: updateResults(pressed: pressed)
        case .paused: break
        }
        syncUIState()
        uiOverlay?.update(ui)
        Screenshotter.shared.tick(game: self)
    }

    func syncUIState() {
        switch state {
        case .menu: ui.screen = .title
        case .mainMenu: ui.screen = .mainMenu
        case .modeSelect: ui.screen = .modeSelect
        case .carSelect: ui.screen = .carSelect
        case .trackSelect: ui.screen = .trackSelect
        case .race: ui.screen = .race
        case .results: ui.screen = .results
        case .paused: break
        }
        ui.carName = carName(core.loaded ? core.carIndex : selectedCar)
        ui.trackName = allVenues[selectedVenue].name
    }

    // MARK: menus (title / main / mode: decompiled ROM front end, unchanged)

    func updateTitleScreen(pressed: Set<UInt16>) {
        if env["RUSH_SCREEN"] == "modeSelect" {
            state = .modeSelect
            ui.menuIndex = Frontend.shared.loaded ? Frontend.shared.currentSelection : 0
            return
        }
        if env["RUSH_SCREEN"] == "mainMenu" { state = .mainMenu; return }
        if env["RUSH_SCREEN"] == "carSelect" { state = .carSelect; ui.menuIndex = selectedCar; return }
        if pressed.contains(36) || pressed.contains(49) { state = .mainMenu; ui.menuIndex = 0 }
    }

    func updateMainMenu(pressed: Set<UInt16>) {
        if pressed.contains(126) { ui.menuIndex = (ui.menuIndex + 4) % 5 }
        if pressed.contains(125) { ui.menuIndex = (ui.menuIndex + 1) % 5 }
        if pressed.contains(53) { state = .menu }
        if pressed.contains(36) || pressed.contains(49) {
            state = .modeSelect
            ui.menuIndex = Frontend.shared.loaded ? Frontend.shared.currentSelection : 0
        }
    }

    func updateModeSelect(pressed: Set<UInt16>, held: Set<UInt16>) {
        let (sel, confirm) = Frontend.shared.tickModeSelect(pressed: pressed, held: held)
        ui.menuIndex = sel
        if confirm == 1 {
            Frontend.shared.clearConfirmForSwift()
            selectedMode = sel
            state = .carSelect; ui.menuIndex = selectedCar
        } else if confirm == 2 {
            Frontend.shared.clearConfirmForSwift()
            state = .mainMenu; ui.menuIndex = 0
        }
    }

    // DEBUG SELECTOR (not the ROM screens): 13 cars, then 19 venues
    func updateCarSelect(pressed: Set<UInt16>) {
        let n = romCarNames.count
        if pressed.contains(126) { ui.menuIndex = (ui.menuIndex + n - 1) % n }
        if pressed.contains(125) { ui.menuIndex = (ui.menuIndex + 1) % n }
        if pressed.contains(53) { state = .modeSelect; ui.menuIndex = selectedMode }
        if pressed.contains(36) || pressed.contains(49) {
            selectedCar = ui.menuIndex
            state = .trackSelect; ui.menuIndex = selectedVenue
        }
    }

    func updateTrackSelect(pressed: Set<UInt16>) {
        let n = allVenues.count
        if pressed.contains(126) { ui.menuIndex = (ui.menuIndex + n - 1) % n }
        if pressed.contains(125) { ui.menuIndex = (ui.menuIndex + 1) % n }
        if pressed.contains(53) { state = .carSelect; ui.menuIndex = selectedCar }
        if pressed.contains(36) || pressed.contains(49) {
            selectedVenue = ui.menuIndex
            startRace()
        }
    }

    // MARK: race

    func startRace() {
        let v = allVenues[selectedVenue]
        guard core.load(venue: v, car: selectedCar) else { state = .trackSelect; return }
        core.aiEnabled = env["RUSH_AI"] != "0"
        core.useHandPhysics = env["RUSH_HANDPHYS"] == "1"
        if let l = env["RUSH_LAPS"], let n = Int(l), n > 0 { core.setLapsToWin(n) }   // the game's own laps option (0x80152734)
        renderer.scene.loadVenue(v.mesh)
        renderer.useScene = true
        renderer.freeOrbit = env["RUSH_ORBIT"] == "1"
        finishFrame = nil
        tickAccum = 0; lastTick = CACurrentMediaTime()
        state = .race
        pullState()
    }

    func updateRace(pressed: Set<UInt16>, held: Set<UInt16>) {
        if pressed.contains(53) { state = .trackSelect; ui.menuIndex = selectedVenue; return }   // Esc: selector
        if pressed.contains(15) { startRace(); return }                                         // R: restart venue
        if pressed.contains(4) { core.aiEnabled.toggle() }                                       // H: AI on/off
        if pressed.contains(8) { renderer.freeOrbit.toggle() }                                   // C: camera
        if pressed.contains(35) { paused.toggle() }                                              // P
        if pressed.contains(5) { renderer.hleEnabled.toggle() }                                  // G: HLE renderer (game DL)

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
        let me = core.car(core.playerIndex).raw
        if me.finished == 1 && finishFrame == nil { finishFrame = core.frame }
        if let f = finishFrame, core.frame - f > 120 { state = .results }   // let the car roll over the line first
    }

    /// One 1/60 s tick: pad bytes for port 0, then gcb_step (race_sim_step + bridge).
    func raceTick() {
        let held = inputHandler?.currentKeys ?? []

        var pad = PadInput.shared.poll(keys: held)
        if env["RUSH_AUTOGAS"] == "1" { pad.buttons |= N64Button.A }   // screenshots / soak runs
        if env["RUSH_AUTOPILOT"] == "1" {                                 // TEST DRIVER (host): steer along the ROM road graph
            pad.buttons |= N64Button.A
            pad.sx = gcb_autopilot_stick(4)
        }
        core.setPad(buttons: pad.buttons, sx: pad.sx, sy: pad.sy)
        core.step()
    }

    /// Copy mirror state into the render proxy, car poses and HUD state.
    func pullState() {
        let pi = core.playerIndex
        var poses: [Renderer.CarPose] = []
        for i in 0..<core.numCars {
            let c = core.car(i)
            if i != pi && !core.aiEnabled && c.raw.kind != 2 { /* AI frozen: still drawn where it stands */ }
            poses.append(Renderer.CarPose(body: core.body(ofCar: i), pos: c.pos, fwd: c.fwd, left: c.left, up: c.up))
        }
        renderer.carPoses = poses
        renderer.playerIndex = pi
        let me = core.car(pi).raw
        ui.racing = true
        ui.lap = Int(me.lap) + 1
        ui.totalLaps = core.lapsToWin
        ui.position = Int(me.place) + 1
        ui.totalCars = core.numCars
        ui.raceTime = core.raceTime
        ui.finished = me.finished == 1
        ui.finishPosition = Int(me.place) + 1
        ui.finishTime = me.finishTime
        ui.hudText = core.hudText()
        ui.minimap = core.minimap()
        if let mm = ui.minimap {
            ui.minimapDots = (0..<core.numCars).compactMap { i in
                let p = core.car(i).raw.pos
                return core.minimapProject(romX: p.0, romZ: p.2, size: mm.size).map { ($0, i == pi) }
            }
        } else { ui.minimapDots = [] }
        ui.venueKind = allVenues[selectedVenue].kind.rawValue
        ui.debugLine = String(format: "%@  car %@  tick %d  gear %d rpm %d  AI %@  faults %d  ports %d  %@  %@",
                              allVenues[selectedVenue].name, carName(core.carIndex), core.frame, me.gear, me.rpm,
                              core.aiEnabled ? "on" : "off (dev switch)", core.faults, Int(gcb_registry_size()),
                              AudioOutput.shared.status, core.useHandPhysics ? "handphys" : "")
        ui.hleLabel = renderer.hleLabel
    }

    func updateResults(pressed: Set<UInt16>) {
        if pressed.contains(36) || pressed.contains(49) || pressed.contains(53) {
            state = .trackSelect; ui.menuIndex = selectedVenue
        }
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
