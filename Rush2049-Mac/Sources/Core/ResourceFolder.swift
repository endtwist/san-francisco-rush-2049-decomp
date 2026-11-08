import Foundation

// MARK: - The single resources folder (docs/056 sec. 9, docs/061 sec. 1)
//
// The app reads every asset from ONE folder. There is no ROM step at launch,
// no SwiftPM resource bundle for game data, and no override layer: swapping an
// asset means replacing its file here. Layout (Resources/README.md):
//
//   textures/<KEY>.png         extracted textures, docs/062 key (any resolution)
//   models/<OBJ>[_LOD<n>].glb  per-object meshes (none yet; docs/065 sec. 6)
//   meshes/<name>_mesh.json    stand-in scene meshes (venues, cars) + <name>_textures.json
//   start/snap_*.gz            start-state RDRAM images (stand-in for boot / race init)
//   frontend/  ui/  dev/       front-end RAM slices + strings, ROM font, self-test data
//   data/<id>.bin              game data resources served behind 0x80097164 (data lane)
//
// Location, first that exists: $RUSH_RESOURCES; <executable dir>/Resources;
// <app bundle>/Contents/Resources/Resources; Rush2049-Mac/Resources (dev tree).
enum ResourceFolder {
    static let url: URL = {
        let fm = FileManager.default
        var cands: [URL] = []
        if let e = ProcessInfo.processInfo.environment["RUSH_RESOURCES"], !e.isEmpty {
            cands.append(URL(fileURLWithPath: e))
        }
        let exe = URL(fileURLWithPath: CommandLine.arguments[0]).resolvingSymlinksInPath().deletingLastPathComponent()
        cands.append(exe.appendingPathComponent("Resources"))
        if let r = Bundle.main.resourceURL { cands.append(r.appendingPathComponent("Resources")) }
        // dev tree: this file is Rush2049-Mac/Sources/Core/ResourceFolder.swift
        cands.append(URL(fileURLWithPath: #filePath).deletingLastPathComponent()
            .appendingPathComponent("../../Resources").standardized)
        for c in cands where fm.fileExists(atPath: c.appendingPathComponent("textures").path) { return c }
        FileHandle.standardError.write(Data("[resources] no resources folder found (set RUSH_RESOURCES)\n".utf8))
        return cands.last!
    }()

    /// <folder>/<sub>/<name> if present.
    static func file(_ sub: String, _ name: String) -> URL? {
        let u = url.appendingPathComponent(sub).appendingPathComponent(name)
        return FileManager.default.fileExists(atPath: u.path) ? u : nil
    }

    static func texture(key: String) -> URL? { file("textures", "\(key).png") }
}
