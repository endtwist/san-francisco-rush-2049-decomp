import Foundation

// MARK: - Physics Controls

func applyControls(_ car: inout CarPhysics, _ input: InputState, _ carDef: CarDef) {
    // Apply throttle and brake
    car.throttle = input.throttle
    car.brake = input.brake
    
    // Apply steering
    let maxSteer: f32 = 0.6  // radians (~34 degrees)
    car.steerangle = input.steer * maxSteer / carDef.steerratio
    
    // Gear changes
    if input.gearUp && car.gear < GEAR_4TH {
        car.gear += 1
    }
    if input.gearDown && car.gear > GEAR_1ST {
        car.gear -= 1
    }
    
    // Handbrake
    if input.handbrake {
        car.brake = 1.0
    }
}

// MARK: - Gravity in Body Frame

func calcGravity(_ orientation: Mat3) -> Vec3 {
    // Gravity points down in world (0, 0, -GRAVITY)
    // Transform to body frame
    let worldGravity = Vec3(x: 0, y: 0, z: -GRAVITY_ACCEL)
    
    // Inverse transform (transpose for rotation matrix)
    return Vec3(
        x: Vec3.dot(orientation.col0, worldGravity),
        y: Vec3.dot(orientation.col1, worldGravity),
        z: Vec3.dot(orientation.col2, worldGravity)
    )
}

// MARK: - Drag Force

func calcDrag(_ car: inout CarPhysics) {
    // Aerodynamic drag: F = -0.5 * rho * Cd * A * v^2 * direction
    // Simplified: F = -srefpcybo2 * v^2 * direction
    
    let speedSq = car.magvel * car.magvel
    
    // Aero drag (opposes forward motion)
    let aeroDrag = -car.srefpcybo2 * speedSq * car.velocity.x
    
    // Rolling resistance (constant, opposes motion)
    let rollingDrag: f32
    if abs(car.velocity.x) > 0.1 {
        rollingDrag = -car.rollresist * (car.velocity.x > 0 ? 1 : -1)
    } else {
        rollingDrag = 0
    }
    
    car.drag = Vec3(x: aeroDrag + rollingDrag, y: 0, z: 0)
}

// MARK: - Tire and Drag Forces

func calcForces1(_ car: inout CarPhysics) {
    // Calculate forces from tires and drag
    
    // Reset forces
    car.force = Vec3()
    
    // Add drag
    car.force += car.drag
    
    // Add tire forces (transformed to body frame)
    for i in 0..<4 {
        car.force.x += car.tireForce[i][XCOMP]
        car.force.y += car.tireForce[i][YCOMP]
        car.force.z += car.tireForce[i][ZCOMP]
    }
}

// MARK: - Sum All Forces

func calcForces2(_ car: inout CarPhysics) {
    // Add gravity as FORCE (lb): tire loads are forces (mass*g), body gravity is
    // an acceleration — multiply by mass or the net vertical accel is +g.
    car.force += Vec3(
        x: car.gravity.x * car.mass,
        y: car.gravity.y * car.mass,
        z: car.gravity.z * car.mass
    )
    
    // Add collision forces
    car.force += car.centerForce
}

// MARK: - Anti-Spin Stabilization

func applyAntiSpin(_ car: inout CarPhysics, _ antiSpinForce: f32) {
    if car.crashflag { return }
    
    // Anti-spin applies force to reduce yaw rate
    if abs(car.angularVel.z) > 0.1 {
        let yawSign = car.angularVel.z > 0 ? 1 : -1
        
        // Apply force at front to create counter-rotation
        let antiSpinVec = Vec3(
            x: 0,
            y: f32(-yawSign) * antiSpinForce,
            z: 0
        )
        
        car.centerForce += antiSpinVec
        car.centerMoment.z -= antiSpinForce * 5.0  // 5 ft lever arm
    }
}

// MARK: - Calculate Moments

func calcTorques(_ car: inout CarPhysics, _ carDef: CarDef) {
    car.moment = Vec3()
    
    // Moments from tire forces
    // Tire positions: FL(+4.7,+2.5), FR(+4.7,-2.5), RL(-4.7,+2.5), RR(-4.7,-2.5)
    let tirePositions = [
        Vec3(x: 4.7, y: 2.5, z: 0),   // FL
        Vec3(x: 4.7, y: -2.5, z: 0),  // FR
        Vec3(x: -4.7, y: 2.5, z: 0),  // RL
        Vec3(x: -4.7, y: -2.5, z: 0)  // RR
    ]
    
    for i in 0..<4 {
        let pos = tirePositions[i]
        let force = Vec3(
            x: car.tireForce[i][XCOMP],
            y: car.tireForce[i][YCOMP],
            z: car.tireForce[i][ZCOMP]
        )
        
        // Moment = r x F
        let moment = Vec3.cross(pos, force)
        car.moment += moment
    }
    
    // Add anti-spin moment
    car.moment += car.centerMoment
}

// MARK: - Calculate Accelerations

func calcAccelerations(_ car: inout CarPhysics) {
    // Linear acceleration: a = F / m
    car.acceleration = car.force * car.massinv
    
    // Angular acceleration: alpha = M / I
    // Simplified: use scalar moments of inertia
    let I: [f32] = [1400.0, 2400.0, 2400.0]  // Roll, pitch, yaw
    car.angularAccel = Vec3(
        x: car.moment.x / I[0],
        y: car.moment.y / I[1],
        z: car.moment.z / I[2]
    )
}

// MARK: - Integrate Velocities

func integrateVelocities(_ car: inout CarPhysics) {
    // Update linear velocity
    car.velocity += car.acceleration * car.dt
    
    // Update angular velocity
    car.angularVel += car.angularAccel * car.dt
    
    // Clamp velocities
    car.magvel = Vec3.length(car.velocity)
    if car.magvel > MAX_VELOCITY {
        let scale = MAX_VELOCITY / car.magvel
        car.velocity = car.velocity * scale
    }
    
    // Dampen angular velocity
    car.angularVel = car.angularVel * 0.99
}

// MARK: - Integrate Positions

func integratePositions(_ car: inout CarPhysics) {
    // Update position
    let worldVel = car.orientation.transform(car.velocity)
    car.position += worldVel * car.dt
    
    // Update orientation (apply yaw rotation)
    let dz = car.angularVel.z * car.dt
    let cosZ = cosf(dz)
    let sinZ = sinf(dz)
    
    let oldCol0 = car.orientation.col0
    let oldCol1 = car.orientation.col1
    
    car.orientation.col0 = Vec3(
        x: oldCol0.x * cosZ - oldCol1.x * sinZ,
        y: oldCol0.y * cosZ - oldCol1.y * sinZ,
        z: oldCol0.z * cosZ - oldCol1.z * sinZ
    )
    car.orientation.col1 = Vec3(
        x: oldCol0.x * sinZ + oldCol1.x * cosZ,
        y: oldCol0.y * sinZ + oldCol1.y * cosZ,
        z: oldCol0.z * sinZ + oldCol1.z * cosZ
    )
    
    // Re-normalize
    car.orientation.col0 = Vec3.normalize(car.orientation.col0)
    car.orientation.col1 = Vec3.normalize(car.orientation.col1)
    car.orientation.col2 = Vec3.cross(car.orientation.col0, car.orientation.col1)
}

// MARK: - Determine Road Surface

func determineRoadSurface(_ car: inout CarPhysics, _ track: Track?) {
    // Simplified: assume all pavement for now
    for i in 0..<4 {
        car.roadcode[i] = 0  // PAVEMENT
    }
    
    // TODO: Use track data to determine actual surface
}

// MARK: - Check if Airborne

func checkAirborne(_ car: inout CarPhysics) {
    let allAirborne = car.tires[0].Zforce < 50 &&
                      car.tires[1].Zforce < 50 &&
                      car.tires[2].Zforce < 50 &&
                      car.tires[3].Zforce < 50
    
    if allAirborne {
        car.flags |= CAR_FLAG_AIRBORNE
    } else {
        car.flags &= ~CAR_FLAG_AIRBORNE
    }
}

// MARK: - Update Car Flags

func updateFlags(_ car: inout CarPhysics) {
    // Braking flag
    if car.brake > 0.1 {
        car.flags |= CAR_FLAG_BRAKING
    } else {
        car.flags &= ~CAR_FLAG_BRAKING
    }
    
    // Reversed flag
    if car.velocity.x < -1.0 {
        car.flags |= CAR_FLAG_REVERSED
    } else {
        car.flags &= ~CAR_FLAG_REVERSED
    }
    
    // Wheelspin flag
    let spinning = car.tires[2].slipflag == SLIP_ACCEL_SPIN ||
                   car.tires[3].slipflag == SLIP_ACCEL_SPIN
    if spinning {
        car.flags |= CAR_FLAG_WHEELSPIN
    } else {
        car.flags &= ~CAR_FLAG_WHEELSPIN
    }
    
    // Offroad flag
    let offroad = car.roadcode[0] > 0 ||  // PAVEMENT = 0
                  car.roadcode[1] > 0 ||
                  car.roadcode[2] > 0 ||
                  car.roadcode[3] > 0
    if offroad {
        car.flags |= CAR_FLAG_OFFROAD
    } else {
        car.flags &= ~CAR_FLAG_OFFROAD
    }
}

// MARK: - Main Physics Step

func physicsStep(_ car: inout CarPhysics, _ input: InputState, _ carDef: CarDef, _ track: Track?, antiSpinForce: f32 = 100.0) {
    // Apply controls
    applyControls(&car, input, carDef)
    
    if car.crashflag {
        return
    }
    
    // Calculate gravity in body frame
    car.gravity = calcGravity(car.orientation)
    
    // Determine road surface
    determineRoadSurface(&car, track)
    
    // Update tire loads
    updateTireLoads(&car, carDef)
    
    // Update tires (forces, slip, etc.)
    updateTires(&car)
    
    // Calculate drag
    calcDrag(&car)
    
    // Calculate forces
    calcForces1(&car)
    calcForces2(&car)
    
    // Apply anti-spin
    applyAntiSpin(&car, antiSpinForce)
    
    // Calculate moments
    calcTorques(&car, carDef)
    
    // Calculate accelerations
    calcAccelerations(&car)
    
    // Integrate velocities
    integrateVelocities(&car)
    
    // Integrate positions
    integratePositions(&car)
    
    // Check airborne
    checkAirborne(&car)
    
    // Update flags
    updateFlags(&car)
    
    // Update suspension
    updateSuspension(&car, carDef)
    
    // Update time
    car.thetime += car.dt
}

// MARK: - Initialize Physics

func initializePhysics(_ car: inout CarPhysics, _ carDef: CarDef) {
    car.mass = carDef.mass
    car.massinv = 1.0 / carDef.mass
    car.rollresist = carDef.rollresist
    car.srefpcybo2 = carDef.srefpcybo2
    
    // Initialize tires
    initializeTires(&car, carDef)
    
    // Initialize drivetrain
    initializeDrivetrain(&car, carDef)
    
    // Reset state
    car.position = Vec3(x: 0, y: 0, z: 5)
    car.orientation = Mat3()
    car.velocity = Vec3()
    car.angularVel = Vec3()
    car.force = Vec3()
    car.moment = Vec3()
    car.acceleration = Vec3()
    car.angularAccel = Vec3()
    car.centerForce = Vec3()
    car.centerMoment = Vec3()
    car.flags = 0
    car.crashflag = false
}

// MARK: - Reset Car

func resetCar(_ car: inout CarPhysics, _ startPos: Vec3, _ startOrientation: Mat3) {
    car.position = startPos
    car.orientation = startOrientation
    car.velocity = Vec3()
    car.angularVel = Vec3()
    car.rpm = IDLE_RPM
    car.throttle = 0
    car.brake = 0
    car.steerangle = 0
    car.gear = GEAR_NEUTRAL
    car.flags = 0
    car.crashflag = false
}
