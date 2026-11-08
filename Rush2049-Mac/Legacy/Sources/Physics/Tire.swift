import Foundation

// MARK: - Tire Slip Angle Calculation

func calcSlipAngle(_ tireVel: [f32]) -> f32 {
    let vx = tireVel[XCOMP]  // Forward velocity
    let vy = tireVel[YCOMP]  // Lateral velocity
    
    if vx < 1.0 && vx > -1.0 {
        // Low speed - direct ratio
        return -vy / 1.0
    }
    // Normal case - simplified atan
    return -vy / vx
}

// MARK: - Tire Lateral Force

func calcLateralForce(_ alpha: f32, _ tire: TireDes) -> f32 {
    // Polynomial: Fy = (k1*alpha - k2*alpha^2 + k3*alpha^3) * Normal_Force
    let force = tire.k1 * alpha - tire.k2 * alpha * alpha + tire.k3 * alpha * alpha * alpha
    return force * tire.Zforce
}

// MARK: - Friction Circle

func frictionCircle(
    car: inout CarPhysics,
    tireIndex: Int,
    tireVel: [f32],
    normalForce: f32,
    torque: f32,
    tire: inout TireDes
) -> (sideForce: f32, traction: f32) {
    var sideForce: f32 = 0
    var traction: f32 = 0
    
    let maxTraction = tire.Cfmax * normalForce
    let maxTorque = maxTraction * tire.tradius
    let roadAngVel = tireVel[XCOMP] / tire.tradius
    
    // Check for wheel spin - accelerating
    if tire.angvel > roadAngVel {
        tire.sliptorque = maxTorque
        tire.angvel += (torque - tire.sliptorque) * tire.invmi * car.dt
        
        if tire.angvel <= roadAngVel {
            tire.angvel = roadAngVel
            tire.slipflag = SLIP_NONE
        } else {
            // Spinning - use friction circle
            let patchVel = tireVel[XCOMP] - tire.angvel * tire.tradius
            let patchSpeed = sqrtf(patchVel * patchVel + tireVel[YCOMP] * tireVel[YCOMP])
            
            if patchSpeed > 0.001 {
                traction = -maxTraction * patchVel / patchSpeed
                sideForce = -maxTraction * tireVel[YCOMP] / patchSpeed
            }
            tire.slipflag = SLIP_ACCEL_SPIN
            return (sideForce, traction)
        }
    }
    
    // Check for wheel lock - braking
    if abs(tire.angvel) < 0.1 && abs(torque) > maxTorque * 0.5 {
        tire.slipflag = SLIP_LOCKED_BRAKE
        traction = -maxTraction
        sideForce = 0
        return (sideForce, traction)
    }
    
    // Calculate lateral force based on slip angle
    let alpha = calcSlipAngle(tireVel)
    sideForce = calcLateralForce(alpha, tire)
    
    // Calculate traction force
    let slipRatio = (tire.angvel * tire.tradius - tireVel[XCOMP]) / max(abs(tireVel[XCOMP]), 0.001)
    traction = torque / tire.tradius
    
    // Apply friction circle limit
    let totalForce = sqrtf(sideForce * sideForce + traction * traction)
    if totalForce > maxTraction {
        let scale = maxTraction / totalForce
        sideForce *= scale
        traction *= scale
    }
    
    // Update tire angular velocity
    tire.angvel += torque * tire.invmi * car.dt
    
    // Set slip flag
    if abs(tire.angvel - roadAngVel) > 5.0 {
        if torque > 0 {
            tire.slipflag = SLIP_ACCEL_SPIN
        } else {
            tire.slipflag = SLIP_DECEL_SPIN
        }
    } else if normalForce < 100 {
        tire.slipflag = SLIP_NO_LOAD
    } else {
        tire.slipflag = SLIP_NONE
    }
    
    return (sideForce, traction)
}

// MARK: - Tire Force Calculation

func calcTireForce(
    car: inout CarPhysics,
    tireIndex: Int,
    tireVel: [f32],
    normalForce: f32,
    torque: f32
) -> [f32] {
    var force = [f32](repeating: 0, count: 3)
    
    // Update tire constants for surface
    let surface = car.roadcode[tireIndex]
    let surfaceFriction = getSurfaceFriction(surface)
    
    car.tires[tireIndex].Cfmax = car.tires[tireIndex].PaveCfmax * surfaceFriction
    car.tires[tireIndex].Cstiff = car.tires[tireIndex].PaveCstiff * surfaceFriction
    car.tires[tireIndex].updateConstants()
    
    // Set vertical load
    car.tires[tireIndex].Zforce = normalForce
    
    // Calculate forces using friction circle
    var tireCopy = car.tires[tireIndex]
    let (sideForce, traction) = frictionCircle(
        car: &car,
        tireIndex: tireIndex,
        tireVel: tireVel,
        normalForce: normalForce,
        torque: torque,
        tire: &tireCopy
    )
    
    // Update the tire in the car
    car.tires[tireIndex] = tireCopy
    
    // Forces in tire local coordinates
    // X = forward (traction), Y = left (lateral), Z = up (normal)
    force[XCOMP] = traction
    force[YCOMP] = sideForce
    force[ZCOMP] = normalForce
    
    return force
}

// MARK: - Tire Orientation

func calcTireOrientation(tireIndex: Int, steerAngle: f32) -> Mat3 {
    var mat = Mat3()
    
    // Front tires steer
    if tireIndex == TIRE_FL || tireIndex == TIRE_FR {
        let cosS = cosf(steerAngle)
        let sinS = sinf(steerAngle)
        
        mat.col0 = Vec3(x: cosS, y: sinS, z: 0)
        mat.col1 = Vec3(x: -sinS, y: cosS, z: 0)
        mat.col2 = Vec3(x: 0, y: 0, z: 1)
    }
    
    return mat
}

// MARK: - Tire Velocity Calculation

func calcTireVelocity(
    carVel: Vec3,
    carAngVel: Vec3,
    tireOffset: Vec3,
    carOrientation: Mat3,
    steerAngle: f32,
    tireIndex: Int
) -> [f32] {
    // World velocity at tire contact point
    // V_tire = V_car + W_car x R_tire
    let crossProd = Vec3.cross(carAngVel, tireOffset)
    let worldVel = carVel + crossProd
    
    // Transform to car body coordinates
    let bodyVel = carOrientation.transform(worldVel)
    
    // Transform to tire local coordinates (account for steering)
    var tireVel = [f32](repeating: 0, count: 3)
    
    if tireIndex == TIRE_FL || tireIndex == TIRE_FR {
        let cosS = cosf(steerAngle)
        let sinS = sinf(steerAngle)
        
        // Rotate by steering angle
        tireVel[XCOMP] = bodyVel.x * cosS + bodyVel.y * sinS
        tireVel[YCOMP] = -bodyVel.x * sinS + bodyVel.y * cosS
        tireVel[ZCOMP] = bodyVel.z
    } else {
        tireVel[XCOMP] = bodyVel.x
        tireVel[YCOMP] = bodyVel.y
        tireVel[ZCOMP] = bodyVel.z
    }
    
    return tireVel
}

// MARK: - Update All Tires

func updateTires(_ car: inout CarPhysics) {
    // Tire positions relative to center of mass
    // Front: +X, Rear: -X, Left: +Y, Right: -Y
    let tireOffsets = [
        Vec3(x: 4.7, y: 2.5, z: -1.5),  // FL
        Vec3(x: 4.7, y: -2.5, z: -1.5), // FR
        Vec3(x: -4.7, y: 2.5, z: -1.5), // RL
        Vec3(x: -4.7, y: -2.5, z: -1.5) // RR
    ]
    
    for i in 0..<4 {
        // Calculate tire velocity
        let tireVel = calcTireVelocity(
            carVel: car.velocity,
            carAngVel: car.angularVel,
            tireOffset: tireOffsets[i],
            carOrientation: car.orientation,
            steerAngle: car.steerangle,
            tireIndex: i
        )
        car.tireVel[i] = tireVel
        
        // Calculate tire force
        let normalForce = max(0, car.tires[i].Zforce)
        let torque = car.torque[i]
        
        let force = calcTireForce(
            car: &car,
            tireIndex: i,
            tireVel: tireVel,
            normalForce: normalForce,
            torque: torque
        )
        car.tireForce[i] = force
    }
}

// MARK: - Suspension Compression

func updateSuspension(_ car: inout CarPhysics, _ carDef: CarDef) {
    for i in 0..<4 {
        // Simplified suspension model
        // Compression based on vertical tire force
        let springRate = abs(carDef.springrate[i])
        let damping = abs(carDef.cdamping[i])
        
        // F = k * x + c * v
        // x = (F - c * v) / k
        let tireVelZ = car.tireVel[i][ZCOMP]
        let tireForceZ = car.tireForce[i][ZCOMP]
        
        let compression = (tireForceZ - damping * tireVelZ) / springRate
        car.suscomp[i] = compression
    }
}

// MARK: - Update Tire Vertical Loads

func updateTireLoads(_ car: inout CarPhysics, _ carDef: CarDef) {
    // Calculate vertical loads based on weight transfer
    
    // Static load distribution (50/50 front/rear, 50/50 left/right)
    let staticLoad = car.mass * GRAVITY_ACCEL / 4.0
    
    // Longitudinal weight transfer (acceleration/braking)
    let ax = car.acceleration.x
    let cgHeight: f32 = 1.5
    let wheelbase: f32 = 9.4
    let longTransfer = car.mass * ax * cgHeight / wheelbase
    
    // Lateral weight transfer (cornering)
    let ay = car.acceleration.y
    let trackWidth: f32 = 5.0
    let latTransfer = car.mass * ay * cgHeight / trackWidth
    
    // Apply weight transfer
    // Front tires: +longitudinal, Rear: -longitudinal
    // Left tires: +lateral, Right: -lateral
    car.tires[TIRE_FL].Zforce = staticLoad + longTransfer/2 + latTransfer/2
    car.tires[TIRE_FR].Zforce = staticLoad + longTransfer/2 - latTransfer/2
    car.tires[TIRE_RL].Zforce = staticLoad - longTransfer/2 + latTransfer/2
    car.tires[TIRE_RR].Zforce = staticLoad - longTransfer/2 - latTransfer/2
    
    // Ensure non-negative loads
    for i in 0..<4 {
        car.tires[i].Zforce = max(0, car.tires[i].Zforce)
    }
}

// MARK: - Initialize Tires

func initializeTires(_ car: inout CarPhysics, _ carDef: CarDef) {
    // Set up tire parameters
    car.tires[TIRE_FL].setAsFrontTire()
    car.tires[TIRE_FR].setAsFrontTire()
    car.tires[TIRE_RL].setAsRearTire()
    car.tires[TIRE_RR].setAsRearTire()
    
    // Initialize vertical loads
    let staticLoad = car.mass * GRAVITY_ACCEL / 4.0
    for i in 0..<4 {
        car.tires[i].Zforce = staticLoad
    }
}
