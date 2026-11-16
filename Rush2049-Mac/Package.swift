// swift-tools-version:5.9
import PackageDescription
import Foundation

// gamecore integration (docs/061 sec 2). gamecore is NOT copied into the app:
// scripts/build_gamecore.sh compiles it in place (../gamecore, its own
// Makefiles) and merges the archives into .gamecore/libgamecore_app.a, which
// the GameCoreBridge target links by path. GameCoreBridge's C includes the
// gamecore headers straight from ../gamecore.
//
// Tree switch (docs/121 sec. 3, docs/129): GC_TREE=gamecore (default, the frozen reference) | game (the updated
// version) | an absolute path. Build with the same GC_TREE for both steps: GC_TREE=game ./build.sh. Another tree
// than gamecore links .gamecore-<tree>/libgamecore_app.a (scripts/build_gamecore.sh writes it there).
let pkgDir = URL(fileURLWithPath: #filePath).deletingLastPathComponent().path
let gcTree = ProcessInfo.processInfo.environment["GC_TREE"].flatMap { $0.isEmpty ? nil : $0 } ?? "gamecore"
let gamecore = URL(fileURLWithPath: gcTree.hasPrefix("/") ? gcTree : pkgDir + "/../" + gcTree).standardizedFileURL.path
let gcTreeName = URL(fileURLWithPath: gamecore).lastPathComponent
let gcLibDir = pkgDir + (gcTreeName == "gamecore" ? "/.gamecore" : "/.gamecore-" + gcTreeName)
// the runtime headers (pp_rt.h): ported/rt in the porting-era layout, runtime/ in the subsystem layout (docs/133)
let gcRuntime = FileManager.default.fileExists(atPath: gamecore + "/ported/rt/pp_rt.h") ? gamecore + "/ported/rt" : gamecore + "/runtime"

let package = Package(
    name: "Rush2049",
    platforms: [
        .macOS(.v13)
    ],
    products: [
        .executable(
            name: "Rush2049",
            targets: ["Rush2049"]
        )
    ],
    dependencies: [],
    targets: [
        .target(
            name: "GameCoreBridge",
            path: "Sources/GameCoreBridge",
            cSettings: [
                .unsafeFlags([
                    "-std=gnu11", "-ffp-contract=off", "-fwrapv", "-fno-strict-aliasing", "-w",
                    "-I", gamecore, "-I", gamecore + "/core", "-I", gcRuntime,
                ])
            ],
            linkerSettings: [
                .unsafeFlags(["-L", gcLibDir, "-lgamecore_app"]),
                .linkedLibrary("z"),
            ]
        ),
        .executableTarget(
            name: "Rush2049",
            dependencies: ["GameCoreBridge"],
            path: "Sources",
            exclude: ["GameCoreBridge"]
            // No game data in the bundle: every asset is read from the single
            // resources folder Rush2049-Mac/Resources (docs/056 sec. 9,
            // Sources/Core/ResourceFolder.swift). No processed resources: the
            // renderer's Metal shaders are compiled from source at run time
            // (RenderHLE/RHLEShaders.swift).
        ),
        .testTarget(
            name: "Rush2049Tests",
            dependencies: ["GameCoreBridge"],
            path: "Tests/Rush2049Tests"
        ),
    ]
)
