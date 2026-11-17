import Cocoa
import GameCoreBridge

// MARK: - Label overlay (batch 12,  P9)
//
// The game draws everything itself (its own start-up screens, menus, race HUD:
// the live renderer draws its frames). The host only labels the frame: renderer,
// audio path and a debug line, at the bottom, clear of the game's own HUD.
// (The old host-drawn front end - title / MAIN MENU / START GAME / debug car and
// track selector / results screen - was removed with the boot-by-default change.)

struct UIState {
    var audioLabel = "AUDIO: DECOMPILED MUSYX ENGINE + HIGH-LEVEL MIXER"
    var debugLine: String = ""
    var hleLabel: String? = nil      // non-nil: the HLE renderer (game DL) is on screen
}

class MenuOverlay: NSView {
    var ui = UIState()
    /// The labels are a developer aid (renderer stats, audio path, boot debug line), off by default
    /// (references/input-and-controls.md bug 2): RUSH_DEBUG_OVERLAY=1 starts with them on, F3 toggles them.
    static var debugVisible = ProcessInfo.processInfo.environment["RUSH_DEBUG_OVERLAY"] == "1"
    static func toggleDebug() { debugVisible.toggle() }

    override init(frame frameRect: NSRect) {
        super.init(frame: frameRect)
        wantsLayer = true
    }
    required init?(coder: NSCoder) { fatalError() }

    func update(_ state: UIState) {
        ui = state
        isHidden = !Self.debugVisible
        if Self.debugVisible { needsDisplay = true }
    }

    override func draw(_ dirtyRect: NSRect) {
        guard Self.debugVisible, let ctx = NSGraphicsContext.current?.cgContext else { return }
        let W = bounds.width, H = bounds.height
        let font = ROMFont.shared
        font.loadIfNeeded()
        let gold = NSColor(red: 0.71, green: 0.67, blue: 0.09, alpha: 1)
        let dim = NSColor(red: 0.35, green: 0.38, blue: 0.47, alpha: 1)
        let sc = H / 240.0
        let x0 = (W - H * 4.0 / 3.0) / 2.0          // 4:3 area centred
        func at(_ x: CGFloat, _ yTop: CGFloat, _ s: String, _ c: NSColor, small: Bool, scale: CGFloat = 1) {
            // positions are N64 320x240; the extracted ROM font bitmaps are 640x480-sized
            let gs = sc * 0.5 * scale
            let gh = font.glyphHeight(small: small) * gs
            font.draw(s, at: CGPoint(x: x0 + x * sc, y: H - yTop * sc - gh), color: c, small: small, scale: gs, in: ctx)
        }
        let parts = (ui.hleLabel ?? "HLE: renderer unavailable").components(separatedBy: " - ")
        at(4, 204, parts[0].uppercased(), gold, small: true, scale: 0.75)
        if parts.count > 1 { at(4, 213, parts[1...].joined(separator: " - ").uppercased(), gold, small: true, scale: 0.75) }
        at(4, 222, ui.audioLabel, dim, small: true, scale: 1.0)
        at(4, 231, ui.debugLine.uppercased(), dim, small: true, scale: 0.9)
    }
}
