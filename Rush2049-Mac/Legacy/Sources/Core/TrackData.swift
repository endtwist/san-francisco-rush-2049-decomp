import Foundation

/// Track geometry data extracted from Rush 2049 ROM
/// Based on runtime RAM dump analysis (docs/017-track-geometry-extraction.md)

// MARK: - Track Header

/// Track header structure (STHEADERTYP from arcade source)
struct TrackHeader {
    var treeBytes: Int32      // Size of tree data in bytes
    var treeCount: Int32      // Number of tree nodes
    var surfaceCount: Int32   // Number of surfaces
    var vertexCount: Int32    // Number of vertices
    var pathCount: Int32      // Number of path points
    var surfaceListCount: Int32  // Number of surface list entries
    var vertexListCount: Int32   // Number of vertex list entries
    var startPos: SIMD3<Float>   // Start position (fixed point)
    var startUVS: [[Float]]      // Start orientation matrix [3][3]
    var pathStart: Int16       // First path point index
    var pathEnd: Int16         // Last path point index
    var pathLoop: Int16        // Loop point for lap counting
}

// MARK: - Path Point

/// 3D path point defining the track centerline
struct PathPoint {
    var position: SIMD3<Float>  // World position (feet)
    var width: Float            // Road width at this point (feet)
    
    init(x: Float, y: Float, z: Float, width: Float) {
        self.position = SIMD3<Float>(x, y, z)
        self.width = width
    }
}

// MARK: - Minimap Point

/// 2D minimap point (delta-encoded)
struct MinimapPoint {
    var x: Int16
    var y: Int16
    
    // Computed cumulative position
    var cumulativeX: Int16 { x }
    var cumulativeY: Int16 { y }
}

// MARK: - Vertex

/// Local vertex position (relative to path point)
struct TrackVertex {
    var position: SIMD3<Float>  // Local coordinates (feet)
    
    init(x: Float, y: Float, z: Float) {
        self.position = SIMD3<Float>(x, y, z)
    }
}

// MARK: - Surface

/// Road surface definition (SURFTYP from arcade source)
struct TrackSurface {
    var flags: UInt16           // Surface type and rendering flags
    var soundFlags: UInt16      // Sound effect flags
    var cutFlags: UInt16        // Shortcut detection flags
    var uvs: [[Int16]]          // Surface orientation matrix [3][3]
    var vertexListIndex: Int32  // Vertex list index
}

// MARK: - Surface Tree Node

/// Quadtree node for spatial partitioning (STREETYP from arcade source)
struct SurfaceTreeNode {
    var parent: Int32           // Parent node index
    var minX: Int32             // Minimum X bound
    var maxX: Int32             // Maximum X bound
    var minY: Int32             // Minimum Y bound
    var maxY: Int32             // Maximum Y bound
    var children: [Int32]       // Child nodes (quadtree, 4 entries)
}

// MARK: - Track Data Container

/// Complete track geometry data
struct TrackData {
    var name: String
    var header: TrackHeader
    var minimapPoints: [MinimapPoint]
    var pathPoints: [PathPoint]
    var vertices: [TrackVertex]
    var surfaces: [TrackSurface]
    var treeNodes: [SurfaceTreeNode]
    var surfaceLists: [UInt16]
    var vertexLists: [UInt16]
    
    // Computed properties
    var trackLength: Float {
        var total: Float = 0
        guard pathPoints.count > 1 else { return total }
        for i in 1..<pathPoints.count {
            let p0 = pathPoints[i-1].position
            let p1 = pathPoints[i].position
            let dx = p1.x - p0.x
            let dz = p1.z - p0.z
            total += sqrt(dx*dx + dz*dz)
        }
        return total
    }
    
    var trackLengthMiles: Float {
        return trackLength / 5280.0
    }
    
    var boundingBox: (min: SIMD3<Float>, max: SIMD3<Float>) {
        guard !pathPoints.isEmpty else {
            return (min: SIMD3<Float>(0,0,0), max: SIMD3<Float>(0,0,0))
        }
        
        var minX = pathPoints[0].position.x
        var minY = pathPoints[0].position.y
        var minZ = pathPoints[0].position.z
        var maxX = pathPoints[0].position.x
        var maxY = pathPoints[0].position.y
        var maxZ = pathPoints[0].position.z
        
        for point in pathPoints {
            minX = min(minX, point.position.x)
            minY = min(minY, point.position.y)
            minZ = min(minZ, point.position.z)
            maxX = max(maxX, point.position.x)
            maxY = max(maxY, point.position.y)
            maxZ = max(maxZ, point.position.z)
        }
        
        return (
            min: SIMD3<Float>(minX, minY, minZ),
            max: SIMD3<Float>(maxX, maxY, maxZ)
        )
    }
}

// MARK: - Track Data Loading

extension TrackData {
    /// Load track data from JSON file (extracted from ROM)
    static func load(from url: URL) throws -> TrackData {
        let data = try Data(contentsOf: url)
        let json = try JSONSerialization.jsonObject(with: data) as? [String: Any]
        
        guard let json = json else {
            throw NSError(domain: "TrackData", code: 1, userInfo: [NSLocalizedDescriptionKey: "Invalid JSON"])
        }
        
        // Load name
        let name = json["track"] as? String ?? "Unknown Track"
        
        // Load minimap points
        var minimapPoints: [MinimapPoint] = []
        if let minimap = json["minimap"] as? [String: Any],
           let points = minimap["points"] as? [[Float]] {
            for p in points {
                minimapPoints.append(MinimapPoint(x: Int16(p[0]), y: Int16(p[1])))
            }
        }
        
        // Load path points
        var pathPoints: [PathPoint] = []
        if let path = json["path"] as? [String: Any],
           let points = path["points"] as? [[Float]] {
            for p in points {
                if p.count >= 4 {
                    pathPoints.append(PathPoint(
                        x: p[0], y: p[1], z: p[2], width: p[3]
                    ))
                }
            }
        }
        
        // Load vertices
        var vertices: [TrackVertex] = []
        if let vertexData = json["vertices"] as? [String: Any],
           let points = vertexData["points"] as? [[Float]] {
            for p in points {
                if p.count >= 3 {
                    vertices.append(TrackVertex(x: p[0], y: p[1], z: p[2]))
                }
            }
        }
        
        // Create header with defaults
        var header = TrackHeader(
            treeBytes: 0,
            treeCount: 0,
            surfaceCount: 0,
            vertexCount: Int32(vertices.count),
            pathCount: Int32(pathPoints.count),
            surfaceListCount: 0,
            vertexListCount: 0,
            startPos: SIMD3<Float>(0, 0, 0),
            startUVS: [[1,0,0],[0,1,0],[0,0,1]],
            pathStart: 0,
            pathEnd: Int16(pathPoints.count - 1),
            pathLoop: 0
        )
        
        return TrackData(
            name: name,
            header: header,
            minimapPoints: minimapPoints,
            pathPoints: pathPoints,
            vertices: vertices,
            surfaces: [],
            treeNodes: [],
            surfaceLists: [],
            vertexLists: []
        )
    }
    
    /// Create a sample track for testing
    static func sampleTrack() -> TrackData {
        // Create a simple oval track
        var pathPoints: [PathPoint] = []
        let radius: Float = 500.0
        let segments = 32
        
        for i in 0..<segments {
            let angle = Float(i) * .pi * 2 / Float(segments)
            let x = cos(angle) * radius
            let z = sin(angle) * radius
            pathPoints.append(PathPoint(x: x, y: 0, z: z, width: 20.0))
        }
        
        var header = TrackHeader(
            treeBytes: 0,
            treeCount: 0,
            surfaceCount: 0,
            vertexCount: 0,
            pathCount: Int32(pathPoints.count),
            surfaceListCount: 0,
            vertexListCount: 0,
            startPos: SIMD3<Float>(0, 0, 0),
            startUVS: [[1,0,0],[0,1,0],[0,0,1]],
            pathStart: 0,
            pathEnd: Int16(pathPoints.count - 1),
            pathLoop: 0
        )
        
        return TrackData(
            name: "Sample Oval",
            header: header,
            minimapPoints: [],
            pathPoints: pathPoints,
            vertices: [],
            surfaces: [],
            treeNodes: [],
            surfaceLists: [],
            vertexLists: []
        )
    }
}

// MARK: - Track Mesh (real ROM-extracted geometry)

/// One triangle of world-space track geometry extracted from the ROM's track file.
struct MeshTriangle: Codable {
    /// World-space positions (ft), track frame: x=east, y=up, z=south. [[x,y,z] × 3]
    var p: [[Float]]
    /// Vertex colors 0-255. [[r,g,b,a] × 3]
    var c: [[Float]]
    /// Texture coords. [[u,v] × 3]
    var uv: [[Float]]
    /// docs/062 texture key (16 hex digits) -> <resources>/textures/<KEY>.png
    var tex: String
}

