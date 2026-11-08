import Foundation
import simd

// MARK: - Basic Types

typealias s8 = Int8
typealias s16 = Int16
typealias s32 = Int32
typealias u8 = UInt8
typealias u16 = UInt16
typealias u32 = UInt32
typealias f32 = Float

// MARK: - Physics Constants

let GRAVITY_ACCEL: f32 = 32.2  // ft/s^2
let DT_PHYSICS: f32 = 1.0 / 60.0  // 60Hz timestep
let MAX_VELOCITY: f32 = 1000.0  // ft/s (speed of sound approx)
let RPM_TO_RDPS: f32 = 0.1047  // RPM to rad/sec
let TORQUE_SCALE: f32 = 1.0  // Torque scaling factor

// Component indices (body-fixed coordinate system)
let XCOMP: Int = 0  // Forward
let YCOMP: Int = 1  // Left
let ZCOMP: Int = 2  // Up

// Tire indices
let TIRE_FL: Int = 0  // Front left
let TIRE_FR: Int = 1  // Front right
let TIRE_RL: Int = 2  // Rear left
let TIRE_RR: Int = 3  // Rear right

// Gear indices
let GEAR_REVERSE: Int = 0
let GEAR_NEUTRAL: Int = 1
let GEAR_1ST: Int = 2
let GEAR_2ND: Int = 3
let GEAR_3RD: Int = 4
let GEAR_4TH: Int = 5

// Surface types
enum Surface: u8 {
    case PAVEMENT = 0
    case DIRT
    case GRASS
    case SAND
    case ICE
    case WATER
    case OFFROAD
}

// Car flags
let CAR_FLAG_AIRBORNE: u32 = 0x0001
let CAR_FLAG_CRASHED: u32 = 0x0002
let CAR_FLAG_REVERSED: u32 = 0x0004
let CAR_FLAG_BRAKING: u32 = 0x0008
let CAR_FLAG_WHEELSPIN: u32 = 0x0010
let CAR_FLAG_OFFROAD: u32 = 0x0020
let CAR_FLAG_IN_TUNNEL: u32 = 0x0040
let CAR_FLAG_BOOSTING: u32 = 0x0080

// Slip flags
let SLIP_NONE: s8 = 0
let SLIP_LOCKED_BRAKE: s8 = 10
let SLIP_ACCEL_SPIN: s8 = 20
let SLIP_DECEL_SPIN: s8 = 30
let SLIP_BRAKE_SPIN: s8 = 40
let SLIP_NO_LOAD: s8 = 3
let SLIP_MAX_ACCEL: s8 = 4
let SLIP_MAX_BRAKE: s8 = 5

// Collision constants
let MAXFORCE: f32 = 4000.0
let MAX_VEL_SQ: f32 = 300.0 * 300.0
let COL_SPRING_K: f32 = -10000.0
let COL_DAMP_K: f32 = -50.0

// MARK: - Vector Types

struct Vec3 {
    var x: f32
    var y: f32
    var z: f32
    
    init() {
        self.init(x: 0, y: 0, z: 0)
    }
    
    init(x: f32, y: f32, z: f32) {
        self.x = x
        self.y = y
        self.z = z
    }
    
    init(_ simd: SIMD3<Float>) {
        self.x = simd.x
        self.y = simd.y
        self.z = simd.z
    }
    
    var simd: SIMD3<Float> {
        SIMD3<Float>(x, y, z)
    }
    
    static func + (lhs: Vec3, rhs: Vec3) -> Vec3 {
        Vec3(x: lhs.x + rhs.x, y: lhs.y + rhs.y, z: lhs.z + rhs.z)
    }
    
    static func += (lhs: inout Vec3, rhs: Vec3) {
        lhs = lhs + rhs
    }
    
    static func - (lhs: Vec3, rhs: Vec3) -> Vec3 {
        Vec3(x: lhs.x - rhs.x, y: lhs.y - rhs.y, z: lhs.z - rhs.z)
    }
    
    static func * (lhs: Vec3, rhs: f32) -> Vec3 {
        Vec3(x: lhs.x * rhs, y: lhs.y * rhs, z: lhs.z * rhs)
    }
    
    static func * (lhs: f32, rhs: Vec3) -> Vec3 {
        rhs * lhs
    }
    
    static func / (lhs: Vec3, rhs: f32) -> Vec3 {
        Vec3(x: lhs.x / rhs, y: lhs.y / rhs, z: lhs.z / rhs)
    }
    
    static func dot(_ a: Vec3, _ b: Vec3) -> f32 {
        a.x * b.x + a.y * b.y + a.z * b.z
    }
    
    static func cross(_ a: Vec3, _ b: Vec3) -> Vec3 {
        Vec3(
            x: a.y * b.z - a.z * b.y,
            y: a.z * b.x - a.x * b.z,
            z: a.x * b.y - a.y * b.x
        )
    }
    
    static func length(_ v: Vec3) -> f32 {
        sqrtf(dot(v, v))
    }
    
    static func normalize(_ v: Vec3) -> Vec3 {
        let len = length(v)
        if len > 0 {
            return v / len
        }
        return v
    }
    
    static func distSq(_ a: Vec3, _ b: Vec3) -> f32 {
        let dx = a.x - b.x
        let dy = a.y - b.y
        let dz = a.z - b.z
        return dx * dx + dy * dy + dz * dz
    }
}

// MARK: - Vec3 Global Helpers

func dot(_ a: Vec3, _ b: Vec3) -> f32 {
    Vec3.dot(a, b)
}

func cross(_ a: Vec3, _ b: Vec3) -> Vec3 {
    Vec3.cross(a, b)
}

// MARK: - Matrix Types

struct Mat3 {
    var col0: Vec3
    var col1: Vec3
    var col2: Vec3
    
    init() {
        self.col0 = Vec3(x: 1, y: 0, z: 0)
        self.col1 = Vec3(x: 0, y: 1, z: 0)
        self.col2 = Vec3(x: 0, y: 0, z: 1)
    }
    
    init(col0: Vec3, col1: Vec3, col2: Vec3) {
        self.col0 = col0
        self.col1 = col1
        self.col2 = col2
    }
    
    init(_ simd: matrix_float3x3) {
        self.col0 = Vec3(simd.columns.0)
        self.col1 = Vec3(simd.columns.1)
        self.col2 = Vec3(simd.columns.2)
    }
    
    var simd: matrix_float3x3 {
        matrix_float3x3(
            [col0.x, col1.x, col2.x],
            [col0.y, col1.y, col2.y],
            [col0.z, col1.z, col2.z]
        )
    }
    
    static func * (lhs: Mat3, rhs: Mat3) -> Mat3 {
        Mat3(
            col0: Vec3(
                x: dot(lhs.col0, rhs.col0),
                y: dot(lhs.col1, rhs.col0),
                z: dot(lhs.col2, rhs.col0)
            ),
            col1: Vec3(
                x: dot(lhs.col0, rhs.col1),
                y: dot(lhs.col1, rhs.col1),
                z: dot(lhs.col2, rhs.col1)
            ),
            col2: Vec3(
                x: dot(lhs.col0, rhs.col2),
                y: dot(lhs.col1, rhs.col2),
                z: dot(lhs.col2, rhs.col2)
            )
        )
    }
    
    func transform(_ v: Vec3) -> Vec3 {
        Vec3(
            x: dot(v, col0),
            y: dot(v, col1),
            z: dot(v, col2)
        )
    }
    
    func transformPoint(_ v: Vec3, _ origin: Vec3) -> Vec3 {
        let local = v - origin
        let transformed = transform(local)
        return transformed + origin
    }
}

// MARK: - Torque Curve

struct TorqueCurve {
    var data: [[s16]]  // 10 throttle levels x 12 RPM levels
    
    init() {
        self.data = Array(repeating: Array(repeating: 0, count: 12), count: 10)
    }
}

// MARK: - Tire Definition

struct TireDes {
    // Parameters
    var tradius: f32           // Tire radius (ft)
    var springK: f32           // Lateral spring constant (lbs/ft)
    var rubdamp: f32           // Lateral damping coefficient
    var PaveCstiff: f32        // Cornering stiffness on pavement (lbs/rad)
    var PaveCfmax: f32         // Max friction coefficient on pavement (g)
    var Cstiff: f32            // Current cornering stiffness
    var Cfmax: f32             // Current max friction coefficient
    var invmi: f32             // 1/moment of inertia (wheel rotational)
    
    // Runtime state
    var Zforce: f32            // Vertical loading
    var Afmax: f32             // Slip angle at max force
    var k1: f32, k2: f32, k3: f32  // Force curve polynomial coefficients
    var l2: f32, l3: f32       // Additional derivative coefficients
    var patchy: f32            // Contact patch Y deformation
    var angvel: f32            // Current angular velocity
    var sliptorque: f32        // Torque from tire slip
    var slipflag: s8           // Slip state indicator
    
    init() {
        self.tradius = 1.0
        self.springK = 340 * 12
        self.rubdamp = 200
        self.PaveCstiff = 16000
        self.PaveCfmax = 1.15
        self.Cstiff = 16000
        self.Cfmax = 1.15
        self.invmi = 0.1
        self.Zforce = 0
        self.Afmax = 0
        self.k1 = 0
        self.k2 = 0
        self.k3 = 0
        self.l2 = 0
        self.l3 = 0
        self.patchy = 0
        self.angvel = 0
        self.sliptorque = 0
        self.slipflag = SLIP_NONE
    }
    
    mutating func setAsFrontTire() {
        self.PaveCstiff = 16000
        self.PaveCfmax = 1.15
        self.Cstiff = 16000
        self.Cfmax = 1.15
        updateConstants()
    }
    
    mutating func setAsRearTire() {
        self.PaveCstiff = 50000
        self.PaveCfmax = 1.3
        self.Cstiff = 50000
        self.Cfmax = 1.3
        updateConstants()
    }
    
    mutating func updateConstants() {
        let Cfmax = self.Cfmax
        let k1 = self.Cstiff
        self.Afmax = (3.0 * Cfmax) / k1
        self.k1 = k1
        self.k2 = (k1 * k1) / (3.0 * Cfmax)
        self.k3 = (k1 * k1 * k1) / (27.0 * Cfmax * Cfmax)
    }
}

// MARK: - Car Definition

struct CarDef {
    var name: String
    var mass: f32               // Mass in slugs (weight/32.2)
    var I: [f32]                // Moment of inertia [roll, pitch, yaw]
    var springrate: [f32]       // Spring constant per tire (lbs/ft)
    var farspringrate: f32      // Front anti-roll bar rate
    var rarspringrate: f32      // Rear anti-roll bar rate
    var cdamping: [f32]         // Compression damping (lbs-sec/ft)
    var rdamping: [f32]         // Rebound damping (lbs-sec/ft)
    var steerratio: f32         // Steering ratio
    var swtpg: f32              // Steering wheel torque per G
    var srefpcybo2: f32         // Drag factor
    var rollresist: f32         // Rolling resistance (lbs)
    var tires: [TireDes]        // Tire parameters per wheel
    var TIRER: [[f32]]          // Vector from CG to each tire contact patch
    var brakebal: f32           // Front brake balance (0-1)
    var engmi: f32              // Flywheel moment of inertia
    var dwratio: f32            // Differential gear ratio
    var clutchmaxt: f32         // Max clutch torque (lbs-ft)
    var transarray: [f32]       // Gear ratios
    var torqueCurve: TorqueCurve
    var upshiftangvel: f32      // Auto upshift threshold (rad/sec)
    var downshiftangvel: f32    // Auto downshift threshold (rad/sec)
    
    init() {
        self.name = ""
        self.mass = 100.0
        self.I = [1400, 2400, 2400]
        self.springrate = [-4200, -4200, -2800, -2800]
        self.farspringrate = -1200
        self.rarspringrate = 0
        self.cdamping = [-550, -550, -350, -350]
        self.rdamping = [-550, -550, -350, -350]
        self.steerratio = 14.0
        self.swtpg = 4.0
        self.srefpcybo2 = 0.0082
        self.rollresist = 32.0
        self.tires = [TireDes(), TireDes(), TireDes(), TireDes()]
        self.TIRER = [[0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0]]
        self.brakebal = 0.68
        self.engmi = 0.5
        self.dwratio = 3.5
        self.clutchmaxt = 500.0
        self.transarray = [-2.4, 0, 1.9, 1.5, 1.2, 1.0]
        self.torqueCurve = TorqueCurve()
        self.upshiftangvel = 5750 * RPM_TO_RDPS
        self.downshiftangvel = 3500 * RPM_TO_RDPS
    }
}

// MARK: - Car Physics State

struct CarPhysics {
    // Position and orientation
    var position: Vec3          // Real world position (center of mass)
    var orientation: Mat3       // Orientation matrix (3x3)
    
    // Velocities (body frame)
    var velocity: Vec3          // Linear velocity (ft/sec)
    var angularVel: Vec3        // Angular velocity (rad/sec)
    var magvel: f32             // Speed magnitude
    
    // Accelerations
    var acceleration: Vec3      // Linear acceleration
    var angularAccel: Vec3      // Angular acceleration
    
    // Forces and moments (body frame)
    var force: Vec3             // Total force
    var moment: Vec3            // Total moment (torque)
    var gravity: Vec3           // Gravity in body frame
    var drag: Vec3              // Drag force
    
    // Per-tire forces
    var tireForce: [[f32]]      // Force from each tire [4][3]
    var tireVel: [[f32]]        // Tire velocity [4][3]
    var suscomp: [f32]          // Suspension compression
    var roadcode: [u8]          // Surface type per tire
    
    // Collision
    var bodyForce: [[f32]]      // Force at body corners [4][3]
    var centerForce: Vec3       // Center collision force
    var centerMoment: Vec3      // Anti-spin moment
    
    // Vehicle parameters
    var mass: f32               // Vehicle mass (slugs)
    var massinv: f32            // 1/mass
    var rollresist: f32         // Rolling resistance
    var srefpcybo2: f32         // Aero drag coefficient
    
    // Drivetrain
    var torque: [f32]           // Torque to each wheel
    var rpm: s32                // Engine RPM
    var throttle: f32           // Throttle position (0-1)
    var brake: f32              // Brake position (0-1)
    var steerangle: f32         // Steering angle (radians)
    var gear: Int               // Current gear
    
    // State
    var thetime: f32            // Simulation time
    var dt: f32                 // Timestep
    var crashflag: Bool         // Car has crashed
    var autotrans: Bool         // Using automatic transmission
    var flags: u32              // Car state flags
    
    // Tires
    var tires: [TireDes]        // Tire state
    
    init() {
        self.position = Vec3(x: 0, y: 0, z: 5)
        self.orientation = Mat3()
        self.velocity = Vec3()
        self.angularVel = Vec3()
        self.magvel = 0
        self.acceleration = Vec3()
        self.angularAccel = Vec3()
        self.force = Vec3()
        self.moment = Vec3()
        self.gravity = Vec3()
        self.drag = Vec3()
        self.tireForce = [[0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0]]
        self.tireVel = [[0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0]]
        self.suscomp = [0, 0, 0, 0]
        self.roadcode = [0, 0, 0, 0]
        self.bodyForce = [[0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0]]
        self.centerForce = Vec3()
        self.centerMoment = Vec3()
        self.mass = 100
        self.massinv = 0.01
        self.rollresist = 32
        self.srefpcybo2 = 0.0082
        self.torque = [0, 0, 0, 0]
        self.rpm = 0
        self.throttle = 0
        self.brake = 0
        self.steerangle = 0
        self.gear = GEAR_NEUTRAL
        self.thetime = 0
        self.dt = DT_PHYSICS
        self.crashflag = false
        self.autotrans = true
        self.flags = 0
        self.tires = [TireDes(), TireDes(), TireDes(), TireDes()]
    }
    
    mutating func loadFrom(_ def: CarDef) {
        self.mass = def.mass
        self.massinv = 1.0 / def.mass
        self.rollresist = def.rollresist
        self.srefpcybo2 = def.srefpcybo2
        self.tires = def.tires
        self.autotrans = true
        self.gear = GEAR_NEUTRAL
        self.rpm = 0
        self.throttle = 0
        self.brake = 0
        self.steerangle = 0
    }
}

// MARK: - Track Types

struct TrackSegment {
    var position: Vec3
    var orientation: Mat3
    var width: f32
    var bank: f32
    var surface: u8
    
    init() {
        self.position = Vec3()
        self.orientation = Mat3()
        self.width = 0
        self.bank = 0
        self.surface = 0
    }
}

struct Checkpoint {
    var position: Vec3
    var radius: f32
    var passed: Bool
    
    init() {
        self.position = Vec3()
        self.radius = 0
        self.passed = false
    }
}

struct Track {
    var name: String
    var segments: [TrackSegment]
    var checkpoints: [Checkpoint]
    var lapDistance: f32
    var cumDist: [f32]      // distance from start to each segment
    var curvature: [f32]    // |turn rate| per segment (rad/ft), for AI speed targets
    var hasCity: Bool       // render buildings alongside
    
    init() {
        self.name = ""
        self.segments = []
        self.checkpoints = []
        self.lapDistance = 0
        self.cumDist = []
        self.curvature = []
        self.hasCity = false
    }
}

// MARK: - Camera Types

enum CameraMode {
    case chase
    case hood
    case cockpit
    case minimap
    case free
}

struct Camera {
    var position: SIMD3<Float>
    var target: SIMD3<Float>
    var up: SIMD3<Float>
    var mode: CameraMode
    var distance: Float
    var height: Float
    var aspectRatio: Float
    var fov: Float
    
    init() {
        self.position = SIMD3<Float>(0, 0, 10)
        self.target = SIMD3<Float>(0, 0, 0)
        self.up = SIMD3<Float>(0, 0, 1)
        self.mode = .chase
        self.distance = 15.0
        self.height = 5.0
        self.aspectRatio = 16.0 / 9.0
        self.fov = 70.0
    }
    
    mutating func update(for carPosition: SIMD3<Float>, carOrientation: matrix_float3x3, distance: Float = 15.0) {
        switch mode {
        case .chase:
            // Behind and above car
            let offset = SIMD3<Float>(0, distance, height)
            let rotatedOffset = SIMD3<Float>(
                carOrientation.columns.0.x * offset.x + carOrientation.columns.1.x * offset.y + carOrientation.columns.2.x * offset.z,
                carOrientation.columns.0.y * offset.x + carOrientation.columns.1.y * offset.y + carOrientation.columns.2.y * offset.z,
                carOrientation.columns.0.z * offset.x + carOrientation.columns.1.z * offset.y + carOrientation.columns.2.z * offset.z
            )
            self.position = carPosition + rotatedOffset
            self.target = carPosition
        case .hood:
            // In front of car, low
            let offset = SIMD3<Float>(3, 0, 2)
            let rotatedOffset = SIMD3<Float>(
                carOrientation.columns.0.x * offset.x + carOrientation.columns.1.x * offset.y + carOrientation.columns.2.x * offset.z,
                carOrientation.columns.0.y * offset.x + carOrientation.columns.1.y * offset.y + carOrientation.columns.2.y * offset.z,
                carOrientation.columns.0.z * offset.x + carOrientation.columns.1.z * offset.y + carOrientation.columns.2.z * offset.z
            )
            self.position = carPosition + rotatedOffset
            self.target = carPosition + SIMD3<Float>(carOrientation.columns.0.x, carOrientation.columns.0.y, carOrientation.columns.0.z) * 20
        case .cockpit:
            // Inside car
            let offset = SIMD3<Float>(0, 0, 3)
            let rotatedOffset = SIMD3<Float>(
                carOrientation.columns.0.x * offset.x + carOrientation.columns.1.x * offset.y + carOrientation.columns.2.x * offset.z,
                carOrientation.columns.0.y * offset.x + carOrientation.columns.1.y * offset.y + carOrientation.columns.2.y * offset.z,
                carOrientation.columns.0.z * offset.x + carOrientation.columns.1.z * offset.y + carOrientation.columns.2.z * offset.z
            )
            self.position = carPosition + rotatedOffset
            self.target = carPosition + SIMD3<Float>(carOrientation.columns.0.x, carOrientation.columns.0.y, carOrientation.columns.0.z) * 30
        case .minimap:
            // Top-down view
            self.position = carPosition + SIMD3<Float>(0, 0, 100)
            self.target = carPosition
        case .free:
            break
        }
        
        self.up = SIMD3<Float>(0, 0, 1)
    }
    
    func viewMatrix() -> matrix_float4x4 {
        let forward = normalize(target - position)
        let right = normalize(cross(forward, up))
        let trueUp = cross(right, forward)
        
        return matrix_float4x4(
            [right.x, right.y, right.z, 0],
            [trueUp.x, trueUp.y, trueUp.z, 0],
            [-forward.x, -forward.y, -forward.z, 0],
            [-dot(SIMD3<Float>(position.x, position.y, position.z), SIMD3<Float>(right.x, right.y, right.z)),
             -dot(SIMD3<Float>(position.x, position.y, position.z), SIMD3<Float>(trueUp.x, trueUp.y, trueUp.z)),
             -dot(SIMD3<Float>(position.x, position.y, position.z), SIMD3<Float>(-forward.x, -forward.y, -forward.z)),
             1]
        )
    }
    
    func projectionMatrix() -> matrix_float4x4 {
        let fovRadians = fov * .pi / 180.0
        let tanHalfFov = tan(fovRadians / 2.0)
        
        return matrix_float4x4(
            [1.0 / (aspectRatio * tanHalfFov), 0, 0, 0],
            [0, 1.0 / tanHalfFov, 0, 0],
            [0, 0, -1.0, 0],
            [0, 0, 0, 1.0]
        )
    }
}

// MARK: - Input State

struct InputState {
    var throttle: f32
    var brake: f32
    var steer: f32
    var gearUp: Bool
    var gearDown: Bool
    var handbrake: Bool
    var boost: Bool
    // One-shot (edge-triggered) buttons
    var confirm: Bool
    var back: Bool
    var camera: Bool
    var pause: Bool
    var autopilot: Bool
    
    init() {
        self.throttle = 0
        self.brake = 0
        self.steer = 0
        self.gearUp = false
        self.gearDown = false
        self.handbrake = false
        self.boost = false
        self.confirm = false
        self.back = false
        self.camera = false
        self.pause = false
        self.autopilot = false
    }
}

// MARK: - Game State

enum GameState {
    case menu
    case mainMenu
    case modeSelect
    case carSelect
    case trackSelect
    case race
    case results
    case paused
}

struct RaceState {
    var lap: Int
    var totalLaps: Int
    var position: Int
    var totalCars: Int
    var time: f32
    var bestLap: f32
    var currentLap: f32
    var lapTimes: [f32]
    var countdown: f32       // seconds remaining before GO
    var racing: Bool         // false until countdown ends
    var finished: Bool
    var finishPosition: Int
    var finishTime: f32
    var nextCheckpoint: Int // ordered checkpoint progress
    var checkpointsPassed: [Bool] // track which checkpoints have been passed this lap
    
    init(checkpointCount: Int = 0) {
        finishPosition = 0
        finishTime = 0
        self.lap = 1
        self.totalLaps = 3
        self.position = 1
        self.totalCars = 4
        self.time = 0
        self.bestLap = .infinity
        self.currentLap = 0
        self.lapTimes = []
        self.countdown = 3.9
        self.racing = false
        self.finished = false
        self.nextCheckpoint = 0
        self.checkpointsPassed = Array(repeating: false, count: checkpointCount)
    }
}
