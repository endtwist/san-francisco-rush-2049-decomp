import Foundation
import GameController
import CoreHaptics

// MARK: - N64 pad synthesis
//
// The host only produces what osContGetReadData would deliver: a raw
// OSContPad button word + stick bytes for port 0. Everything after that is
// ROM code in game/input (pad_read 0x800E73D8, pad_process 0x800E7134,
// process_inputs 0x800C997C, car_controls 0x800E681C -> car_pedals/car_steer),
// including the button remap table (RDRAM 0x8011FAD4) and the player's
// control config (PlayerRec gas/brake/steer/gear masks, written by the
// car-select end 0x800D7E88 from the profile, references/rom-and-resources.md:
// gas = A, brake = B, gear up = R, gear down = C-down, reverse = C-left).

enum N64Button {
    static let A: UInt16 = 0x8000, B: UInt16 = 0x4000, Z: UInt16 = 0x2000, START: UInt16 = 0x1000
    static let DU: UInt16 = 0x0800, DD: UInt16 = 0x0400, DL: UInt16 = 0x0200, DR: UInt16 = 0x0100
    static let L: UInt16 = 0x0020, R: UInt16 = 0x0010
    static let CU: UInt16 = 0x0008, CD: UInt16 = 0x0004, CL: UInt16 = 0x0002, CR: UInt16 = 0x0001
}

struct PadState { var buttons: UInt16 = 0; var sx: Int8 = 0; var sy: Int8 = 0 }

final class PadInput {
    static let shared = PadInput()
    private(set) var controllerName: String? = nil
    private var steerRamp: Float = 0

    private init() {
        NotificationCenter.default.addObserver(forName: .GCControllerDidConnect, object: nil, queue: .main) { [weak self] n in
            if let c = n.object as? GCController { self?.controllerName = c.vendorName ?? "controller"
                FileHandle.standardError.write(Data("[input] controller connected: \(self?.controllerName ?? "")\n".utf8)) }
        }
        NotificationCenter.default.addObserver(forName: .GCControllerDidDisconnect, object: nil, queue: .main) { [weak self] _ in
            self?.controllerName = GCController.controllers().first?.vendorName
        }
        GCController.startWirelessControllerDiscovery(completionHandler: nil)
        controllerName = GCController.controllers().first?.vendorName
    }

    // macOS virtual key codes
    static let kUp: UInt16 = 126, kDown: UInt16 = 125, kLeft: UInt16 = 123, kRight: UInt16 = 124
    static let kW: UInt16 = 13, kS: UInt16 = 1, kA: UInt16 = 0, kD: UInt16 = 2
    static let kE: UInt16 = 14, kQ: UInt16 = 12, kX: UInt16 = 7, kZ: UInt16 = 6, kSpace: UInt16 = 49, kEnter: UInt16 = 36
    static let kKeypadEnter: UInt16 = 76, kEsc: UInt16 = 53, kBackspace: UInt16 = 51
    static let kI: UInt16 = 34, kK: UInt16 = 40, kJ: UInt16 = 38, kL: UInt16 = 37

    /// Build port 0's pad from keyboard keys + the first GameController (batch 12 mapping, README "Controls").
    /// Host input only: which N64 pad bits / stick bytes the host produces; the game decides the rest.
    /// Every held key counts in the same tick (the set of held keys, no key repeat), so codes that hold
    /// several buttons at once (references/unlocks-and-cheats.md: e.g. L+R+C-Up+C-Right, then Z) work.
    ///  - always: arrows / WASD = analog stick X and Y (full range), plus the matching D-pad bits outside races;
    ///    Return / keypad Enter = START; X = A; Escape / Backspace = B; Space or Z = Z; Q = L; E = R;
    ///    I / K / J / L = C-Up / C-Down / C-Left / C-Right (gear up = R, gear down = C-Down, reverse = C-Left)
    ///  - racing only (game state 0x200000 / 0x400000 and not paused, `racing` = gameIsRacing()): Up / W also A (gas),
///    Down / S also B (brake)
    func poll(keys: Set<UInt16>, racing: Bool) -> PadState {
        var p = PadState()
        let up = keys.contains(Self.kUp) || keys.contains(Self.kW)
        let down = keys.contains(Self.kDown) || keys.contains(Self.kS)
        let left = keys.contains(Self.kLeft) || keys.contains(Self.kA)
        let right = keys.contains(Self.kRight) || keys.contains(Self.kD)
        // the steering keys press the D-pad only outside races: in a race the game reads D-pad bits as
        // their own controls (e.g. D-pad right honks in stunt mode), so steering there is stick only
        if !racing {
            if up { p.buttons |= N64Button.DU }
            if down { p.buttons |= N64Button.DD }
            if left { p.buttons |= N64Button.DL }
            if right { p.buttons |= N64Button.DR }
        }
        if keys.contains(Self.kEnter) || keys.contains(Self.kKeypadEnter) { p.buttons |= N64Button.START }
        if keys.contains(Self.kX) { p.buttons |= N64Button.A }
        if keys.contains(Self.kEsc) || keys.contains(Self.kBackspace) { p.buttons |= N64Button.B }
        if keys.contains(Self.kSpace) || keys.contains(Self.kZ) { p.buttons |= N64Button.Z }
        if keys.contains(Self.kQ) { p.buttons |= N64Button.L }
        if keys.contains(Self.kE) { p.buttons |= N64Button.R }
        if keys.contains(Self.kI) { p.buttons |= N64Button.CU }
        if keys.contains(Self.kK) { p.buttons |= N64Button.CD }
        if keys.contains(Self.kJ) { p.buttons |= N64Button.CL }
        if keys.contains(Self.kL) { p.buttons |= N64Button.CR }
        if racing {
            if up { p.buttons |= N64Button.A }                                                  // gas
            if down { p.buttons |= N64Button.B }                                                // brake
        }
        var target: Float = 0
        if left { target -= 1 }
        if right { target += 1 }
        // HOST: keys are digital; ramp the virtual stick X over ~0.15 s to full range so a tap
        // is not a full-lock jerk (an analog stick does this physically)
        let rate: Float = 1.0 / 9.0
        if target == 0 { steerRamp = 0 } else { steerRamp = max(-1, min(1, steerRamp + (target > 0 ? rate : -rate))) }
        if target != 0 && (steerRamp > 0) != (target > 0) { steerRamp = target * rate }
        var sx = steerRamp * 80
        var sy: Float = (up ? 80 : 0) - (down ? 80 : 0)                                         // stick Y (up = +)

        // game controller (extended gamepad): A / B = A / B, right / left trigger = A (gas) / B (brake),
        // L1 / R1 = L / R, Y = Z, Menu = START, D-pad = D-pad, left stick = analog stick,
        // right stick = C buttons (C-Up / C-Down / C-Left / C-Right), X = C-Left (reverse)
        if let g = GCController.controllers().first?.extendedGamepad {
            if g.buttonA.isPressed || g.rightTrigger.value > 0.3 { p.buttons |= N64Button.A }
            if g.buttonB.isPressed || g.leftTrigger.value > 0.3 { p.buttons |= N64Button.B }
            if g.leftShoulder.isPressed { p.buttons |= N64Button.L }
            if g.rightShoulder.isPressed { p.buttons |= N64Button.R }
            if g.buttonX.isPressed { p.buttons |= N64Button.CL }
            if g.buttonY.isPressed { p.buttons |= N64Button.Z }
            if g.buttonMenu.isPressed { p.buttons |= N64Button.START }
            if g.dpad.up.isPressed { p.buttons |= N64Button.DU }
            if g.dpad.down.isPressed { p.buttons |= N64Button.DD }
            if g.dpad.left.isPressed { p.buttons |= N64Button.DL }
            if g.dpad.right.isPressed { p.buttons |= N64Button.DR }
            let rx = g.rightThumbstick.xAxis.value, ry = g.rightThumbstick.yAxis.value
            if ry > 0.5 { p.buttons |= N64Button.CU }
            if ry < -0.5 { p.buttons |= N64Button.CD }
            if rx < -0.5 { p.buttons |= N64Button.CL }
            if rx > 0.5 { p.buttons |= N64Button.CR }
            let ax = g.leftThumbstick.xAxis.value, ay = g.leftThumbstick.yAxis.value
            if abs(ax) > abs(sx / 80) { sx = ax * 80 }      // N64 stick range ~ +-80
            if abs(ay) > abs(sy / 80) { sy = ay * 80 }
        }
        p.sx = Int8(max(-127, min(127, sx.rounded())))
        p.sy = Int8(max(-127, min(127, sy.rounded())))
        return p
    }
}

// MARK: - Controller accessories

extension PadInput {
    /// The app's data folder (Controller Pak images): ~/Library/Application Support/Rush2049, created on demand.
    static func dataFolder() -> String {
        let base = FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask).first
            ?? URL(fileURLWithPath: NSTemporaryDirectory())
        let dir = base.appendingPathComponent("Rush2049", isDirectory: true)
        try? FileManager.default.createDirectory(at: dir, withIntermediateDirectories: true)
        return dir.path
    }
}

/// The Rumble Pak's motor (gcb_rumble, the game's own osMotorStart / osMotorStop through boot_pfs.c) on the
/// first Game Controller's haptics: a continuous event while the motor runs. No controller, or one without
/// haptics: nothing happens.
final class Rumble {
    static let shared = Rumble()
    private var on = false
    private var engine: CHHapticEngine?
    private var player: CHHapticAdvancedPatternPlayer?
    private weak var owner: GCController?

    func update(_ want: Bool) {
        if want == on { return }
        on = want
        guard let c = GCController.controllers().first, let haptics = c.haptics else { return }
        if engine == nil || owner !== c {
            owner = c
            player = nil
            engine = haptics.createEngine(withLocality: .default)
            try? engine?.start()
            let ev = CHHapticEvent(eventType: .hapticContinuous,
                                   parameters: [CHHapticEventParameter(parameterID: .hapticIntensity, value: 1.0),
                                                CHHapticEventParameter(parameterID: .hapticSharpness, value: 0.4)],
                                   relativeTime: 0, duration: 30)
            if let pattern = try? CHHapticPattern(events: [ev], parameters: []) {
                player = try? engine?.makeAdvancedPlayer(with: pattern)
                player?.loopEnabled = true
            }
        }
        if want { try? player?.start(atTime: CHHapticTimeImmediate) }
        else { try? player?.stop(atTime: CHHapticTimeImmediate) }
    }
}
