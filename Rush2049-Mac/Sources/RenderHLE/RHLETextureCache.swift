// RenderHLE — texture cache keyed by the references/display-lists-and-textures.md texture key.
//
// One Metal texture per KEY, persistent across frames, LRU-evicted by the
// frame it was last used in. A key is resolved in this order:
//   1. <resources>/textures/<KEY>.png          (any resolution: hi-res packs)
//   2. <resources>/textures/aliases.json       {"KEY": "OTHERKEY" | "file.png"}
//      (many keys -> one asset: animated / per-frame textures, references/display-lists-and-textures.md)
//   3. the texels the interpreter decoded from TMEM for this frame
// There is exactly one resources folder: no ROM step, no
// override layer; swapping an asset means replacing its file.
//
// A replacement is sampled in the ORIGINAL texel space: the shader divides by
// the decoded (w, h) of the key, so ST, tile shift/mask/mirror/clamp stay the
// game's and a 4x pack needs no UV changes. Replacements larger than the
// original get a Metal mip chain (trilinear) so minification does not alias;
// the N64 mip chain (G_TL_LOD) itself is still the game's tiles.

import Foundation
import Metal

public struct RHLETextureCacheStats {
    public var hits = 0, misses = 0, substituted = 0, evicted = 0, resident = 0
}

public final class RHLETextureCache {
    public struct Entry {
        public let texture: MTLTexture
        public let substituted: Bool
        public let mipmapped: Bool
        var lastFrame: UInt64
    }

    let device: MTLDevice
    let queue: MTLCommandQueue?
    public private(set) var resources: URL?
    var available: Set<UInt64> = []        // keys with a textures/<KEY>.png
    var aliases: [UInt64: String] = [:]   // key -> file name in textures/
    var entries: [UInt64: Entry] = [:]
    public var maxResident = 4096          // textures kept (LRU beyond this)
    /// Keys not seen for this many frames are dropped at endFrame()
    /// (animated water/ticker frames are distinct keys, references/display-lists-and-textures.md).
    public var maxIdleFrames: UInt64 = 600
    public private(set) var frame: UInt64 = 0
    public var stats = RHLETextureCacheStats()

    public init(device: MTLDevice, resources: URL?) {
        self.device = device
        queue = device.makeCommandQueue()
        setResources(resources)
    }

    /// (Re)index the resources folder. Called once at start-up and whenever
    /// the folder changes; never per frame.
    public func setResources(_ url: URL?) {
        resources = url
        available = []
        aliases = [:]
        entries.removeAll()
        guard let dir = url?.appendingPathComponent("textures") else { return }
        if let names = try? FileManager.default.contentsOfDirectory(atPath: dir.path) {
            for n in names where n.hasSuffix(".png") && n.count == 20 {
                if let k = UInt64(n.prefix(16), radix: 16) { available.insert(k) }
            }
        }
        if let d = try? Data(contentsOf: dir.appendingPathComponent("aliases.json")),
           let obj = try? JSONSerialization.jsonObject(with: d) as? [String: String] {
            for (k, v) in obj {
                guard let key = UInt64(k, radix: 16) else { continue }
                aliases[key] = v.hasSuffix(".png") ? v : v.uppercased() + ".png"
            }
        }
    }

    public func beginFrame() { frame += 1 }

    public func endFrame() {
        if entries.count > maxResident || frame % 60 == 0 {
            let cutoff = frame > maxIdleFrames ? frame - maxIdleFrames : 0
            var drop = entries.filter { $0.value.lastFrame < cutoff }.map { $0.key }
            if entries.count - drop.count > maxResident {
                let rest = entries.filter { $0.value.lastFrame >= cutoff }.sorted { $0.value.lastFrame < $1.value.lastFrame }
                drop += rest.prefix(entries.count - drop.count - maxResident).map { $0.key }
            }
            for k in drop { entries.removeValue(forKey: k) }
            stats.evicted += drop.count
        }
        stats.resident = entries.count
    }

    /// Whether the resources folder replaces `key` (directly or by alias).
    public func hasReplacement(_ key: UInt64) -> Bool { available.contains(key) || aliases[key] != nil }

    /// The Metal texture for texture-table entry `i` of `frame`.
    public func texture(_ i: Int, of frame: RHLEFrame) -> Entry? {
        guard i >= 0, i < frame.textures.count else { return nil }
        let info = frame.textures[i]
        if var e = entries[info.key] {
            e.lastFrame = self.frame
            entries[info.key] = e
            stats.hits += 1
            return e
        }
        stats.misses += 1
        var made: Entry?
        if let dir = resources?.appendingPathComponent("textures") {
            var file: String?
            if available.contains(info.key) { file = String(format: "%016llX.png", info.key) }
            else if let a = aliases[info.key] { file = a }
            if let f = file, let img = RHLEImage.loadPNG(dir.appendingPathComponent(f)) {
                let big = img.w > info.w || img.h > info.h
                if let t = upload(w: img.w, h: img.h, bytes: img.rgba, mipmapped: big) {
                    made = Entry(texture: t, substituted: true, mipmapped: big, lastFrame: self.frame)
                    stats.substituted += 1
                }
            }
        }
        if made == nil, let px = frame.decodedPixels(i), info.w > 0, info.h > 0 {
            let bytes = [UInt8](px)
            if let t = upload(w: info.w, h: info.h, bytes: bytes, mipmapped: false) {
                made = Entry(texture: t, substituted: false, mipmapped: false, lastFrame: self.frame)
            }
        }
        if let e = made { entries[info.key] = e }
        return made
    }

    func upload(w: Int, h: Int, bytes: [UInt8], mipmapped: Bool) -> MTLTexture? {
        let d = MTLTextureDescriptor.texture2DDescriptor(pixelFormat: .rgba8Unorm, width: w, height: h, mipmapped: mipmapped)
        d.usage = .shaderRead
        guard let t = device.makeTexture(descriptor: d) else { return nil }
        bytes.withUnsafeBytes { t.replace(region: MTLRegionMake2D(0, 0, w, h), mipmapLevel: 0, withBytes: $0.baseAddress!, bytesPerRow: w * 4) }
        if mipmapped, let cb = queue?.makeCommandBuffer(), let bl = cb.makeBlitCommandEncoder() {
            bl.generateMipmaps(for: t)
            bl.endEncoding()
            cb.commit()
        }
        return t
    }
}
