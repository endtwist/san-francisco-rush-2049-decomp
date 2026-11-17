import Metal
import MetalKit
import Foundation
import GameCoreBridge

// MARK: - Renderer
//
// ONE view (owner decision 2026-11-11,  "One renderer"): the
// game's own F3DEX2 frame display list, taken from the RDRAM mirror
// (gcb_hle_frame -> game/render rdl_run_frame), drawn by Sources/RenderHLE
// (RHLERenderer) into the MTKView. LIVE (default, L toggles): gcb_step runs the
// game's own per-frame gfx-task build (frame begin/draw/end, decompiled;
// references/display-lists-and-textures.md) once per game frame and that task is drawn. CAPTURED: the
// frame the ROM built at the session start, frozen. Labelled on screen.
// Kept from the live path: per-object model replacement (models/<OBJ>.glb,
// RHLEModels), texture replacement (textures/<KEY>.png, RHLETextureCache) and
// draw-time interpolation (HLEView below, I toggles, RUSH_HLE_INTERP=0 off).
//
// Removed: the extracted-mesh "stand-in" scene (SceneAssets: whole
// venue / car meshes placed at mirror poses with a host chase camera), its
// pose interpolator (Interp.swift), its Metal shader and the view switch
// (G key / RUSH_RENDER). The older Track-1 path (textures.json, track1.json)
// went before that.

/// Draw-time interpolation clock of the live view (references/display-lists-and-textures.md/061 P6):
/// which two game frames are blended at a display refresh, and how far.
/// Pure bookkeeping on the frames' end ticks (gcb_live_frame_tick), shared by
/// HLEView and RUSH_SELFTEST=interp. Presentation only.
///  - a pair = the last two frames pushed, both LIVE (source 1), same session
///    (gcb_session), the newer ended at a later tick;
///  - present time T = gcb ticks + the accumulator fraction (Game.updateRace);
///    f = clamp((T - lag - t1) / (t1 - t0), 0, 1): the newest frame is reached
///    one game-frame interval after it was ended;
///  - arrival lag: a frame reaches the view only after its off-thread build
///    (interpretation + texture decode), i.e. some ticks after the game ended
///    it; the clock runs that much behind (EMA of the measured lag), so each new
///    pair starts near f = 0 instead of arriving already at f = 1.
struct LiveBlendClock {
    struct Stamp: Equatable { let tick: Int; let source: Int32; let session: Int }
    private(set) var prev: Stamp?, cur: Stamp?
    private(set) var arrivalLag: Double = 0
    private var lastPresent: Double?

    /// the present time of this display refresh (nil: no blending this refresh)
    mutating func present(_ T: Double?) { if let T = T { lastPresent = T } }

    /// a newly built frame arrived
    mutating func push(_ s: Stamp) {
        if let T = lastPresent, s.source == 1 {
            let sample = max(0, T - Double(s.tick))
            arrivalLag = cur == nil ? sample : arrivalLag + 0.2 * (sample - arrivalLag)
        }
        prev = cur
        cur = s
    }

    var pairable: Bool {
        guard let p = prev, let c = cur else { return false }
        return p.source == 1 && c.source == 1 && c.tick > p.tick && p.session == c.session
    }

    func factor(at T: Double?) -> Double? {
        guard let T = T, pairable, let p = prev, let c = cur else { return nil }
        return min(1, max(0, (T - arrivalLag - Double(c.tick)) / Double(c.tick - p.tick)))
    }
}

/// HLE display path: game/render draw list -> RenderHLE -> MTKView.
/// Probe (fast, main thread, every `every` frames) -> on a new content hash,
/// build (texture decode + references/display-lists-and-textures.md keys, on a copy of the mirror) and parse
/// the packed "RDLF" blob on a background queue -> RHLERenderer.encode() into
/// the MTKView's own render pass every frame (references/display-lists-and-textures.md app API).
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

    // Draw-time interpolation (references/display-lists-and-textures.md/061 P6): the last two
    // built game frames (blend copies from gcb_hle_build_ex) and the gcb tick
    // each was ended at. Presentation only.
    struct Built { let frame: RHLEFrame; let blend: UnsafeMutableRawPointer?; let tick: Int; let source: Int32; let session: Int }
    private var prevB: Built?, curB: Built?
    var interpEnabled = true      // Renderer.interpEnabled sets it (I key, RUSH_HLE_INTERP)
    private(set) var blendStats = GcbBlendStats()
    private(set) var lastFactor: Double = 1
    private var vbuf = Data()
    private let traceInterp = ProcessInfo.processInfo.environment["RUSH_HLE_TRACE"] == "interp"
    private var encodes = 0, blendedEncodes = 0
    private let perfLog = ProcessInfo.processInfo.environment["RUSH_PERF"] == "1"
    private var perfAcc: Double = 0, perfN = 0, perfLast: Double = 0, perfGapMax: Double = 0, perfT0: Double = 0

    init?(device: MTLDevice) {
        guard let r = RHLERenderer(device: device, colorFormat: .bgra8Unorm, depthFormat: .depth32Float,
                                   resources: ResourceFolder.url) else { return nil }
        rhle = r
        // DEV-ONLY PROTOTYPE, not original (RUSH_XTRACK, references/arcade-and-dreamcast-editions.md): the arcade TRACK8 course model,
        // loaded and uploaded once, off the main thread (no stall of the tick / audio feed)
        if AppSettings.xtrack != nil {
            let u = URL(fileURLWithPath: AppSettings.xtrackGLB)
            r.xtDebug = ProcessInfo.processInfo.environment["RUSH_XTRACK_DEBUG"] == "1"
            let nomerge = ProcessInfo.processInfo.environment["RUSH_XTRACK_NOMERGE"] == "1"
            DispatchQueue.global(qos: .utility).async {
                let lt0 = CACurrentMediaTime()
                do { let m = try RHLEModelLibrary.loadGLB(url: u, device: device, name: "XTRACK_COURSE")
                     let mm = nomerge ? m : RHLEModelLibrary.merged(m, device: device)
                     FileHandle.standardError.write(Data("[xtrack] DEV PROTOTYPE: course model \(u.path): \(m.primitives.count) glTF primitives -> \(mm.primitives.count) draws, loaded in \(String(format: "%.2f", CACurrentMediaTime() - lt0)) s (once, background)\n".utf8))
                     DispatchQueue.main.async { r.xtCourse = mm } }
                catch { FileHandle.standardError.write(Data("[xtrack] cannot load \(u.path): \(error) (run tools/xtrack/proto_glb.py)\n".utf8)) }
            }
        }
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
        var xtE: SIMD3<Float>? = nil     // DEV-ONLY prototype (RUSH_XTRACK): camera eye at this snapshot
        if rhle.xtCourse != nil && gcb_xtrack_active() != 0 { var e: [Float] = [0, 0, 0]; if gcb_xtrack_eye(&e) != 0 { xtE = SIMD3(e[0], e[1], e[2]) } }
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
                    f.xtEye = xtE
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
    private(set) var clock = LiveBlendClock()
    var arrivalLag: Double { clock.arrivalLag }
    private func push(_ b: Built) {
        clock.push(.init(tick: b.tick, source: b.source, session: b.session))
        if let old = prevB?.blend { gcb_hle_blend_free(old) }
        prevB = curB
        curB = b
        blendStats = GcbBlendStats()
        if clock.pairable, let pb = prevB?.blend, let cb = b.blend { gcb_hle_blend_match(pb, cb, &blendStats) }
    }

    /// Blend factor for present time T (LiveBlendClock); nil = draw the newest frame as is.
    func factor(at T: Double?) -> Double? {
        guard interpEnabled, frame?.xtEye == nil, prevB?.blend != nil, curB?.blend != nil else { return nil }
        return clock.factor(at: T)
    }

    /// Draw into the app's render pass (colour bgra8 + depth32F, drawable size).
    /// `presentTick`: gcb ticks + fraction at this display refresh (nil = no blend).
    func encode(into enc: MTLRenderCommandEncoder, width: Int, height: Int, presentTick: Double? = nil) {
        guard let f = frame else { return }
        rhle.config.aspect = Float(width) / Float(max(height, 1))   // widescreen: 3D widened, 2D 4:3 centred
        gcb_hle_set_aspect(rhle.config.aspect)                       // game/render host view (x clip) for the next build
        rhle.stats = RHLERenderStats()
        var verts: Data? = nil
        lastFactor = 1
        clock.present(presentTick)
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
        let xt0 = CACurrentMediaTime()
        rhle.encode(f, into: enc, width: width, height: height, vertices: verts)
        lastStats = rhle.stats
        if perfLog {   // RUSH_PERF=1: CPU time of the frame encode + audio underruns (dev)
            perfAcc += CACurrentMediaTime() - xt0; perfN += 1
            if perfLast > 0 { perfGapMax = max(perfGapMax, xt0 - perfLast) }; perfLast = xt0
            if perfN == 240 {
                FileHandle.standardError.write(Data(String(format: "[perf] encode %.2f ms/frame avg over 240, max frame gap %.1f ms, %.1f fps; audio underrun frames %u, dropped %u, buffered %d; gcb ticks %ld\n", perfAcc / 240 * 1000, perfGapMax * 1000, 240 / max(1e-6, xt0 - perfT0), gcb_audio_underruns(), gcb_audio_dropped(), gcb_audio_buffered(), gcb_ticks()).utf8))
                perfAcc = 0; perfN = 0; perfGapMax = 0; perfT0 = xt0
            }
        }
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

    /// true while a game session is shown (race or the boot path); the menus
    /// of the Swift selector draw on the overlay over a cleared frame
    var active = false
    /// draw-time interpolation (I key; RUSH_HLE_INTERP=0 starts with it off)
    var interpEnabled = ProcessInfo.processInfo.environment["RUSH_HLE_INTERP"] != "0" {
        didSet { hle?.interpEnabled = interpEnabled }
    }
    private(set) var hle: HLEView?
    private var frameNo = 0
    /// gcb ticks + accumulator fraction at this display refresh (Game.updateRace);
    /// nil = no draw-time interpolation (boot path, fixed-step runs)
    var presentTick: Double?
    var hleLabel: String? { active ? (hle?.label ?? "HLE: renderer unavailable") : nil }

    init() {
        device = MTLCreateSystemDefaultDevice()!
        commandQueue = device.makeCommandQueue()!
    }

    func render(_ view: MTKView) {
        frameNo += 1
        guard let drawable = view.currentDrawable, let commandBuffer = commandQueue.makeCommandBuffer(),
              let rpd = view.currentRenderPassDescriptor else { return }
        view.clearColor = MTLClearColor(red: 0, green: 0, blue: 0, alpha: 1)
        rpd.colorAttachments[0].clearColor = view.clearColor
        if active {
            if hle == nil { hle = HLEView(device: view.device ?? device); hle?.interpEnabled = interpEnabled }
            hle?.update(frameNo: frameNo)
        }
        guard let enc = commandBuffer.makeRenderCommandEncoder(descriptor: rpd) else { return }
        if active {
            hle?.encode(into: enc, width: Int(view.drawableSize.width), height: Int(view.drawableSize.height), presentTick: presentTick)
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
}
