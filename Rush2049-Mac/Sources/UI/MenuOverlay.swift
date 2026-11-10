import Cocoa
import GameCoreBridge

// MARK: - UI Overlay (menus + HUD + results)
//
// ROM-authentic content: mode list from the string table @0x8019D934
// (entries 184-191), the 14 car names from RDRAM 0x8011FA70, yellow
// highlight (the ROM's color 0x16), selection wraparound (decompiled
// menu_input_mode_select.c behavior).

struct UIState {
    var screen: UIScreen = .title
    var audioLabel = "AUDIO: DECOMPILED MUSYX ENGINE + HIGH-LEVEL MIXER; ENGINE-SOUND / VOICE CALLS STUBBED"
    var menuIndex: Int = 0
    var countdown: Float = 0
    var racing: Bool = false
    var speedMPH: Float = 0
    var lap: Int = 1
    var totalLaps: Int = 3
    var position: Int = 1
    var totalCars: Int = 8
    var raceTime: Float = 0
    var bestLap: Float = .infinity
    var finished: Bool = false
    var finishPosition: Int = 0
    var finishTime: Float = 0
    var trackName: String = "TRACK 1"
    var carName: String = "ROCKET ZX"
    // gamecore HUD (docs/061): ROM HUD callbacks' recorded text calls,
    // ROM minimap raster, car dots, debug line
    var hudText: [GcbText] = []
    var minimap: (size: Int, pix: [UInt8])? = nil
    var minimapDots: [(CGPoint, Bool)] = []
    var venueKind: String = ""
    var debugLine: String = ""
    var hleLabel: String? = nil      // non-nil: the HLE renderer (game DL) is on screen
}

enum UIScreen {
    case title, mainMenu, modeSelect, carSelect, trackSelect, race, results
}

class MenuOverlay: NSView {
    var ui = UIState()
    var needsUIUpdate = true

    override init(frame frameRect: NSRect) {
        super.init(frame: frameRect)
        wantsLayer = true
    }
    required init?(coder: NSCoder) { fatalError() }

    func update(_ state: UIState) {
        ui = state
        needsDisplay = true
    }

    private var menuBgCache: NSImage?
    private func loadMenuBackground() -> NSImage? {
        if let img = menuBgCache { return img }
        guard let url = ResourceFolder.file("ui", "menu_bg.png"),
              let img = NSImage(contentsOf: url) else { return nil }
        menuBgCache = img
        return img
    }

    override func draw(_ dirtyRect: NSRect) {
        guard let ctx = NSGraphicsContext.current?.cgContext else { return }
        let W = bounds.width, H = bounds.height
        let font = ROMFont.shared
        font.loadIfNeeded()

        // N64 320x240 layout scaled to the window (Rice ground truth 640x480):
        // items at x=250/640, first row y=111/480 (from top), rows 46px apart at 480p.
        let S = H / 480.0                     // N64-480p scale
        func romText(_ s: String, x: CGFloat, yFromTop: CGFloat, color: NSColor,
                     small: Bool = false, scale: CGFloat? = nil) {
            let sc = (scale ?? S) * (small ? 1.0 : 1.0)
            let h = font.glyphHeight(small: small) * sc
            font.draw(s, at: CGPoint(x: x, y: H - yFromTop - h), color: color,
                     small: small, scale: sc, in: ctx)
        }

        // Game colors (sampled from the emulator ground truth)
        let gold = NSColor(red: 0.71, green: 0.67, blue: 0.09, alpha: 1)     // highlight 0x16
        let silver = NSColor(red: 0.61, green: 0.65, blue: 0.78, alpha: 1)    // unselected
        let cyanWhite = NSColor(red: 0.69, green: 0.82, blue: 0.91, alpha: 1) // banner text
        let dim = NSColor(red: 0.35, green: 0.38, blue: 0.47, alpha: 1)       // locked

        func menuChrome(title: String) {
            // navy circuit-board backdrop
            ctx.setFillColor(NSColor(red: 0.0, green: 0.0, blue: 0.25, alpha: 1).cgColor)
            ctx.fill(CGRect(x: 0, y: 0, width: W, height: H))
            // metallic banner behind the title (pill shape)
            let bw = 390 * S, bh = 62 * S, bx = (W - bw) / 2, by = H - 69 * S
            ctx.setFillColor(NSColor(red: 0.0, green: 0.28, blue: 0.55, alpha: 1).cgColor)
            ctx.fill(CGRect(x: bx, y: by, width: bw, height: bh))
            ctx.setStrokeColor(NSColor(red: 0.65, green: 0.68, blue: 0.72, alpha: 1).cgColor)
            ctx.setLineWidth(3 * S)
            ctx.stroke(CGRect(x: bx, y: by, width: bw, height: bh))
            romText(title, x: (W - font.width(of: title, small: false) * S) / 2,
                    yFromTop: 29 * S, color: cyanWhite)
        }

        func menuItems(_ items: [String], enabled: [Bool]) {
            let x = 250 * S
            let rowH = 46 * S
            for (i, item) in items.enumerated() {
                let yTop = 111 * S + CGFloat(i) * rowH
                let sel = i == ui.menuIndex
                let on = i < enabled.count ? enabled[i] : true
                let col = sel ? gold : (on ? silver : dim)
                romText(item, x: x, yFromTop: yTop, color: col)
            }
        }

        switch ui.screen {
        case .title:
            // attract: 3D scene shows through; PRESS START in the ROM font
            if Int(Date().timeIntervalSince1970 * 2) % 2 == 0 {
                let s = "PRESS START"
                romText(s, x: (W - font.width(of: s, small: false) * S) / 2,
                        yFromTop: 386 * S, color: gold)
            }
        case .mainMenu:
            // Background: the real menu display list rendered by the mini-RDP
            // interpreter (SFRush2049-decomp/tools/rdp_menu.py) — circuit
            // board, embossed sphere, TLUT colors, all from ROM data.
            if let bg = loadMenuBackground(), let cg = bg.cgImage(forProposedRect: nil, context: nil, hints: nil) {
                let bw = H * 4.0 / 3.0
                ctx.draw(cg, in: CGRect(x: (W - bw) / 2, y: 0, width: bw, height: H))
            }
            // DECOMPILED menu_draw_main_menu (0x803ADDA8): every position,
            // color, string index, and animation gate comes from the ROM code
            // running on live RDRAM state (RushFrontend/fe_draw_main_menu.c).
            // N64 screen space: 320x240 in a 4:3 area (the game's true aspect),
            // centered horizontally in the window.
            let Sy = H / 240.0
            let Sx = (H * 4.0 / 3.0) / 320.0
            let xoff = (W - H * 4.0 / 3.0) / 2.0
            for cmd in Frontend.shared.drawMainMenuCommands() {
                let color: NSColor
                switch cmd.color {
                case 0x16: color = gold
                case 3:     color = dim
                case 0:     color = NSColor(red: 0.35, green: 0.35, blue: 0.42, alpha: 1)
                default:    color = silver
                }
                let alpha = CGFloat(min(1, max(0.15, cmd.alpha)))
                switch cmd.type {
                case 0: // text — ROM y is the glyph TOP (N64 screen space)
                    let sc = Sy
                    var x = xoff + CGFloat(cmd.x) * Sx
                    let yTop = H - CGFloat(cmd.y) * Sy
                    let gh = font.glyphHeight(small: cmd.font != 13) * sc
                    let s = cmd.string
                    if cmd.centered { x -= font.width(of: s, small: cmd.font != 13) * sc / 2 }
                    font.draw(s, at: CGPoint(x: x, y: yTop - gh), color: color.withAlphaComponent(alpha),
                              small: cmd.font != 13, scale: sc, in: ctx)
                case 1: // underline (yellow/black bar under the row)
                    ctx.setFillColor(NSColor(red: 0.88, green: 0.88, blue: 0.0,
                                             alpha: alpha * 0.85).cgColor)
                    ctx.fill(CGRect(x: xoff + CGFloat(cmd.x) * Sx,
                                    y: H - CGFloat(cmd.y) * Sy,
                                    width: 96 * Sx, height: 2 * Sy))
                case 2: // player-count quad — chrome box behind the number
                    let qx = xoff + CGFloat(cmd.x) * Sx - 2 * Sy
                    let qy = H - CGFloat(cmd.y) * Sy - 15 * Sy
                    ctx.setStrokeColor(silver.withAlphaComponent(alpha * 0.6).cgColor)
                    ctx.setLineWidth(1.5 * Sy)
                    ctx.stroke(CGRect(x: qx, y: qy, width: 14 * Sy, height: 14 * Sy))
                default: break
                }
            }
            if Int(Date().timeIntervalSince1970 * 2) % 2 == 0 {
                let s = "PRESS START"
                romText(s, x: (W - font.width(of: s, small: true) * S) / 2,
                        yFromTop: 430 * S, color: silver, small: true)
            }
        case .modeSelect, .carSelect, .trackSelect:
            let (title, items, enabled): (String, [String], [Bool])
            switch ui.screen {
            case .modeSelect:
                title = "START GAME"
                items = Frontend.shared.modeStrings()
                enabled = (0..<7).map { Frontend.shared.itemActive(Int32($0)) }
            case .carSelect: title = "SELECT CAR"; items = romCarNames; enabled = Array(repeating: true, count: romCarNames.count)
            default: title = "SELECT TRACK"; items = allVenues.map { $0.name }; enabled = allVenues.map { _ in true }
            }
            menuChrome(title: title)
            if ui.screen == .modeSelect {
                menuItems(items, enabled: enabled)
            } else {
                // DEBUG SELECTOR (the ROM car/track screens are not wired): compact list
                let rowH = 21 * S, x = 210 * S
                let first = max(0, min(ui.menuIndex - 8, items.count - 17))
                for (k, item) in items.enumerated() where k >= first && k < first + 17 {
                    let col = k == ui.menuIndex ? gold : silver
                    romText(item, x: x, yFromTop: 90 * S + CGFloat(k - first) * rowH, color: col, small: true)
                }
                let note = ui.screen == .carSelect
                    ? "DEBUG SELECTOR - CAR APPLIES ON TRACK 1"
                    : "DEBUG SELECTOR - ROM START STATES"
                romText(note, x: (W - font.width(of: note, small: true) * S) / 2, yFromTop: 450 * S, color: dim, small: true)
            }
        case .race:
            drawRaceHUD(ctx: ctx, W: W, H: H, font: font, gold: gold, silver: silver, dim: dim)
        case .results:
            menuChrome(title: ui.venueKind == "RACE" ? "RACE COMPLETE" : "SESSION OVER")
            let place = ["1ST", "2ND", "3RD", "4TH", "5TH", "6TH", "7TH", "8TH"][max(0, min(7, ui.finishPosition - 1))]
            let l1 = "\(place) PLACE"
            romText(l1, x: (W - font.width(of: l1, small: false) * S) / 2, yFromTop: 300 * S, color: gold)
            let l2 = String(format: "TIME %d:%04.1f", Int(ui.finishTime) / 60, ui.finishTime.truncatingRemainder(dividingBy: 60))
            romText(l2, x: (W - font.width(of: l2, small: false) * S) / 2, yFromTop: 400 * S, color: silver)
            if Int(Date().timeIntervalSince1970 * 2) % 2 == 0 {
                let s = "PRESS START"
                romText(s, x: (W - font.width(of: s, small: true) * S) / 2,
                        yFromTop: 440 * S, color: gold, small: true)
            }
        }
    }

    /// Race HUD. Speedo digits + MPH and the race clock are the ROM HUD
    /// callbacks (gamecore/hud 0x800EF8F4, 0x8010761C) run on the mirror; we
    /// draw their recorded draw_text calls (N64 320x240 coords) with the ROM
    /// font. The minimap texture is the ROM raster (0x80109468). STAND-INS
    /// (host-drawn, not ROM code): LAP / POS block, car dots on the map, font
    /// choice for HUD font ids 1/4 (LCD digit font not extracted), colours.
    func drawRaceHUD(ctx: CGContext, W: CGFloat, H: CGFloat, font: ROMFont, gold: NSColor, silver: NSColor, dim: NSColor) {
        let sc = H / 240.0
        let x0 = (W - H * 4.0 / 3.0) / 2.0          // 4:3 area centred
        func at(_ x: CGFloat, _ yTop: CGFloat, _ s: String, _ c: NSColor, small: Bool, scale: CGFloat = 1) {
            // positions are N64 320x240; the extracted ROM font bitmaps are 640x480-sized
            let gs = sc * 0.5 * scale
            let gh = font.glyphHeight(small: small) * gs
            font.draw(s, at: CGPoint(x: x0 + x * sc, y: H - yTop * sc - gh), color: c, small: small, scale: gs, in: ctx)
        }
        let unlit = NSColor(white: 0.25, alpha: 0.55)
        if let hl = ui.hleLabel {
            // HLE view: the game's own frame (incl. its HUD) is on screen; only labels here
            // label (two lines above the debug line, clear of the game's own HUD)
            let parts = hl.components(separatedBy: " - ")
            at(4, 204, parts[0].uppercased(), gold, small: true, scale: 0.75)
            if parts.count > 1 { at(4, 213, parts[1...].joined(separator: " - ").uppercased(), gold, small: true, scale: 0.75) }
            at(4, 222, ui.audioLabel, dim, small: true, scale: 1.0)
            at(4, 231, ui.debugLine.uppercased(), dim, small: true, scale: 0.9)
            return
        }
        for t in ui.hudText {
            var s = t.s
            let str = withUnsafeBytes(of: &s) { String(cString: $0.bindMemory(to: CChar.self).baseAddress!) }
            let small = t.font == 12
            let col: NSColor = t.color == 0 ? unlit : (t.color == 14 ? gold : NSColor(red: 0.85, green: 0.9, blue: 0.95, alpha: 1))
            at(CGFloat(t.x), CGFloat(t.y), str, col, small: small)
        }
        // stand-in LAP / POS block (top right), ROM font
        if ui.venueKind == "RACE" {
            at(258, 16, "LAP \(min(ui.lap, ui.totalLaps))/\(ui.totalLaps)", silver, small: true)
            at(258, 28, "POS \(ui.position)/\(ui.totalCars)", silver, small: true)
        } else {
            at(258, 16, ui.venueKind, silver, small: true)
        }
        // ROM minimap raster (CI4 -> 2 grey levels), dots = stand-in
        if let mm = ui.minimap {
            let n = mm.size, px = 1.0 * sc
            let ox = x0 + 250 * sc, oy = H - 74 * sc - CGFloat(n) * px
            for r in 0..<n { for c in 0..<n where mm.pix[r * n + c] != 0 {
                ctx.setFillColor(NSColor(white: 0.85, alpha: 0.85).cgColor)
                // texture row 0 is the top of the sprite on screen; CG is y-up
                ctx.fill(CGRect(x: ox + CGFloat(c) * px, y: oy + CGFloat(n - 1 - r) * px, width: px, height: px))
            } }
            for (p, me) in ui.minimapDots {
                ctx.setFillColor((me ? NSColor.blue : NSColor.magenta).cgColor)
                ctx.fill(CGRect(x: ox + p.x * px - 2 * px, y: oy + (CGFloat(n - 1) - p.y) * px - 2 * px, width: 4 * px, height: 4 * px))
            }
        }
        // loud labels
        at(4, 213, "SCENE: STAND-IN MESHES + HOST CAMERA, INTERPOLATED (G = GAME'S OWN FRAME VIA HLE)", dim, small: true, scale: 1.0)
        at(4, 222, ui.audioLabel, dim, small: true, scale: 1.0)
        let dbg = ui.debugLine.uppercased()
        at(4, 231, dbg, dim, small: true, scale: 0.9)
    }
}
