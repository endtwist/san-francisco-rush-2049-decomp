import Foundation
import GameController

// MARK: - N64 pad synthesis (docs/061 sec 5)
//
// The host only produces what osContGetReadData would deliver: a raw
// OSContPad button word + stick bytes for port 0. Everything after that is
// ROM code in gamecore/input (pad_read 0x800E73D8, pad_process 0x800E7134,
// process_inputs 0x800C997C, car_controls 0x800E681C -> car_pedals/car_steer),
// including the button remap table (RDRAM 0x8011FAD4) and the player's
// control config (PlayerRec gas/brake/steer/gear masks, written by the
// car-select end 0x800D7E88 from the profile, docs/075:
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

    /// Build port 0's pad from keyboard keys + the first GameController.
    func poll(keys: Set<UInt16>) -> PadState {
        var p = PadState()
        // keyboard
        if keys.contains(Self.kUp) || keys.contains(Self.kW) { p.buttons |= N64Button.A }      // gas
        if keys.contains(Self.kDown) || keys.contains(Self.kS) { p.buttons |= N64Button.B }    // brake
        if keys.contains(Self.kE) { p.buttons |= N64Button.R }                                  // gear up
        if keys.contains(Self.kQ) { p.buttons |= N64Button.CD }                                 // gear down
        if keys.contains(Self.kX) { p.buttons |= N64Button.CL }                                 // reverse
        if keys.contains(Self.kZ) || keys.contains(Self.kSpace) { p.buttons |= N64Button.Z }
        if keys.contains(Self.kEnter) { p.buttons |= N64Button.START }
        var target: Float = 0
        if keys.contains(Self.kLeft) || keys.contains(Self.kA) { target -= 1 }
        if keys.contains(Self.kRight) || keys.contains(Self.kD) { target += 1 }
        // HOST: keys are digital; ramp the virtual stick over ~0.15 s so a tap
        // is not a full-lock jerk (an analog stick does this physically)
        let rate: Float = 1.0 / 9.0
        if target == 0 { steerRamp = 0 } else { steerRamp = max(-1, min(1, steerRamp + (target > 0 ? rate : -rate))) }
        if target != 0 && (steerRamp > 0) != (target > 0) { steerRamp = target * rate }
        var sx = steerRamp * 80, sy: Float = 0

        // game controller (extended gamepad)
        if let g = GCController.controllers().first?.extendedGamepad {
            if g.buttonA.isPressed || g.rightTrigger.value > 0.3 { p.buttons |= N64Button.A }
            if g.buttonB.isPressed || g.leftTrigger.value > 0.3 { p.buttons |= N64Button.B }
            if g.rightShoulder.isPressed { p.buttons |= N64Button.R }
            if g.leftShoulder.isPressed { p.buttons |= N64Button.CD }
            if g.buttonX.isPressed { p.buttons |= N64Button.CL }
            if g.buttonY.isPressed { p.buttons |= N64Button.Z }
            if g.buttonMenu.isPressed { p.buttons |= N64Button.START }
            if g.dpad.up.isPressed { p.buttons |= N64Button.DU }
            if g.dpad.down.isPressed { p.buttons |= N64Button.DD }
            if g.dpad.left.isPressed { p.buttons |= N64Button.DL }
            if g.dpad.right.isPressed { p.buttons |= N64Button.DR }
            let ax = g.leftThumbstick.xAxis.value, ay = g.leftThumbstick.yAxis.value
            if abs(ax) > abs(sx / 80) { sx = ax * 80 }      // N64 stick range ~ +-80
            sy = ay * 80
        }
        p.sx = Int8(max(-127, min(127, sx.rounded())))
        p.sy = Int8(max(-127, min(127, sy.rounded())))
        return p
    }
}
