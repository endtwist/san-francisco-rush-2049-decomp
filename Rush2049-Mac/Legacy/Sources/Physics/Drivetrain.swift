import Foundation

// MARK: - Drivetrain Constants

let CLUTCH_MIN_RPM: f32 = 500.0
let CLUTCH_MAX_RPM: f32 = 2000.0
let ENGINE_MAX_RPM: s32 = 7000
let IDLE_RPM: s32 = 800

// MARK: - Drivetrain State

struct DrivetrainState {
    var engangvel: f32          // Engine angular velocity (rad/sec)
    var engtorque: f32          // Engine torque
    var enginvmi: f32           // 1/flywheel moment of inertia
    var clutchangvel: f32       // Clutch output angular velocity
    var clutchtorque: f32       // Clutch torque
    var dwtorque: f32           // Driveshaft torque
    var dwangvel: f32           // Driveshaft angular velocity
    var totalratio: f32         // Total gear ratio (trans * diff)
    var gear: Int               // Current gear
    var throttle: f32           // Throttle position (0-1)
    var brake: f32              // Brake position (0-1)
    var autotrans: Bool         // Automatic transmission
    var magicdif: Bool          // Load-sensitive differential
    var upshiftangvel: f32      // Auto upshift threshold
    var downshiftangvel: f32    // Auto downshift threshold
    var clutchmaxt: f32         // Max clutch torque
    var transarray: [f32]       // Gear ratios
    var dwratio: f32            // Differential ratio
    var dt: f32                 // Timestep
    var rpmperent: s16          // RPM per table entry
    var tireforce_z: [f32]      // Vertical tire forces for diff
    var torque: [f32]           // Torque to each wheel
    
    init() {
        self.engangvel = 0
        self.engtorque = 0
        self.enginvmi = 2.0  // 1/0.5
        self.clutchangvel = 0
        self.clutchtorque = 0
        self.dwtorque = 0
        self.dwangvel = 0
        self.totalratio = 0
        self.gear = GEAR_NEUTRAL
        self.throttle = 0
        self.brake = 0
        self.autotrans = true
        self.magicdif = true
        self.upshiftangvel = 5750 * RPM_TO_RDPS
        self.downshiftangvel = 3500 * RPM_TO_RDPS
        self.clutchmaxt = 500
        self.transarray = [-2.4, 0, 1.9, 1.5, 1.2, 1.0]
        self.dwratio = 3.5
        self.dt = DT_PHYSICS
        self.rpmperent = 1000
        self.tireforce_z = [0, 0, 0, 0]
        self.torque = [0, 0, 0, 0]
    }
}

// MARK: - Torque Curve Interpolation

func interp(_ a: s16, _ b: s16, _ t: s16, _ range: s16) -> s16 {
    if range == 0 { return a }
    let ratio = f32(t) / f32(range)
    return s16(f32(a) + f32(b - a) * ratio)
}

func getEngineTorque(
    _ rpm: s16,
    _ throttle: s16,
    _ ignition: s16,
    _ start: s16,
    _ curve: TorqueCurve,
    rpmPerEnt: s16 = 1000
) -> s16 {
    // Clamp indices
    var rIndex = rpm / rpmPerEnt
    var tIndex = throttle / 14
    
    rIndex = max(0, min(11, rIndex))
    tIndex = max(0, min(9, tIndex))
    
    // Get adjacent indices
    let r0 = Int(rIndex)
    let r1 = min(Int(r0) + 1, 11)
    let t0 = Int(tIndex)
    let t1 = min(Int(t0) + 1, 9)
    
    // Bilinear interpolation
    let left = interp(
        curve.data[t0][r0], curve.data[t0][r1],
        rpm % rpmPerEnt, rpmPerEnt
    )
    let right = interp(
        curve.data[t1][r0], curve.data[t1][r1],
        rpm % rpmPerEnt, rpmPerEnt
    )
    
    // Interpolate between throttle levels
    return interp(left, right, throttle % 14, 14)
}

// MARK: - Clutch Simulation

func updateClutch(_ dt: inout DrivetrainState) {
    let totratsq = dt.totalratio * dt.totalratio
    
    // Neutral - no torque transfer
    if dt.gear == GEAR_NEUTRAL {
        dt.clutchtorque = 0
        dt.dwtorque = 0
        dt.engangvel += dt.engtorque * dt.enginvmi * dt.dt
        return
    }
    
    // Clutch output angular velocity
    dt.clutchangvel = dt.dwangvel * dt.totalratio
    
    // Calculate max clutch torque (centrifugal for auto)
    var curclmaxt: f32
    if dt.autotrans {
        if dt.engangvel < CLUTCH_MIN_RPM * RPM_TO_RDPS {
            curclmaxt = 0  // Not engaged
        } else if dt.engangvel > CLUTCH_MAX_RPM * RPM_TO_RDPS {
            curclmaxt = dt.clutchmaxt  // Fully engaged
        } else {
            // Linear ramp
            let range = (CLUTCH_MAX_RPM - CLUTCH_MIN_RPM) * RPM_TO_RDPS
            curclmaxt = dt.clutchmaxt * (dt.engangvel - CLUTCH_MIN_RPM * RPM_TO_RDPS) / range
        }
    } else {
        // Manual - fully engaged
        curclmaxt = dt.clutchmaxt
    }
    
    // Slip logic
    if dt.engangvel > dt.clutchangvel {
        // Engine faster - positive slip
        dt.clutchtorque = curclmaxt
        dt.engangvel += (dt.engtorque - dt.clutchtorque * totratsq) * dt.enginvmi * dt.dt
    } else {
        // Driveshaft faster - negative slip
        dt.clutchtorque = -curclmaxt
        dt.engangvel += (dt.engtorque - dt.clutchtorque * totratsq) * dt.enginvmi * dt.dt
    }
    
    dt.dwtorque = dt.clutchtorque * dt.totalratio
}

// MARK: - Differential Update

func updateDifferential(_ dt: inout DrivetrainState) {
    let rearload = dt.tireforce_z[2] + dt.tireforce_z[3]
    
    if !dt.magicdif || rearload > -500 {
        // Standard 50/50 split
        dt.torque[2] = dt.dwtorque * 0.5
        dt.torque[3] = dt.dwtorque * 0.5
    } else {
        // Load-proportional split (magic differential)
        if rearload != 0 {
            dt.torque[2] = (dt.dwtorque * dt.tireforce_z[2]) / rearload
            dt.torque[3] = (dt.dwtorque * dt.tireforce_z[3]) / rearload
        } else {
            dt.torque[2] = dt.dwtorque * 0.5
            dt.torque[3] = dt.dwtorque * 0.5
        }
    }
    
    // Front wheels get no power (RWD)
    dt.torque[0] = 0
    dt.torque[1] = 0
}

// MARK: - Automatic Transmission

func autoShift(_ dt: inout DrivetrainState) {
    // Modify shift points for throttle position
    let fact = (3.0 + dt.throttle) * 0.25
    let modupshiftangvel = dt.upshiftangvel * fact
    let moddownshiftangvel = dt.downshiftangvel * fact
    
    // Check for upshift
    if dt.engangvel > modupshiftangvel && dt.gear < GEAR_4TH {
        upshift(&dt)
    }
    
    // Check for downshift
    if dt.engangvel < moddownshiftangvel && dt.gear > GEAR_1ST {
        downshift(&dt)
    }
}

func upshift(_ dt: inout DrivetrainState) {
    dt.gear += 1
    // RPM drops when upshifting
    if dt.gear == GEAR_NEUTRAL || dt.transarray[dt.gear] == 0 {
        dt.dwangvel = 0
    } else {
        let oldRatio = dt.transarray[dt.gear - 1]
        let newRatio = dt.transarray[dt.gear]
        if oldRatio != 0 && newRatio != 0 {
            dt.dwangvel *= newRatio / oldRatio
        }
    }
}

func downshift(_ dt: inout DrivetrainState) {
    dt.gear -= 1
    // RPM rises when downshifting
    if dt.gear == GEAR_NEUTRAL || dt.transarray[dt.gear] == 0 {
        dt.dwangvel = 0
    } else {
        let oldRatio = dt.transarray[dt.gear + 1]
        let newRatio = dt.transarray[dt.gear]
        if oldRatio != 0 && newRatio != 0 {
            dt.dwangvel *= newRatio / oldRatio
        }
    }
}

// MARK: - Brake Torque

func calculateBrakeTorque(_ brake: f32, _ brakebal: f32, _ wheelSpeed: f32) -> f32 {
    // Maximum brake torque per wheel
    let maxBrakeTorque: f32 = 800.0
    
    // Distribute brake force front/rear
    let frontBrake = brake * brakebal
    let rearBrake = brake * (1.0 - brakebal)
    
    // Apply to each wheel based on wheel speed (locked wheels get less)
    let speedFactor = min(1.0, abs(wheelSpeed) / 100.0 + 0.1)
    
    return -(maxBrakeTorque * (frontBrake + rearBrake) * 0.5 * speedFactor)
}

// MARK: - Main Drivetrain Update

func updateDrivetrain(
    _ car: inout CarPhysics,
    _ dt: inout DrivetrainState,
    _ carDef: CarDef
) {
    // Update gear ratio
    if car.gear >= 0 && car.gear < carDef.transarray.count {
        dt.totalratio = carDef.transarray[car.gear] * carDef.dwratio
    } else {
        dt.totalratio = 0
    }
    
    // Get engine torque from curve
    let rpm = s16(max(0, min(11000, car.rpm)))
    let throttle = s16(car.throttle * 100.0)
    dt.engtorque = f32(getEngineTorque(rpm, throttle, 100, 100, carDef.torqueCurve)) * TORQUE_SCALE
    
    // Update clutch
    updateClutch(&dt)
    
    // Update driveshaft angular velocity
    let wheelAngVel = abs(dt.tireforce_z[2]) > 100 ? dt.torque[2] : 0
    dt.dwangvel += (dt.dwtorque - wheelAngVel) * 0.1 * dt.dt
    
    // Update differential
    updateDifferential(&dt)
    
    // Apply brake torque
    for i in 0..<4 {
        let wheelSpeed = car.tires[i].angvel
        let brakeTorque = calculateBrakeTorque(car.brake, carDef.brakebal, wheelSpeed)
        dt.torque[i] += brakeTorque
    }
    
    // Update engine RPM from clutch
    car.rpm = s32(dt.engangvel / RPM_TO_RDPS)
    
    // Clamp RPM
    if car.rpm > ENGINE_MAX_RPM {
        car.rpm = ENGINE_MAX_RPM
        dt.engangvel = f32(ENGINE_MAX_RPM) * RPM_TO_RDPS
    }
    
    // Idle RPM
    if car.rpm < IDLE_RPM && !car.crashflag {
        car.rpm = IDLE_RPM
        dt.engangvel = f32(IDLE_RPM) * RPM_TO_RDPS
    }
}

// MARK: - Surface Friction Modifiers

func getSurfaceFriction(_ surface: u8) -> f32 {
    switch surface {
    case 0: return 1.0  // PAVEMENT
    case 1: return 0.7  // DIRT
    case 2: return 0.6  // GRASS
    case 3: return 0.5  // SAND
    case 4: return 0.2  // ICE
    case 5: return 0.4  // WATER
    default: return 0.5 // OFFROAD
    }
}

// MARK: - Initialize Car Drivetrain

func initializeDrivetrain(_ car: inout CarPhysics, _ carDef: CarDef) {
    car.gear = GEAR_NEUTRAL
    car.rpm = IDLE_RPM
    car.throttle = 0
    car.brake = 0
    car.torque = [0, 0, 0, 0]
}
