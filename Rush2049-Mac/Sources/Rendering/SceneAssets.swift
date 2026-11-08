import Foundation
import Metal
import simd
import CoreGraphics
import ImageIO

// MARK: - Venue + car assets (docs/050 / docs/053 resource files, docs/061)
//
// STAND-IN scene renderer (docs/061 sec. 5): draws whole-venue / whole-car
// meshes extracted by the content tools at the car poses the ROM physics
// writes to the mirror. It is not the game's draw code; the HLE renderer
// (RenderHLE, toggle G) is the path that interprets the game's own DLs.
//
// Everything comes from the single resources folder (ResourceFolder):
// meshes/<name>_mesh.json + meshes/<name>_textures.json (texture table keyed
// by docs/062 key: w, h, cms, cmt), pixels from textures/<KEY>.png (any
// resolution: UVs stay in the original texel space, so a hi-res PNG drops in).
// Texture wrap per group from the table's cms/cmt (0 wrap, 1 mirror, 2 clamp).

/// One triangle of a stand-in scene mesh (content extractors, docs/050/053).
struct MeshTriangle: Codable {
    var p: [[Float]]     // world-space positions (ft), ROM frame x east, y up, z south; [[x,y,z] x 3]
    var c: [[Float]]     // vertex colours 0-255; [[r,g,b,a] x 3]
    var uv: [[Float]]    // texture coords; [[u,v] x 3]
    var tex: String      // docs/062 texture key -> <resources>/textures/<KEY>.png
}
private struct MeshFile: Decodable { let triangles: [MeshTriangle] }

struct DrawGroup {
    let texture: MTLTexture?
    let sampler: MTLSamplerState
    let start: Int
    let count: Int
}

struct CarAsset {
    let local: [Vertex]          // car-local: (nose, left, up) in ft
    let groups: [DrawGroup]
}

final class SceneAssets {
    let device: MTLDevice
    private(set) var venueName = ""
    private(set) var venueBuffer: MTLBuffer?
    private(set) var venueGroups: [DrawGroup] = []
    private(set) var venueCenter = SIMD3<Float>(0, 0, 0)
    private var cars: [Int: CarAsset] = [:]
    private var carBuffers: [MTLBuffer?] = Array(repeating: nil, count: 8)
    private var carBufferBody: [Int] = Array(repeating: -1, count: 8)
    private var samplers: [Int: MTLSamplerState] = [:]

    init(device: MTLDevice) { self.device = device }

    private func log(_ s: String) { FileHandle.standardError.write(Data((s + "\n").utf8)) }

    private func url(_ name: String, _ ext: String) -> URL? { ResourceFolder.file("meshes", "\(name).\(ext)") }

    private func sampler(cms: Int, cmt: Int) -> MTLSamplerState {
        let key = cms * 4 + cmt
        if let s = samplers[key] { return s }
        func mode(_ m: Int) -> MTLSamplerAddressMode { m == 1 ? .mirrorRepeat : (m == 2 ? .clampToEdge : .repeat) }
        let d = MTLSamplerDescriptor()
        d.minFilter = .linear; d.magFilter = .nearest
        d.sAddressMode = mode(cms); d.tAddressMode = mode(cmt)
        let s = device.makeSamplerState(descriptor: d)!
        samplers[key] = s
        return s
    }

    private struct TexInfo { let key: String; let w: Int; let h: Int; let cms: Int; let cmt: Int }

    private func manifest(_ name: String) -> [String: TexInfo] {
        guard let u = url(name, "json"), let d = try? Data(contentsOf: u),
              let dict = try? JSONSerialization.jsonObject(with: d) as? [String: [String: Any]] else {
            log("[assets] manifest \(name).json not found — untextured"); return [:]
        }
        var out: [String: TexInfo] = [:]
        for (k, v) in dict {
            guard let w = v["w"] as? Int, let h = v["h"] as? Int else { continue }
            out[k] = TexInfo(key: (v["key"] as? String) ?? k, w: w, h: h, cms: (v["cms"] as? Int) ?? 0, cmt: (v["cmt"] as? Int) ?? 0)
        }
        return out
    }

    private var texCache: [String: MTLTexture] = [:]
    private func texture(_ info: TexInfo) -> MTLTexture? {
        if let t = texCache[info.key] { return t }
        guard let u = ResourceFolder.texture(key: info.key), let img = Self.loadPNG(u) else { return nil }
        let desc = MTLTextureDescriptor()
        desc.width = img.w; desc.height = img.h
        desc.pixelFormat = .rgba8Unorm; desc.usage = [.shaderRead]; desc.storageMode = .shared
        guard let tex = device.makeTexture(descriptor: desc) else { return nil }
        img.rgba.withUnsafeBytes { tex.replace(region: MTLRegionMake2D(0, 0, img.w, img.h), mipmapLevel: 0, withBytes: $0.baseAddress!, bytesPerRow: img.w * 4) }
        texCache[info.key] = tex
        return tex
    }

    /// PNG -> straight-alpha RGBA8 (CoreGraphics draws premultiplied; undone).
    static func loadPNG(_ url: URL) -> (w: Int, h: Int, rgba: [UInt8])? {
        guard let src = CGImageSourceCreateWithURL(url as CFURL, nil),
              let img = CGImageSourceCreateImageAtIndex(src, 0, nil) else { return nil }
        let w = img.width, h = img.height
        var buf = [UInt8](repeating: 0, count: w * h * 4)
        let ok: Bool = buf.withUnsafeMutableBytes { p in
            guard let ctx = CGContext(data: p.baseAddress, width: w, height: h, bitsPerComponent: 8, bytesPerRow: w * 4,
                                      space: CGColorSpace(name: CGColorSpace.sRGB)!,
                                      bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue) else { return false }
            ctx.setBlendMode(.copy)
            ctx.draw(img, in: CGRect(x: 0, y: 0, width: w, height: h))
            return true
        }
        guard ok else { return nil }
        for i in stride(from: 0, to: buf.count, by: 4) {
            let a = Int(buf[i + 3])
            if a > 0 && a < 255 { for k in 0..<3 { buf[i + k] = UInt8(min(255, (Int(buf[i + k]) * 255 + a / 2) / a)) } }
        }
        return (w, h, buf)
    }

    /// Build vertices grouped by texture. `xf` maps a ROM-space point to the target frame.
    private func build(_ tris: [MeshTriangle], _ tex: [String: TexInfo], xf: (SIMD3<Float>) -> SIMD3<Float>) -> ([Vertex], [DrawGroup], Int) {
        var byTex: [String: [MeshTriangle]] = [:]
        for t in tris { byTex[t.tex, default: []].append(t) }
        var verts: [Vertex] = []; verts.reserveCapacity(tris.count * 3)
        var groups: [DrawGroup] = []; var fails = 0
        for (key, ts) in byTex.sorted(by: { $0.key < $1.key }) {
            let info = tex[key]
            let tw = Float(info?.w ?? 1), th = Float(info?.h ?? 1)
            let start = verts.count
            for t in ts {
                let p = (0..<3).map { xf(SIMD3<Float>(t.p[$0][0], t.p[$0][1], t.p[$0][2])) }
                var n = simd_normalize(simd_cross(p[1] - p[0], p[2] - p[0]))
                if !n.x.isFinite { n = SIMD3(0, 0, 1) }
                for k in 0..<3 {
                    verts.append(Vertex(position: p[k], normal: n,
                                        texCoord: SIMD2(t.uv[k][0] / 32 / tw, t.uv[k][1] / 32 / th),
                                        color: SIMD4(t.c[k][0] / 255, t.c[k][1] / 255, t.c[k][2] / 255, t.c[k][3] / 255)))
                }
            }
            var tx: MTLTexture? = nil
            if let i = info { tx = texture(i); if tx == nil { fails += 1 } }
            groups.append(DrawGroup(texture: tx, sampler: sampler(cms: info?.cms ?? 0, cmt: info?.cmt ?? 0), start: start, count: verts.count - start))
        }
        return (verts, groups, fails)
    }

    @discardableResult
    func loadVenue(_ name: String) -> Bool {
        if name == venueName && venueBuffer != nil { return true }
        guard let u = url("\(name)_mesh", "json"), let d = try? Data(contentsOf: u),
              let mesh = try? JSONDecoder().decode(MeshFile.self, from: d) else {
            log("[assets] \(name)_mesh.json missing/undecodable"); return false
        }
        let tex = manifest("\(name)_textures")
        // ROM venue frame (x east, y up, z south) -> app (x, z, y)
        let (v, g, fails) = build(mesh.triangles, tex) { SIMD3($0.x, $0.z, $0.y) }
        venueBuffer = device.makeBuffer(bytes: v, length: max(1, v.count) * MemoryLayout<Vertex>.stride, options: .storageModeShared)
        venueGroups = g
        var lo = SIMD3<Float>(repeating: .greatestFiniteMagnitude), hi = -lo
        for x in v { lo = simd_min(lo, x.position); hi = simd_max(hi, x.position) }
        venueCenter = (lo + hi) / 2
        venueName = name
        log("[assets] venue \(name): \(mesh.triangles.count) tris, \(g.count) texture groups, \(tex.count) manifest entries, \(fails) texture load failures")
        return true
    }

    func carAsset(_ body: Int) -> CarAsset? {
        if let a = cars[body] { return a }
        let name = String(format: "car_%02d", body)
        guard let u = url("\(name)_mesh", "json"), let d = try? Data(contentsOf: u),
              let mesh = try? JSONDecoder().decode(MeshFile.self, from: d) else {
            log("[assets] \(name)_mesh.json missing"); return nil
        }
        let tex = manifest("\(name)_textures")
        // ROM car-local (1/16 ft): x = body x (row0), y = up (row1), z = nose (row2)
        // -> (nose, bodyX, up) so it transforms with (fwd, left, up) columns
        let (v, g, fails) = build(mesh.triangles, tex) { SIMD3($0.z / 16, $0.x / 16, $0.y / 16) }
        let a = CarAsset(local: v, groups: g)
        cars[body] = a
        log("[assets] car \(name): \(mesh.triangles.count) tris, \(g.count) groups, \(fails) texture load failures")
        return a
    }

    /// Transform car `body` into world buffer slot `slot` and draw it.
    func drawCar(slot: Int, body: Int, pos: SIMD3<Float>, fwd: SIMD3<Float>, left: SIMD3<Float>, up: SIMD3<Float>,
                 encoder: MTLRenderCommandEncoder, pipeline: MTLRenderPipelineState, white: MTLTexture) {
        guard slot < carBuffers.count, let a = carAsset(body), !a.local.isEmpty else { return }
        if carBufferBody[slot] != body || carBuffers[slot] == nil {
            carBuffers[slot] = device.makeBuffer(length: a.local.count * MemoryLayout<Vertex>.stride, options: .storageModeShared)
            carBufferBody[slot] = body
        }
        guard let buf = carBuffers[slot] else { return }
        let ptr = buf.contents().bindMemory(to: Vertex.self, capacity: a.local.count)
        for i in 0..<a.local.count {
            var v = a.local[i]
            let p = v.position, n = v.normal
            v.position = pos + fwd * p.x + left * p.y + up * p.z
            v.normal = fwd * n.x + left * n.y + up * n.z
            ptr[i] = v
        }
        draw(buf, a.groups, encoder: encoder, pipeline: pipeline, white: white)
    }

    func drawVenue(encoder: MTLRenderCommandEncoder, pipeline: MTLRenderPipelineState, white: MTLTexture) {
        guard let b = venueBuffer else { return }
        draw(b, venueGroups, encoder: encoder, pipeline: pipeline, white: white)
    }

    private func draw(_ b: MTLBuffer, _ groups: [DrawGroup], encoder: MTLRenderCommandEncoder, pipeline: MTLRenderPipelineState, white: MTLTexture) {
        encoder.setRenderPipelineState(pipeline)
        encoder.setVertexBuffer(b, offset: 0, index: 0)
        for g in groups where g.count > 0 {
            encoder.setFragmentSamplerState(g.sampler, index: 0)
            encoder.setFragmentTexture(g.texture ?? white, index: 0)
            encoder.drawPrimitives(type: .triangle, vertexStart: g.start, vertexCount: g.count)
        }
    }
}
