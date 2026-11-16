import Foundation
import Cocoa

// MARK: - Keyboard state (host). PadInput.swift turns held keys into the N64
// pad bytes the ROM input chain reads; menus use the key-down edges.

class SimpleInputHandler {
    var currentKeys: Set<UInt16> = []
    /// key codes pressed since the last update() — edge-triggered (menus)
    var pressedKeys: Set<UInt16> = []

    init() {
        // Local monitor: receives keys while our window is focused (returning nil swallows the beep)
        NSEvent.addLocalMonitorForEvents(matching: [.keyDown, .keyUp]) { [weak self] event in
            guard let self = self else { return event }
            if event.type == .keyDown {
                if !event.isARepeat { self.pressedKeys.insert(event.keyCode) }
                if !event.isARepeat && event.keyCode == 99 { MenuOverlay.toggleDebug() }   // F3: debug labels
                self.currentKeys.insert(event.keyCode)
            } else {
                self.currentKeys.remove(event.keyCode)
            }
            return event.modifierFlags.contains(.command) ? event : nil
        }
    }

    /// Called once per frame after the game has read pressedKeys.
    func update() { pressedKeys.removeAll() }
}
