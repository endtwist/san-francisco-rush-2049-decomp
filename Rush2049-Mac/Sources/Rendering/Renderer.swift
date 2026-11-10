import Metal
import MetalKit
import simd
import Foundation
import GameCoreBridge

// MARK: - Renderer (docs/061 sec. 5)
//
// Two display paths, switched at run time (G key, or RUSH_RENDER=hle):
//
//  1. STAND-IN scene (default): SceneAssets draws the extracted venue mesh and
//     the 13 car meshes at the poses the ROM physics writes to the mirror, with
//     a host chase camera. Not the game's draw code.
//  2. HLE (docs/065 phase 2): the game's own F3DEX2 frame display list, taken
//     from the RDRAM mirror (gcb_hle_frame -> gamecore/render rdl_run_frame),
//     drawn by Sources/RenderHLE (RHLERenderer) and shown in the MTKView.
//     LIVE (default, L toggles): gcb_step runs the game's own per-frame
//     gfx-task build (frame begin/draw/end, decompiled; docs/065 sec. 16) once
//     per game frame and that task is drawn. CAPTURED: the frame the ROM built
//     at capture time (the start image as loaded), frozen. Labelled on screen.
//
// The legacy Track-1 path (Renderer.loadTrackMesh: TEX-pointer textures.json,
// track1.json centreline, box car, fly-through) was removed: docs/062 keys
// broke its texture lookup and nothing in the gamecore app used it.

struct Vertex {
    var position: SIMD3<Float>
    var normal: SIMD3<Float>
    var texCoord: SIMD2<Float>
    var color: SIMD4<Float>
}

struct Uniforms {
    var viewMatrix: matrix_float4x4
    var projectionMatrix: matrix_float4x4
    var viewProjectionMatrix: matrix_float4x4
    var time: Float
    var padding: SIMD3<Float>
}

/// Host chase camera for the stand-in scene (the ROM camera is not ported).
struct GameCamera {
    var position = SIMD3<Float>(0, 0, 10)
    var target = SIMD3<Float>(0, 0, 0)
    var up = SIMD3<Float>(0, 0, 1)
    var aspectRatio: Float = 16.0 / 9.0
    var fov: Float = 70.0

    func viewMatrix() -> matrix_float4x4 {
        let f = normalize(target - position)
        let r = normalize(simd_cross(f, up))
        let u = simd_cross(r, f)
        return matrix_float4x4(
            SIMD4<Float>(r.x, u.x, -f.x, 0),
            SIMD4<Float>(r.y, u.y, -f.y, 0),
            SIMD4<Float>(r.z, u.z, -f.z, 0),
            SIMD4<Float>(-simd_dot(r, position), -simd_dot(u, position), simd_dot(f, position), 1)
        )
    }

    func projectionMatrix() -> matrix_float4x4 {
        let near: Float = 0.5, far: Float = 5000
        let ys = 1 / tan(fov * .pi / 360)
        let xs = ys / aspectRatio
        let zs = far / (near - far)
        return matrix_float4x4(
            SIMD4<Float>(xs, 0, 0, 0),
            SIMD4<Float>(0, ys, 0, 0),
            SIMD4<Float>(0, 0, zs, -1),
            SIMD4<Float>(0, 0, zs * near, 0)
        )
    }
}

/// HLE display path: gamecore/render draw list -> RenderHLE -> MTKView.
/// Probe (fast, main thread, every `every` frames) -> on a new content hash,
/// build (texture decode + docs/062 keys, on a copy of the mirror) and parse
/// the packed "RDLF" blob on a background queue -> RHLERenderer.encode() into
/// the MTKView's own render pass every frame (docs/065 sec. 12 app API).
final class HLEView {
    let rhle: RHLERenderer
    private let queue = DispatchQueue(label: "rush.hle", qos: .userInitiated)
    private var hash: UInt64 = 0
    private var shownHash: UInt64 = 0
    private(set) var task: UInt32 = 0
    private(set) var source: Int32 = 0
    private(set) var draws = 0
    private(set) var frame: RHLEFrame?
    private var lastProbe = -1000
    private var building = false
    private(set) var builds = 0
    private(set) var buildMs: Double = 0     // last background build (interp + texture decode + RDLF parse)
    private var lastStats = RHLERenderStats()

    // Draw-time interpolation (docs/065 sec. 17, docs/061 P6): the last two
    // built game frames (blend copies from gcb_hle_build_ex) and the gcb tick
    // each was ended at. Presentation only.
    struct Built { let frame: RHLEFrame; let blend: UnsafeMutableRawPointer?; let tick: Int; let source: Int32; let session: Int }
    private var prevB: Built?, curB: Built?
    var interpEnabled = ProcessInfo.processInfo.environment["RUSH_HLE_INTERP"] != "0"
    private(set) var blendStats = GcbBlendStats()
    private(set) var lastFactor: Double = 1
    private var vbuf = Data()
    private let traceInterp = ProcessInfo.processInfo.environment["RUSH_HLE_TRACE"] == "interp"
    private var encodes = 0, blendedEncodes = 0

    init?(device: MTLDevice) {
        guard let r = RHLERenderer(device: device, colorFormat: .bgra8Unorm, depthFormat: .depth32Float,
                                   resources: ResourceFolder.url) else { return nil }
        rhle = r
    }
    deinit { if let b = prevB?.blend { gcb_hle_blend_free(b) }; if let b = curB?.blend { gcb_hle_blend_free(b) } }

    func update(frameNo: Int, every: Int = 30) {
        guard !building else { return }
        let every = gcb_live_enabled() != 0 ? 1 : every   // live: a new game frame every 2 ticks
        if frameNo - lastProbe >= every {
            lastProbe = frameNo
            var h: UInt64 = 0
            draws = Int(gcb_hle_probe(&h, &task, &source))
            hash = h
            if ProcessInfo.processInfo.environment["RUSH_HLE_TRACE"] == "1" {
                FileHandle.standardError.write(Data(String(format: "[hle] frame %d probe: task %08X src %d draws %d hash %016llx\n", frameNo, task, source, draws, h).utf8))
            }
        }
        guard draws > 0, hash != shownHash else { return }
        building = true
        let snap = gcb_hle_snapshot(), t = task, h = hash, src = source, tick = gcb_live_frame_tick(), sess = gcb_session()
        queue.async { [weak self] in
            let t0 = CACurrentMediaTime()
            var blob: UnsafeMutablePointer<UInt8>? = nil
            var len = 0
            var bh: UnsafeMutableRawPointer? = nil
            _ = gcb_hle_build_ex(snap, t, &blob, &len, &bh)
            let data = blob.map { Data(bytes: $0, count: len) }
            gcb_hle_free(blob)
            let f = data.flatMap { try? RHLEFrame(packed: $0) }
            let ms = (CACurrentMediaTime() - t0) * 1000
            DispatchQueue.main.async {
                guard let self = self else { if let bh = bh { gcb_hle_blend_free(bh) }; return }
                self.buildMs = ms
                if let f = f {
                    self.frame = f; self.builds += 1
                    self.push(Built(frame: f, blend: bh, tick: tick, source: src, session: sess))
                    // dev: RUSH_HLE_DUMP=out.png also renders the frame offscreen (RHLERenderer.render)
                    if let p = ProcessInfo.processInfo.environment["RUSH_HLE_DUMP"], let px = self.rhle.render(f, width: 640, height: 476) {
                        _ = RHLEImage.writePNG(URL(fileURLWithPath: p), w: 640, h: 476, rgba: px)
                        let nz = (0..<min(f.textures.count, 50)).filter { (f.decodedPixels($0)?.count ?? 0) > 0 }.count
                        FileHandle.standardError.write(Data("[hle] offscreen dump \(p); textures \(f.textures.count), first-50 with pixels \(nz)\n".utf8))
                    }
                } else if let bh = bh { gcb_hle_blend_free(bh) }
                self.shownHash = h
                self.building = false
            }
        }
    }

    /// Keep the last two built frames; match the newer against the older.
    /// Arrival lag: a frame reaches the view only after its off-thread build
    /// (interpretation + texture decode), i.e. some ticks after the game ended
    /// it; the blend clock runs that much behind (EMA of the measured lag), so
    /// each new pair starts near f = 0 instead of arriving already at f = 1.
    private var lastPresentTick: Double?
    private(set) var arrivalLag: Double = 0
    private func push(_ b: Built) {
        if let T = lastPresentTick, b.source == 1 {
            let sample = max(0, T - Double(b.tick))
            arrivalLag = curB == nil ? sample : arrivalLag + 0.2 * (sample - arrivalLag)
        }
        if let old = prevB?.blend { gcb_hle_blend_free(old) }
        prevB = curB
        curB = b
        blendStats = GcbBlendStats()
        if let p = prevB, let pb = p.blend, let cb = b.blend, p.source == 1, b.source == 1, b.tick > p.tick, p.session == b.session {
            gcb_hle_blend_match(pb, cb, &blendStats)
        }
    }

    /// Blend factor for present time T (gcb ticks + accumulator fraction): the
    /// newest frame is reached one game-frame interval after it was ended.
    func factor(at T: Double?) -> Double? {
        guard interpEnabled, let T = T, let p = prevB, let c = curB, p.blend != nil, c.blend != nil,
              p.source == 1, c.source == 1, c.tick > p.tick, p.session == c.session else { return nil }
        return min(1, max(0, (T - arrivalLag - Double(c.tick)) / Double(c.tick - p.tick)))
    }

    /// Draw into the app's render pass (colour bgra8 + depth32F, drawable size).
    /// `presentTick`: gcb ticks + fraction at this display refresh (nil = no blend).
    func encode(into enc: MTLRenderCommandEncoder, width: Int, height: Int, presentTick: Double? = nil) {
        guard let f = frame else { return }
        rhle.config.aspect = Float(width) / Float(max(height, 1))   // widescreen: 3D widened, 2D 4:3 centred
        gcb_hle_set_aspect(rhle.config.aspect)                       // gamecore/render host view (x clip) for the next build
        rhle.stats = RHLERenderStats()
        var verts: Data? = nil
        lastFactor = 1
        if let T = presentTick { lastPresentTick = T }
        if let k = factor(at: presentTick), k < 1, let p = prevB, let c = curB, c.frame === f {
            let n = Int(gcb_hle_blend_nverts(c.blend)) * 40
            if vbuf.count != n { vbuf = Data(count: n) }
            var st = GcbBlendStats()
            let rc = vbuf.withUnsafeMutableBytes { gcb_hle_blend_verts(p.blend, c.blend, Float(k), $0.baseAddress!.assumingMemoryBound(to: UInt8.self), n, &st) }
            if rc >= 0 { verts = vbuf; lastFactor = k; blendStats.verts_blended = st.verts_blended }
        }
        if traceInterp {
            encodes += 1
            if verts != nil { blendedEncodes += 1 }
            if encodes % 120 == 0 {
                FileHandle.standardError.write(Data(String(format: "[hle] interp: %d of the last 120 refreshes blended; arrival lag %.2f ticks; last f=%.2f, %u/%u vertices, states %u (id %u near %u slot %u new %u snap %u)\n",
                    blendedEncodes, arrivalLag, lastFactor, blendStats.verts_blended, blendStats.verts, blendStats.xforms, blendStats.by_identity,
                    blendStats.by_nearest, blendStats.by_slot, blendStats.unmatched, blendStats.snapped).utf8))
                blendedEncodes = 0
            }
        }
        rhle.encode(f, into: enc, width: width, height: height, vertices: verts)
        lastStats = rhle.stats
    }

    var label: String {
        if frame == nil { return draws > 0 ? "HLE: building frame from the game DL (texture decode)..." : "HLE: no gfx task in RDRAM" }
        var li = GcbLiveInfo()
        gcb_live_info(&li)
        let src: String
        if source == 3 {
            src = "BOOT: the frame the game's own scheduler started (boot_run)"
        } else if source == 1 {
            src = String(format: "LIVE: game's own frame build, %ld frames, %ld faults, %ld stub calls in last build", li.frames, li.faults, li.stub_calls)
        } else {
            src = li.enabled != 0 ? "CAPTURED start image (live build not run yet)" : "CAPTURED start image (live off: L)"
        }
        let ip = interpEnabled ? String(format: "  interp f=%.2f (states %u: id %u slot %u new %u snap %u 2d %u)", lastFactor, blendStats.xforms,
                                        blendStats.by_identity, blendStats.by_slot, blendStats.unmatched, blendStats.snapped, blendStats.screen2d)
                               : "  interp off"
        return String(format: "HLE: task %08X, %d draws, %d tris, %d tex (%d from resources), %d builds (%.0f ms) - %@%@",
                      task, draws, lastStats.triangles, lastStats.texturesBound, lastStats.texturesSubstituted, builds, buildMs, src, ip)
    }
}

class Renderer {
    let device: MTLDevice
    let commandQueue: MTLCommandQueue
    let texturedPipelineState: MTLRenderPipelineState
    let depthState: MTLDepthStencilState
    var camera = GameCamera()

    // stand-in scene (docs/061): venue + every car pose from the RDRAM mirror
    lazy var scene = SceneAssets(device: device)
    var useScene = false
    struct CarPose { var body: Int; var pos: SIMD3<Float>; var fwd: SIMD3<Float>; var left: SIMD3<Float>; var up: SIMD3<Float> }
    var carPoses: [CarPose] = []
    var playerIndex = 0            // chase-camera target (pose from the mirror)
    var freeOrbit = false          // overview camera (screenshots of arenas)
    var meshTime: Float = 0

    // HLE path (G key / RUSH_RENDER=hle)
    var hleEnabled = ProcessInfo.processInfo.environment["RUSH_RENDER"] == "hle"
    private(set) var hle: HLEView?
    private var frameNo = 0
    /// gcb ticks + accumulator fraction at this display refresh (Game.renderTick);
    /// nil = no draw-time interpolation (boot path, menus)
    var presentTick: Double?
    var hleLabel: String? { hleEnabled ? (hle?.label ?? "HLE: renderer unavailable") : nil }

    init(width: Int, height: Int) {
        device = MTLCreateSystemDefaultDevice()!
        commandQueue = device.makeCommandQueue()!
        camera.aspectRatio = Float(width) / Float(height)
        depthState = Renderer.createDepthState(device: device)
        texturedPipelineState = try! Renderer.createPipelineState(device: device)
    }

    static func createPipelineState(device: MTLDevice) throws -> MTLRenderPipelineState {
        let library = try device.makeDefaultLibrary(bundle: Bundle.module)   // Rush2049.metal (code, not game data)
        let descriptor = MTLRenderPipelineDescriptor()
        descriptor.vertexFunction = library.makeFunction(name: "vertex_main")
        descriptor.fragmentFunction = library.makeFunction(name: "fragment_textured")
        descriptor.colorAttachments[0].pixelFormat = .bgra8Unorm
        descriptor.colorAttachments[0].isBlendingEnabled = true
        descriptor.colorAttachments[0].sourceRGBBlendFactor = .sourceAlpha
        descriptor.colorAttachments[0].destinationRGBBlendFactor = .oneMinusSourceAlpha
        descriptor.colorAttachments[0].sourceAlphaBlendFactor = .sourceAlpha
        descriptor.colorAttachments[0].destinationAlphaBlendFactor = .oneMinusSourceAlpha
        descriptor.depthAttachmentPixelFormat = .depth32Float
        return try device.makeRenderPipelineState(descriptor: descriptor)
    }

    static func createDepthState(device: MTLDevice) -> MTLDepthStencilState {
        let descriptor = MTLDepthStencilDescriptor()
        descriptor.depthCompareFunction = .less
        descriptor.isDepthWriteEnabled = true
        return device.makeDepthStencilState(descriptor: descriptor)!
    }

    func render(_ view: MTKView, deltaTime: Float) {
        frameNo += 1
        guard let drawable = view.currentDrawable, let commandBuffer = commandQueue.makeCommandBuffer(),
              let rpd = view.currentRenderPassDescriptor else { return }
        let showHLE = hleEnabled && useScene
        view.clearColor = useScene && !showHLE ? MTLClearColor(red: 0.35, green: 0.55, blue: 0.85, alpha: 1)
                                               : MTLClearColor(red: 0, green: 0, blue: 0, alpha: 1)
        rpd.colorAttachments[0].clearColor = view.clearColor
        camera.aspectRatio = Float(view.drawableSize.width / max(view.drawableSize.height, 1))
        if showHLE {
            if hle == nil { hle = HLEView(device: view.device ?? device) }
            hle?.update(frameNo: frameNo)
        }
        guard let enc = commandBuffer.makeRenderCommandEncoder(descriptor: rpd) else { return }
        enc.setDepthStencilState(depthState)
        let white = Self.whiteTexture(device: device)
        if showHLE {
            hle?.encode(into: enc, width: Int(view.drawableSize.width), height: Int(view.drawableSize.height), presentTick: presentTick)
        } else if useScene {
            if carPoses.indices.contains(playerIndex) { updateCamera(for: carPoses[playerIndex], deltaTime: deltaTime) }
            setUniforms(enc, vp: camera.projectionMatrix() * camera.viewMatrix())
            scene.drawVenue(encoder: enc, pipeline: texturedPipelineState, white: white)
            for (i, p) in carPoses.enumerated() {
                scene.drawCar(slot: i, body: p.body, pos: p.pos, fwd: p.fwd, left: p.left, up: p.up,
                              encoder: enc, pipeline: texturedPipelineState, white: white)
            }
        }
        // (menus: the overlay draws the ROM front end over a clear frame)
        enc.endEncoding()
        commandBuffer.present(drawable)
        commandBuffer.commit()
        if Screenshotter.shared.pending != nil, let ov = Screenshotter.shared.overlay {
            commandBuffer.waitUntilCompleted()
            Screenshotter.shared.capture(texture: drawable.texture, overlay: ov)
        }
    }

    func updateCamera(for car: CarPose, deltaTime: Float) {
        let p = car.pos
        if freeOrbit {
            meshTime += deltaTime
            let a = meshTime * 0.15
            camera.position = p + SIMD3<Float>(cos(a) * 140, sin(a) * 140, 90)
            camera.target = p
        } else {
            let fwd = car.fwd
            let cd = Float(ProcessInfo.processInfo.environment["RUSH_CAMDIST"] ?? "") ?? 24   // chase distance (ft)
            camera.position = p - fwd * cd + SIMD3<Float>(0, 0, cd * 10 / 24)
            camera.target = p + fwd * 30 + SIMD3<Float>(0, 0, 4)
        }
        camera.up = SIMD3<Float>(0, 0, 1)
    }

    func setUniforms(_ enc: MTLRenderCommandEncoder, vp: matrix_float4x4) {
        var u = Uniforms(viewMatrix: matrix_identity_float4x4, projectionMatrix: matrix_identity_float4x4,
                         viewProjectionMatrix: vp, time: 0, padding: SIMD3<Float>(0, 0, 0))
        enc.setVertexBytes(&u, length: MemoryLayout<Uniforms>.stride, index: 1)
    }

    private static var cachedWhite: MTLTexture? = nil
    static func whiteTexture(device: MTLDevice) -> MTLTexture {
        if let t = cachedWhite { return t }
        let desc = MTLTextureDescriptor()
        desc.width = 1; desc.height = 1
        desc.pixelFormat = .rgba8Unorm
        desc.usage = [.shaderRead]
        let tex = device.makeTexture(descriptor: desc)!
        let px: [UInt8] = [255, 255, 255, 255]
        px.withUnsafeBytes { tex.replace(region: MTLRegionMake2D(0, 0, 1, 1), mipmapLevel: 0, withBytes: $0.baseAddress!, bytesPerRow: 4) }
        cachedWhite = tex
        return tex
    }
}
