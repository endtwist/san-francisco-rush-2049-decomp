import AppKit
import Foundation

// MARK: - The single resources folder
//
// The app reads every asset from ONE folder, extracted from the user's own ROM by ./extract.sh
// (tools/extract/extract_rom.py). Layout (Resources/README.md):
//
//   data/MANIFEST.txt, data/res/NNN_*.bin, data/code/...   the cartridge reads of the game
//   ui/                        the debug overlay's fonts
//   textures/<KEY>.png         optional replacement textures (references/display-lists-and-textures.md key)
//   models/<OBJ>[_LOD<n>].glb  optional per-object meshes
//   dev/                       self-test data
//
// Location, first that holds data/MANIFEST.txt: $RUSH_RESOURCES; <executable dir>/Resources;
// <app bundle>/Contents/Resources/Resources; Rush2049-Mac/Resources (dev tree);
// ~/Library/Application Support/Rush2049/Resources (written by the app's own extraction, `locate()`).
enum ResourceFolder {
    static let appSupport = FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0]
        .appendingPathComponent("Rush2049/Resources")

    static private(set) var url: URL = search() ?? appSupport

    static var found: Bool { hasData(url) }

    static func hasData(_ u: URL) -> Bool {
        FileManager.default.fileExists(atPath: u.appendingPathComponent("data/MANIFEST.txt").path)
    }

    static func search() -> URL? {
        var cands: [URL] = []
        if let e = ProcessInfo.processInfo.environment["RUSH_RESOURCES"], !e.isEmpty {
            cands.append(URL(fileURLWithPath: e))
        }
        let exe = URL(fileURLWithPath: CommandLine.arguments[0]).resolvingSymlinksInPath().deletingLastPathComponent()
        cands.append(exe.appendingPathComponent("Resources"))
        if let r = Bundle.main.resourceURL { cands.append(r.appendingPathComponent("Resources")) }
        cands.append(devTree.appendingPathComponent("Rush2049-Mac/Resources"))
        cands.append(appSupport)
        return cands.first(where: hasData)
    }

    /// The repository root (this file is Rush2049-Mac/Sources/Core/ResourceFolder.swift).
    static let devTree = URL(fileURLWithPath: #filePath).deletingLastPathComponent()
        .appendingPathComponent("../../..").standardized

    /// No resources: asks for the user's ROM, extracts it into Application Support with
    /// tools/extract/extract_rom.py, and points the app there. Returns false if the user cancels.
    static func locate() -> Bool {
        let script = devTree.appendingPathComponent("tools/extract/extract_rom.py")
        var problem: String? = FileManager.default.fileExists(atPath: script.path)
            ? nil : "The extractor (tools/extract/extract_rom.py) was not found next to this build."
        while true {
            if let p = problem {
                let a = NSAlert()
                a.messageText = "Could not extract the game data"
                a.informativeText = p
                a.addButton(withTitle: "Choose Another File")
                a.addButton(withTitle: "Quit")
                if a.runModal() != .alertFirstButtonReturn { return false }
            }
            let panel = NSOpenPanel()
            panel.title = "Locate your San Francisco Rush 2049 (USA) ROM"
            panel.message = "Locate your San Francisco Rush 2049 (USA) ROM (.z64, .n64 or .v64). "
                + "The game data is extracted from it into ~/Library/Application Support/Rush2049."
            panel.prompt = "Extract"
            panel.allowsMultipleSelection = false
            panel.canChooseDirectories = false
            NSApp.activate(ignoringOtherApps: true)
            guard panel.runModal() == .OK, let rom = panel.url else { return false }
            let p = Process()
            p.executableURL = URL(fileURLWithPath: "/usr/bin/env")
            p.arguments = ["python3", script.path, rom.path, "--out", appSupport.path]
            let err = Pipe()
            p.standardError = err
            do { try p.run() } catch { problem = "Python 3 could not be started: \(error.localizedDescription)"; continue }
            p.waitUntilExit()
            let msg = String(data: err.fileHandleForReading.readDataToEndOfFile(), encoding: .utf8) ?? ""
            if p.terminationStatus == 0 && hasData(appSupport) {
                url = appSupport
                return true
            }
            problem = msg.replacingOccurrences(of: "extract: ", with: "").trimmingCharacters(in: .whitespacesAndNewlines)
            if problem!.isEmpty { problem = "The extractor stopped with status \(p.terminationStatus)." }
        }
    }

    /// <folder>/<sub>/<name> if present.
    static func file(_ sub: String, _ name: String) -> URL? {
        let u = url.appendingPathComponent(sub).appendingPathComponent(name)
        return FileManager.default.fileExists(atPath: u.path) ? u : nil
    }

    static func texture(key: String) -> URL? { file("textures", "\(key).png") }
}
