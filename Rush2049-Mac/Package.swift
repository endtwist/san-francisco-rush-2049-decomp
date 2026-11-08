// swift-tools-version:5.9
import PackageDescription
import Foundation

// gamecore integration (docs/061 sec 2). gamecore is NOT copied into the app:
// scripts/build_gamecore.sh compiles it in place (../gamecore, its own
// Makefiles) and merges the archives into .gamecore/libgamecore_app.a, which
// the GameCoreBridge target links by path. GameCoreBridge's C includes the
// gamecore headers straight from ../gamecore.
let pkgDir = URL(fileURLWithPath: #filePath).deletingLastPathComponent().path
let gamecore = URL(fileURLWithPath: pkgDir + "/../gamecore").standardizedFileURL.path
let gcLibDir = pkgDir + "/.gamecore"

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
                    "-I", gamecore, "-I", gamecore + "/core", "-I", gamecore + "/ported/rt",
                ])
            ],
            linkerSettings: [
                .unsafeFlags(["-L", gcLibDir, "-lgamecore_app"]),
                .linkedLibrary("z"),
            ]
        ),
        .target(
            name: "RushFrontend",
            path: "Sources/RushFrontend"
        ),
        .executableTarget(
            name: "Rush2049",
            dependencies: ["GameCoreBridge", "RushFrontend"],
            path: "Sources",
            exclude: ["GameCoreBridge", "RushFrontend"]
            // No game data in the bundle: every asset is read from the single
            // resources folder Rush2049-Mac/Resources (docs/056 sec. 9,
            // Sources/Core/ResourceFolder.swift). Rush2049.metal is the only
            // processed resource (SwiftPM compiles it automatically).
        ),
        .testTarget(
            name: "Rush2049Tests",
            dependencies: ["GameCoreBridge"],
            path: "Tests/Rush2049Tests"
        ),
    ]
)
