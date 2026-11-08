import Foundation

// MARK: - Torque Curves

// Standard torque curve - balanced performance
let stdTorqueCurve: TorqueCurve = {
    var curve = TorqueCurve()
    curve.data = [
        [  75, -10, -30, -50, -70, -80, -80, -80, -80, -80, -80, -80 ],
        [  75, 100,   1, -12, -29, -41, -49, -60, -71, -76, -78, -80 ],
        [  75, 150,  32,  26,  12,  -2, -18, -40, -62, -71, -76, -80 ],
        [  75, 150,  63,  63,  53,  37,  13, -20, -53, -67, -73, -80 ],
        [  75, 150,  94, 101,  94,  76,  44,   0, -44, -62, -71, -80 ],
        [  75, 175, 126, 139, 136, 114,  76,  20, -36, -58, -69, -80 ],
        [  75, 175, 157, 177, 177, 153, 107,  40, -27, -53, -67, -80 ],
        [  75, 175, 188, 214, 218, 192, 138,  60, -18, -49, -64, -80 ],
        [  75, 177, 219, 252, 259, 231, 169,  80,  -9, -44, -62, -80 ],
        [  75, 200, 250, 290, 300, 270, 200, 100,   0, -40, -60, -80 ]
    ]
    return curve
}()

// Rush torque curve - more aggressive mid-range
let rushTorqueCurve: TorqueCurve = {
    var curve = TorqueCurve()
    curve.data = [
        [ 100, -12, -33, -51, -61, -54, -71, -75, -75, -75, -75, -75 ],
        [ 100, 112,  62,   3, -30, -51, -65, -69, -71, -73, -75, -75 ],
        [ 100, 114, 113, 112, 104,  70,  87,  32, -32, -62, -70, -75 ],
        [ 100, 116, 126, 131, 136, 136, 131,  90,  -1, -36, -69, -75 ],
        [ 100, 119, 137, 151, 161, 170, 175, 160,  90,   0, -50, -75 ],
        [ 100, 127, 156, 178, 196, 215, 223, 225, 205,  75, -32, -75 ],
        [ 100, 133, 163, 190, 212, 230, 245, 256, 243, 108, -23, -75 ],
        [ 100, 137, 175, 206, 230, 250, 265, 280, 282, 175, -10, -75 ],
        [ 100, 146, 186, 222, 248, 275, 293, 305, 310, 251,   4, -69 ],
        [ 100, 155, 202, 240, 275, 300, 320, 327, 328, 312,  49, -65 ]
    ]
    return curve
}()

// MARK: - Car Names

let carNames: [String] = [
    "Rocket",
    "Venom",
    "Crusher",
    "Phantom",
    "Wraith",
    "Eliminator",
    "Banshee",
    "Secret"
]

// MARK: - Car Definitions

let carDefinitions: [CarDef] = {
    var cars: [CarDef] = []
    
    // Car 0: Rocket - High speed sports car
    var rocket = CarDef()
    rocket.name = "Rocket"
    rocket.mass = 3200.0 / GRAVITY_ACCEL  // Lighter
    rocket.I = [1400.0, 2400.0, 2400.0]
    rocket.springrate = [-4200, -4200, -2800, -2800]  // Stiff for speed
    rocket.farspringrate = -1200
    rocket.rarspringrate = 0
    rocket.cdamping = [-550, -550, -350, -350]
    rocket.rdamping = [-550, -550, -350, -350]
    rocket.steerratio = 14.0
    rocket.swtpg = 4.0
    rocket.srefpcybo2 = 0.0082  // Low drag
    rocket.rollresist = 32.0
    rocket.brakebal = 0.68
    rocket.engmi = 0.5
    rocket.dwratio = 3.5
    rocket.clutchmaxt = 500.0
    rocket.transarray = [-2.4, 0, 1.9, 1.5, 1.2, 1.0]
    rocket.torqueCurve = rushTorqueCurve
    rocket.upshiftangvel = 5750 * RPM_TO_RDPS
    rocket.downshiftangvel = 3500 * RPM_TO_RDPS
    rocket.tires[TIRE_FL].setAsFrontTire()
    rocket.tires[TIRE_FR].setAsFrontTire()
    rocket.tires[TIRE_RL].setAsRearTire()
    rocket.tires[TIRE_RR].setAsRearTire()
    // Tire geometry (from CG to contact patch)
    rocket.TIRER = [
        [4.7, 2.5, -1.5],   // FL
        [4.7, -2.5, -1.5],  // FR
        [-4.7, 2.5, -1.5],  // RL
        [-4.7, -2.5, -1.5]  // RR
    ]
    cars.append(rocket)
    
    // Car 1: Venom - Balanced
    var venom = CarDef()
    venom.name = "Venom"
    venom.mass = 3400.0 / GRAVITY_ACCEL
    venom.I = [1500.0, 2500.0, 2500.0]
    venom.springrate = [-4000, -4000, -2600, -2600]
    venom.farspringrate = -1000
    venom.cdamping = [-500, -500, -320, -320]
    venom.rdamping = [-500, -500, -320, -320]
    venom.steerratio = 15.0
    venom.srefpcybo2 = 0.0085
    venom.rollresist = 34.0
    venom.torqueCurve = stdTorqueCurve
    cars.append(venom)
    
    // Car 2: Crusher - Heavy, high grip
    var crusher = CarDef()
    crusher.name = "Crusher"
    crusher.mass = 3800.0 / GRAVITY_ACCEL
    crusher.I = [1700.0, 2700.0, 2700.0]
    crusher.springrate = [-4500, -4500, -3000, -3000]
    crusher.farspringrate = -1400
    crusher.cdamping = [-600, -600, -400, -400]
    crusher.rdamping = [-600, -600, -400, -400]
    crusher.steerratio = 16.0
    crusher.srefpcybo2 = 0.0090
    crusher.rollresist = 38.0
    crusher.tires[TIRE_FL].PaveCfmax = 1.25
    crusher.tires[TIRE_FR].PaveCfmax = 1.25
    crusher.tires[TIRE_RL].PaveCfmax = 1.4
    crusher.tires[TIRE_RR].PaveCfmax = 1.4
    crusher.torqueCurve = stdTorqueCurve
    cars.append(crusher)
    
    // Car 3: Phantom - Light, agile
    var phantom = CarDef()
    phantom.name = "Phantom"
    phantom.mass = 3000.0 / GRAVITY_ACCEL
    phantom.I = [1300.0, 2300.0, 2300.0]
    phantom.springrate = [-3800, -3800, -2500, -2500]
    phantom.farspringrate = -800
    phantom.cdamping = [-450, -450, -300, -300]
    phantom.rdamping = [-450, -450, -300, -300]
    phantom.steerratio = 13.0  // Quick steering
    phantom.srefpcybo2 = 0.0078
    phantom.rollresist = 30.0
    phantom.torqueCurve = rushTorqueCurve
    phantom.upshiftangvel = 6000 * RPM_TO_RDPS
    cars.append(phantom)
    
    // Car 4: Wraith - All-around
    var wraith = CarDef()
    wraith.name = "Wraith"
    wraith.mass = 3300.0 / GRAVITY_ACCEL
    wraith.I = [1450.0, 2450.0, 2450.0]
    wraith.springrate = [-4100, -4100, -2700, -2700]
    wraith.farspringrate = -1100
    wraith.cdamping = [-520, -520, -340, -340]
    wraith.rdamping = [-520, -520, -340, -340]
    wraith.steerratio = 14.5
    wraith.srefpcybo2 = 0.0083
    wraith.rollresist = 33.0
    wraith.torqueCurve = stdTorqueCurve
    cars.append(wraith)
    
    // Car 5: Eliminator - Expert, high power
    var eliminator = CarDef()
    eliminator.name = "Eliminator"
    eliminator.mass = 3100.0 / GRAVITY_ACCEL
    eliminator.I = [1350.0, 2350.0, 2350.0]
    eliminator.springrate = [-4300, -4300, -2900, -2900]
    eliminator.farspringrate = -1300
    eliminator.cdamping = [-570, -570, -370, -370]
    eliminator.rdamping = [-570, -570, -370, -370]
    eliminator.steerratio = 13.5
    eliminator.srefpcybo2 = 0.0080
    eliminator.rollresist = 31.0
    eliminator.torqueCurve = rushTorqueCurve
    eliminator.upshiftangvel = 6200 * RPM_TO_RDPS
    eliminator.clutchmaxt = 550.0
    cars.append(eliminator)
    
    // Car 6: Banshee - Stunt mode specialty
    var banshee = CarDef()
    banshee.name = "Banshee"
    banshee.mass = 3150.0 / GRAVITY_ACCEL
    banshee.I = [1380.0, 2380.0, 2380.0]
    banshee.springrate = [-4000, -4000, -2700, -2700]
    banshee.farspringrate = -1000
    banshee.cdamping = [-500, -500, -330, -330]
    banshee.rdamping = [-500, -500, -330, -330]
    banshee.steerratio = 14.0
    banshee.srefpcybo2 = 0.0081
    banshee.rollresist = 32.0
    banshee.torqueCurve = rushTorqueCurve
    cars.append(banshee)
    
    // Car 7: Secret - Unlockable supercar
    var secret = CarDef()
    secret.name = "Secret"
    secret.mass = 2900.0 / GRAVITY_ACCEL
    secret.I = [1250.0, 2250.0, 2250.0]
    secret.springrate = [-4400, -4400, -3000, -3000]
    secret.farspringrate = -1400
    secret.cdamping = [-580, -580, -380, -380]
    secret.rdamping = [-580, -580, -380, -380]
    secret.steerratio = 12.5  // Very quick
    secret.srefpcybo2 = 0.0075  // Very low drag
    secret.rollresist = 29.0
    secret.tires[TIRE_FL].PaveCfmax = 1.25
    secret.tires[TIRE_FR].PaveCfmax = 1.25
    secret.tires[TIRE_RL].PaveCfmax = 1.4
    secret.tires[TIRE_RR].PaveCfmax = 1.4
    secret.torqueCurve = rushTorqueCurve
    secret.upshiftangvel = 6500 * RPM_TO_RDPS
    secret.clutchmaxt = 600.0
    secret.dwratio = 3.8  // Higher diff ratio
    cars.append(secret)
    
    return cars
}()

// MARK: - Anti-Spin Force Tables

// Anti-spin force per car type and difficulty
// [carType][difficulty]
let antiSpinTable: [[f32]] = [
    [600, 300, 150],  // Beginner
    [400, 200, 100],  // Intermediate
    [200, 100, 50],   // Expert
    [10, 5, 0]        // Pro
]

func getAntiSpinForce(_ carType: Int, _ difficulty: Int) -> f32 {
    let carIdx = min(max(0, carType / 2), 3)  // Map 8 cars to 4 types
    let diffIdx = min(max(0, difficulty), 2)
    return antiSpinTable[carIdx][diffIdx]
}
