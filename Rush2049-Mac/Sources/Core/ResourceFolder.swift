import Foundation

// MARK: - The single resources folder
//
// The app reads every asset from ONE folder. There is no ROM step at launch,
// no SwiftPM resource bundle for game data, and no override layer: swapping an
// asset means replacing its file here. Layout (Resources/README.md):
//
//   textures/<KEY>.png         extracted textures, references/display-lists-and-textures.md key (any resolution)
//   models/<OBJ>[_LOD<n>].glb  per-object meshes (none yet; references/display-lists-and-textures.md)
//   (no meshes/: the extracted whole-venue / car meshes are content-tool data in tools/content/meshes)
//   ui/  dev/                  ROM font, self-test data
// (no RAM snapshots: every venue, the menus and the front-end state start from
// the game's own code, references/rom-and-resources.md)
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
