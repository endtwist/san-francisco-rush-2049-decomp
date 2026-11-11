import Foundation
import RushFrontend
import GameCoreBridge

// MARK: - Decompiled Front-End Bridge
//
// Runs the ROM's decompiled menu logic (RushFrontend C target —
// menu_input_mode_select 0x80399D10, byte-faithful, RAM-model shims)
// against RDRAM slices of the game's own SELECT MODE state (docs/075:
// gcb_standalone_read, power-on boot from the resources folder to SELECT MODE;
// no RAM snapshot). The app feeds it button words (the game's
// own encoding: UP=0x800, DOWN=0x4000, A=0x2, B=0x4) and reads back
// the selection / confirm state exactly as the game would.

final class Frontend {
    static let shared = Frontend()

    /// the game's string table (pointer at 0x8017A4E0 + 0x10, 374 entries),
    /// read through fe_str from the same RAM slices
    private(set) var romStrings: [String] = []
    var loaded = false

    // key-edge state for button-word translation
    private var prevKeys: Set<UInt16> = []

    private init() {}

    func loadIfNeeded() {
        guard !loaded else { return }
        // fe_globals = 0x80110000..0x801A0000, fe_module_state = 0x803B0000..0x803C0000
        // of the game's SELECT MODE screen (the front-end module resident)
        var rq = standaloneRequest(stop: Int32(GCB_SA_MODESELECT))
        var g = [UInt8](repeating: 0, count: 0x90000), m = [UInt8](repeating: 0, count: 0x10000)
        let res = ResourceFolder.url.path
        guard gcb_standalone_read(res, &rq, 0x80110000, &g, g.count) == g.count,
              gcb_standalone_read(res, &rq, 0x803B0000, &m, m.count) == m.count else {
            FileHandle.standardError.write(Data("[fe] SELECT MODE state not reached (resources folder?)\n".utf8))
            return
        }
        g.withUnsafeBufferPointer { gb in
            m.withUnsafeBufferPointer { mb in fe_init(gb.baseAddress, mb.baseAddress) }
        }
        romStrings = (0..<374).map { String(cString: fe_str(Int32($0))) }
        loaded = true
        FileHandle.standardError.write(Data(String(format: "[fe] decompiled menu logic loaded on the game's SELECT MODE state (first string idx %d, selection %d)\n", fe_first_string_index(), fe_selection()).utf8))
    }

    /// Translate keyboard edges -> game button word, tick the decompiled
    /// input handler, return (selection, confirm) from ROM state.
    func tickModeSelect(pressed: Set<UInt16>, held: Set<UInt16>) -> (selection: Int, confirm: Int) {
        loadIfNeeded()
        guard loaded else { return (0, 0) }

        // button word: UP=0x800 (ArrowUp 126 / W), DOWN=0x4000 (ArrowDown 125 / S)
        var buttons: UInt32 = 0
        if pressed.contains(126) || pressed.contains(0) { buttons |= 0x800 }
        if pressed.contains(125) || pressed.contains(2) { buttons |= 0x4000 }
        fe_set_buttons(buttons, 0)

        // controller state: A bits (3) on Enter edge, B bit (0x400) on Esc edge
        var ctl: UInt32 = 0
        if pressed.contains(36) || pressed.contains(49) { ctl |= 3 }
        if pressed.contains(53) { ctl |= 0x400 }
        fe_set_ctl(ctl)

        fe_clear_confirm()
        fe_tick_mode_select()
        return (Int(fe_selection()), Int(fe_confirm()))
    }

    func clearConfirmForSwift() { fe_clear_confirm() }

    // MARK: - Decompiled main-menu draw (0x803ADDA8)

    struct FeDrawCmd {
        var type: Int      // 0=text 1=underline 2=quad
        var color: Int
        var font: Int      // 13 big / 10 small
        var centered: Bool
        var x: Int16
        var y: Int16
        var string: String
        var alpha: Float
        var quadArg: UInt32
    }

    func drawMainMenuCommands() -> [FeDrawCmd] {
        loadIfNeeded()
        guard loaded else { return [] }
        fe_draw_main_menu()
        var out: [FeDrawCmd] = []
        let n = fe_get_cmd_count()
        for i in 0..<n {
            var t = Int32(0), c = Int32(0), f = Int32(0), ce = Int32(0), si = Int32(0), d = UInt8(0)
            var x = Int16(0), y = Int16(0)
            var a = Float(0), q = UInt32(0)
            guard fe_get_cmd(Int32(i), &t, &c, &f, &ce, &x, &y, &si, &d, &a, &q) == 1 else { continue }
            var s = ""
            if d != 0 { s = String(UnicodeScalar(d)) }
            else if si == -2 { s = String(cString: fe_title_str()) }
            else if si >= 0 { s = String(cString: fe_str(si)) }
            let alpha = a < 0 ? 1.0 : a   /* ROM passes -1.0 for "no fade" */
            out.append(FeDrawCmd(type: Int(t), color: Int(c), font: Int(f),
                                 centered: ce != 0, x: x, y: y, string: s,
                                 alpha: alpha > 1.0 ? 1.0 : alpha, quadArg: q))
        }
        return out
    }

    var currentSelection: Int { Int(fe_selection()) }

    func itemActive(_ i: Int32) -> Bool {
        fe_item_active(i) != 0
    }

    /// Mode list strings from the ROM table (first index from the live menu def)
    func modeStrings() -> [String] {
        loadIfNeeded()
        let first = loaded ? Int(fe_first_string_index()) : 184
        var out: [String] = []
        for i in 0..<7 {
            let idx = first + i
            out.append(idx < romStrings.count ? romStrings[idx] : "")
        }
        return out
    }
}
