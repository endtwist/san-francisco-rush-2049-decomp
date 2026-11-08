import Foundation

// MARK: - Track Generation

func generateSanFranciscoTrack() -> Track {
    var track = Track()
    track.name = "San Francisco"
    
    // Generate a winding track through the city
    // Using a combination of straights and curves
    
    let numSegments = 200
    var segments: [TrackSegment] = []
    
    // Track layout: Start on Embarcadero, loop through city, finish at Transamerica
    let waypoints: [(x: f32, z: f32, width: f32, bank: f32)] = [
        // Start/finish line
        (0, 0, 40, 0),
        // Embarcadero straight
        (0, 500, 40, 0),
        // Turn onto Market St
        (200, 700, 35, -0.1),
        (400, 700, 35, 0),
        // Union Square loop
        (400, 500, 30, -0.15),
        (200, 300, 30, 0),
        (0, 300, 30, 0.1),
        (-200, 500, 35, 0),
        // Chinatown hairpin
        (-200, 800, 25, 0),
        (-100, 1000, 30, 0.2),
        (100, 1000, 30, -0.1),
        // North Beach
        (300, 800, 35, 0),
        // Lombard St curves
        (400, 600, 25, -0.2),
        (300, 400, 25, 0.2),
        (200, 200, 30, 0),
        // Financial District
        (100, 0, 35, 0),
        // Back to start
        (0, 0, 40, 0)
    ]
    
    // Interpolate between waypoints
    for i in 0..<waypoints.count - 1 {
        let start = waypoints[i]
        let end = waypoints[i + 1]
        
        let segmentCount = 15
        for j in 0...segmentCount {
            let t = f32(j) / f32(segmentCount)
            let x = start.x + (end.x - start.x) * t
            let z = start.z + (end.z - start.z) * t
            let width = start.width + (end.width - start.width) * t
            let bank = start.bank + (end.bank - start.bank) * t
            
            var segment = TrackSegment()
            segment.position = Vec3(x: x, y: 0, z: z)
            segment.width = width
            segment.bank = bank
            segment.surface = 0  // PAVEMENT
            
            // Calculate orientation (facing next point)
            let forward: Vec3
            if j < segmentCount {
                let nextT = f32(j + 1) / f32(segmentCount)
                let nextX = start.x + (end.x - start.x) * nextT
                let nextZ = start.z + (end.z - start.z) * nextT
                let dx = nextX - x
                let dz = nextZ - z
                let len = sqrtf(dx * dx + dz * dz)
                forward = Vec3(x: dx / len, y: 0, z: dz / len)
            } else {
                forward = Vec3(x: 1, y: 0, z: 0)
            }
            
            // Build orientation matrix
            let right = Vec3(x: -forward.z, y: 0, z: forward.x)
            let up = Vec3(x: 0, y: 1, z: 0)
            segment.orientation = Mat3(col0: forward, col1: right, col2: up)
            
            segments.append(segment)
        }
    }
    
    track.segments = segments
    
    // Generate checkpoints
    let checkpointIndices = [20, 50, 80, 110, 140, 170]
    var checkpoints: [Checkpoint] = []
    
    for idx in checkpointIndices {
        if idx < segments.count {
            var cp = Checkpoint()
            cp.position = segments[idx].position
            cp.radius = 30.0
            cp.passed = false
            checkpoints.append(cp)
        }
    }
    
    track.checkpoints = checkpoints
    
    // Calculate lap distance
    var totalDist: f32 = 0
    for i in 1..<segments.count {
        totalDist += Vec3.distSq(segments[i-1].position, segments[i].position)
    }
    track.lapDistance = totalDist
    
    return track
}

func generateGoldenGateTrack() -> Track {
    var track = Track()
    track.name = "Golden Gate"
    
    let numSegments = 250
    var segments: [TrackSegment] = []
    
    // Track layout: Start at Palace of Fine Arts, cross Golden Gate Bridge
    let waypoints: [(x: f32, z: f32, y: f32, width: f32, bank: f32)] = [
        // Start at Palace of Fine Arts
        (0, 0, 0, 40, 0),
        // Straight north
        (0, 400, 0, 40, 0),
        // Turn west toward bridge
        (-200, 600, 0, 35, -0.1),
        (-400, 600, 0, 35, 0),
        // Bridge approach
        (-600, 500, 5, 30, 0.1),
        // On the bridge (elevated)
        (-800, 300, 15, 25, 0),
        (-1000, 100, 20, 25, 0),
        // Bridge curves
        (-1100, 0, 20, 25, -0.15),
        (-1000, -100, 15, 25, 0),
        // Off bridge
        (-800, -200, 5, 30, 0),
        // Marin Headlands
        (-600, -300, 0, 35, 0),
        // Hairpin
        (-400, -400, 0, 25, 0),
        (-200, -400, 0, 30, 0.2),
        // Return path
        (0, -300, 0, 35, 0),
        (200, -200, 0, 40, 0),
        // Back to start
        (0, 0, 0, 40, 0)
    ]
    
    // Interpolate between waypoints
    for i in 0..<waypoints.count - 1 {
        let start = waypoints[i]
        let end = waypoints[i + 1]
        
        let segmentCount = 18
        for j in 0...segmentCount {
            let t = f32(j) / f32(segmentCount)
            let x = start.x + (end.x - start.x) * t
            let z = start.z + (end.z - start.z) * t
            let y = start.y + (end.y - start.y) * t
            let width = start.width + (end.width - start.width) * t
            let bank = start.bank + (end.bank - start.bank) * t
            
            var segment = TrackSegment()
            segment.position = Vec3(x: x, y: y, z: z)
            segment.width = width
            segment.bank = bank
            segment.surface = 0  // PAVEMENT
            
            // Calculate orientation
            let forward: Vec3
            if j < segmentCount {
                let nextT = f32(j + 1) / f32(segmentCount)
                let nextX = start.x + (end.x - start.x) * nextT
                let nextZ = start.z + (end.z - start.z) * nextT
                let nextY = start.y + (end.y - start.y) * nextT
                let dx = nextX - x
                let dz = nextZ - z
                let dy = nextY - y
                let len = sqrtf(dx * dx + dy * dy + dz * dz)
                forward = Vec3(x: dx / len, y: dy / len, z: dz / len)
            } else {
                forward = Vec3(x: 1, y: 0, z: 0)
            }
            
            // Build orientation matrix
            let worldUp = Vec3(x: 0, y: 1, z: 0)
            let right = Vec3.normalize(Vec3.cross(forward, worldUp))
            let up = Vec3.normalize(Vec3.cross(right, forward))
            segment.orientation = Mat3(col0: forward, col1: right, col2: up)
            
            segments.append(segment)
        }
    }
    
    track.segments = segments
    
    // Generate checkpoints
    let checkpointIndices = [25, 60, 95, 130, 165, 200]
    var checkpoints: [Checkpoint] = []
    
    for idx in checkpointIndices {
        if idx < segments.count {
            var cp = Checkpoint()
            cp.position = segments[idx].position
            cp.radius = 35.0
            cp.passed = false
            checkpoints.append(cp)
        }
    }
    
    track.checkpoints = checkpoints
    
    // Calculate lap distance
    var totalDist: f32 = 0
    for i in 1..<segments.count {
        totalDist += sqrtf(Vec3.distSq(segments[i-1].position, segments[i].position))
    }
    track.lapDistance = totalDist
    
    return track
}

func generateAlcatrazTrack() -> Track {
    var track = Track()
    track.name = "Alcatraz"
    
    let numSegments = 180
    var segments: [TrackSegment] = []
    
    // Track layout: Island circuit around Alcatraz
    let waypoints: [(x: f32, z: f32, width: f32, bank: f32)] = [
        // Start on the pier
        (0, 0, 35, 0),
        // Around the island
        (100, 100, 30, -0.1),
        (200, 150, 28, -0.15),
        (300, 150, 28, 0),
        (400, 100, 30, 0.1),
        (450, 0, 32, 0),
        (400, -100, 30, -0.1),
        (300, -180, 28, -0.15),
        (150, -200, 28, 0),
        (0, -150, 30, 0.1),
        // Back to start
        (0, 0, 35, 0)
    ]
    
    // Interpolate between waypoints
    for i in 0..<waypoints.count - 1 {
        let start = waypoints[i]
        let end = waypoints[i + 1]
        
        let segmentCount = 16
        for j in 0...segmentCount {
            let t = f32(j) / f32(segmentCount)
            let x = start.x + (end.x - start.x) * t
            let z = start.z + (end.z - start.z) * t
            let width = start.width + (end.width - start.width) * t
            let bank = start.bank + (end.bank - start.bank) * t
            
            var segment = TrackSegment()
            segment.position = Vec3(x: x, y: 2, z: z)  // Slightly elevated
            segment.width = width
            segment.bank = bank
            segment.surface = 0  // PAVEMENT
            
            // Calculate orientation
            let forward: Vec3
            if j < segmentCount {
                let nextT = f32(j + 1) / f32(segmentCount)
                let nextX = start.x + (end.x - start.x) * nextT
                let nextZ = start.z + (end.z - start.z) * nextT
                let dx = nextX - x
                let dz = nextZ - z
                let len = sqrtf(dx * dx + dz * dz)
                forward = Vec3(x: dx / len, y: 0, z: dz / len)
            } else {
                forward = Vec3(x: 1, y: 0, z: 0)
            }
            
            let right = Vec3(x: -forward.z, y: 0, z: forward.x)
            let up = Vec3(x: 0, y: 1, z: 0)
            segment.orientation = Mat3(col0: forward, col1: right, col2: up)
            
            segments.append(segment)
        }
    }
    
    track.segments = segments
    
    // Generate checkpoints
    let checkpointIndices = [20, 45, 70, 95, 120, 145]
    var checkpoints: [Checkpoint] = []
    
    for idx in checkpointIndices {
        if idx < segments.count {
            var cp = Checkpoint()
            cp.position = segments[idx].position
            cp.radius = 25.0
            cp.passed = false
            checkpoints.append(cp)
        }
    }
    
    track.checkpoints = checkpoints
    
    // Calculate lap distance
    var totalDist: f32 = 0
    for i in 1..<segments.count {
        totalDist += sqrtf(Vec3.distSq(segments[i-1].position, segments[i].position))
    }
    track.lapDistance = totalDist
    
    return track
}

// MARK: - Track List

let allTracks: [Track] = [
    generateSanFranciscoTrack(),
    generateGoldenGateTrack(),
    generateAlcatrazTrack()
]

let trackNames: [String] = [
    "San Francisco",
    "Golden Gate",
    "Alcatraz"
]
