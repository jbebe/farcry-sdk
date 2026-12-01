// The off-road physics: every car, whoever drives it, re-tuned every physics step as the real vehicle
// it depicts and put back as the game made it when its tuning is switched off. Each step also changes
// its gear and springs its solid axles, and moves the engine of the car the player drives on.
//
// Every value is written from the car's retail one each step, so a moved slider applies at once.
#include "physics.h"

#include "axles.h"
#include "drivetrain.h"
#include "gearbox.h"
#include "real_vehicle.h"
#include "tuning.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <limits>

namespace {
    using VehicleOverhaul::Wheeled::Car;
    using VehicleOverhaul::Wheeled::Chassis;
    using VehicleOverhaul::Wheeled::kMaxWheels;
    using VehicleOverhaul::Wheeled::Parts;
    namespace RealVehicle = VehicleOverhaul::RealVehicle;

    // The most forward gears a retail gearbox may have for the overhaul to replace it.
    constexpr int kMaxGears = 8;
    // The ground's rolling resistance, 0.1 on every material in retail physicmaterial.xml.
    constexpr float kGroundRollResist = 0.1f;

    // The retail values of a car the overhaul is changing, or has yet to put back. Engine power,
    // gearing and the speed limiter are not kept: the game holds its own and resets them with the driver.
    struct Retail {
        Car car;
        // The Havok vehicle its suspension forces are named by.
        const void* vehicle;
        // The real vehicle it depicts, or null.
        const RealVehicle::Spec* real;
        float climbPower;
        float downforce;
        float spinDamping;
        float chassisResponse[3];
        float inverseInertia[3];
        float lockTime;
        float upshift;
        float downshift;
        int gearCount;
        // The first kMaxGears of its gears.
        float gears[kMaxGears];
        float steeringLock;
        float steeringAtSpeed;
        struct {
            float friction;
            float maxFriction;
            float brakeTorque;
            float springStrength;
            float dampingCompression;
            float dampingRelaxation;
            float suspensionLength;
        } wheel[kMaxWheels];
        float centreOfMass[3];
        // Whether the centre of mass is where the real vehicle has it rather than where it was.
        bool centreMoved;
        // Whether it rides on the real vehicle's solid axles.
        bool beams;
        // The suspension travel the tyre solver was last built for.
        float solverTravel = 1.0f;
        // The share of its rolling resistance its tuning keeps, for the rolling resistance after the step.
        float rolling;
    };

    // Every car being changed; a slot with no car is free. Physics thread only.
    Retail g_cars[VehicleOverhaul::Wheeled::kMaxCars]{};

    // Cars the game has destroyed, from whichever thread destroyed them, until the next step frees their
    // slots; and whether any wait.
    constexpr size_t kMaxDying = 256;
    std::atomic<Car> g_dying[kMaxDying]{};
    std::atomic<bool> g_anyDying{false};

    Retail* Find(Car car) {
        for (Retail& retail : g_cars) {
            if (retail.car == car) {
                return &retail;
            }
        }
        return nullptr;
    }

    void Gone(Car car) {
        RealVehicle::Forget(car);
        for (std::atomic<Car>& slot : g_dying) {
            Car empty = nullptr;
            if (slot.compare_exchange_strong(empty, car)) {
                g_anyDying = true;
                return;
            }
        }
    }

    // Frees the slots of the cars the game has destroyed, before a later car can take one's address.
    void FreeDying() {
        if (!g_anyDying.exchange(false)) {
            return;
        }
        for (std::atomic<Car>& slot : g_dying) {
            if (Car car = slot.exchange(nullptr); car != nullptr) {
                if (Retail* tuned = Find(car)) {
                    *tuned = {};
                }
            }
        }
    }

    // Kept by the physics step, shown by the window.
    VehicleOverhaul::Physics::Status g_status{};

    Retail Capture(Car car, const Parts& parts, const Chassis& chassis) {
        Retail retail{car, parts.vehicle, nullptr, *parts.climbPower, *parts.downforce, *parts.spinDamping};
        std::copy_n(parts.chassisResponse, 3, retail.chassisResponse);
        std::copy_n(parts.inverseInertia, 3, retail.inverseInertia);
        retail.lockTime = *parts.lockTime;
        retail.upshift = *parts.upshift;
        retail.downshift = *parts.downshift;
        retail.gearCount = *parts.gearCount;
        std::copy_n(parts.gears, (std::min)(retail.gearCount, kMaxGears), retail.gears);
        retail.steeringLock = *parts.steeringLock;
        retail.steeringAtSpeed = *parts.steeringAtSpeed;
        for (int i = 0; i < parts.wheels; ++i) {
            const VehicleOverhaul::Wheeled::Wheel& wheel = parts.wheel[i];
            retail.wheel[i] = {*wheel.friction,       *wheel.maxFriction,         *wheel.brakeTorque,
                               *wheel.springStrength, *wheel.dampingCompression, *wheel.dampingRelaxation,
                               *wheel.suspensionLength};
        }
        std::copy_n(chassis.centreOfMass, 3, retail.centreOfMass);
        return retail;
    }

    // At the redline the engine gives no drive, as a rev limiter cuts it, so no gear runs the car on past it.
    void Write(const Retail& original, const Parts& parts, const VehicleOverhaul::Tuning::Values& t, bool redline) {
        const float drive = redline ? 0.0f : 1.0f;
        // From the game's own power and gearing, leaving out a chasing AI car's catch-up boost.
        *parts.enginePower = parts.retailEnginePower * t.enginePower * drive;
        *parts.climbPower = original.climbPower * t.climbAssist * drive;
        *parts.primaryRatio = parts.retailPrimaryRatio / t.topSpeed;
        *parts.downforce = original.downforce * t.downforce;
        *parts.spinDamping = original.spinDamping * t.spinDamping;
        *parts.lockTime = t.lockTime;
        *parts.steeringLock = original.steeringLock * t.steeringLock;
        *parts.steeringAtSpeed = original.steeringAtSpeed * t.steeringAtSpeed;

        // Havok never changes gear itself: the gearbox does it.
        *parts.upshift = std::numeric_limits<float>::max();
        *parts.downshift = -std::numeric_limits<float>::max();
        // The real vehicle's gearbox in place of Havok's, with Havok's top gear, so the car keeps its top speed.
        const RealVehicle::Spec* real = original.real;
        const int gears = real != nullptr ? static_cast<int>(real->gears.size()) : 0;
        if (gears > 0 && gears <= original.gearCount && original.gearCount <= kMaxGears) {
            const float top = original.gears[original.gearCount - 1];
            for (int i = 0; i < gears; ++i) {
                parts.gears[i] = top * real->gears[i] / real->gears.back();
            }
            *parts.gearCount = gears;
            *parts.gear = static_cast<int8_t>((std::min)(static_cast<int>(*parts.gear), gears - 1));
        }

        // The tyre solver's response is the body's inverse inertia times the factor, so both scale with it.
        const float responses[3] = {t.pitchResponse, t.rollResponse, t.yawResponse};
        for (int axis = 0; axis < 3; ++axis) {
            const float factor = parts.torqueFactors[axis];
            parts.chassisResponse[axis] =
                original.chassisResponse[axis] * (factor > 0.0f ? responses[axis] / factor : 1.0f) / t.inertia;
            parts.inverseInertia[axis] = original.inverseInertia[axis] / t.inertia;
        }

        for (int i = 0; i < parts.wheels; ++i) {
            const VehicleOverhaul::Wheeled::Wheel& wheel = parts.wheel[i];
            const auto& retail = original.wheel[i];
            *wheel.friction = retail.friction * t.tyreGrip;
            *wheel.maxFriction = retail.maxFriction * t.tyreGrip;
            *wheel.brakeTorque = retail.brakeTorque * t.brakeTorque;
            *wheel.springStrength = retail.springStrength * t.springs;
            *wheel.dampingCompression = retail.dampingCompression * t.compressionDamping;
            *wheel.dampingRelaxation = retail.dampingRelaxation * t.reboundDamping;
            *wheel.suspensionLength = retail.suspensionLength * t.suspensionTravel;
        }
    }

    // `driving`: the player still drives it, with the overhaul switched off.
    void Restore(const Retail& original, const Parts& parts, bool driving) {
        *parts.enginePower = parts.retailEnginePower;
        *parts.climbPower = original.climbPower;
        *parts.primaryRatio = parts.retailPrimaryRatio;
        // As SetDriver leaves it for a human, the only driver the overhaul takes it from.
        if (driving) {
            *parts.speedLimiter = 1;
        }
        *parts.downforce = original.downforce;
        *parts.spinDamping = original.spinDamping;
        *parts.lockTime = original.lockTime;
        *parts.upshift = original.upshift;
        *parts.downshift = original.downshift;
        *parts.gearCount = original.gearCount;
        std::copy_n(original.gears, (std::min)(original.gearCount, kMaxGears), parts.gears);
        *parts.steeringLock = original.steeringLock;
        *parts.steeringAtSpeed = original.steeringAtSpeed;
        std::copy_n(original.chassisResponse, 3, parts.chassisResponse);
        std::copy_n(original.inverseInertia, 3, parts.inverseInertia);

        for (int i = 0; i < parts.wheels; ++i) {
            const VehicleOverhaul::Wheeled::Wheel& wheel = parts.wheel[i];
            const auto& retail = original.wheel[i];
            *wheel.friction = retail.friction;
            *wheel.maxFriction = retail.maxFriction;
            *wheel.brakeTorque = retail.brakeTorque;
            *wheel.springStrength = retail.springStrength;
            *wheel.dampingCompression = retail.dampingCompression;
            *wheel.dampingRelaxation = retail.dampingRelaxation;
            *wheel.suspensionLength = retail.suspensionLength;
        }
    }

    // Puts the centre of mass where `real` has it, over the car's own track and between its own axles, or
    // with `real` null back where the game had it. The tyre solver is left to be rebuilt.
    void PlaceCentreOfMass(Retail& original, Car car, const Chassis& chassis, const RealVehicle::Spec* real) {
        float centre[3];
        std::copy_n(original.centreOfMass, 3, centre);
        if (real != nullptr) {
            if (real->frontWeight > 0.0f) {
                centre[1] = chassis.rear + real->frontWeight * chassis.wheelbase;
            }
            centre[2] = real->stability == RealVehicle::kAtTheAxles ? chassis.axles
                                                                    : chassis.ground + chassis.track / (2.0f * real->stability);
        }
        VehicleOverhaul::Wheeled::MoveCentreOfMass(car, centre);
        original.centreMoved = real != nullptr;
    }

    void Step(Car car, float seconds) {
        FreeDying();
        const bool driven = car == VehicleOverhaul::Wheeled::Player();
        const RealVehicle::Spec* real = nullptr;
        // A car not yet paired with the vehicle it depicts keeps the game's values for the step or two that takes.
        const bool named = RealVehicle::Named(car, real);
        const VehicleOverhaul::Tuning::Values tuning = VehicleOverhaul::Tuning::Current(real);
        const bool wanted = named && tuning.enabled;
        Retail* tuned = Find(car);
        if (!driven && !wanted && tuned == nullptr) {
            return;
        }

        const Chassis chassis = VehicleOverhaul::Wheeled::ChassisOf(car);
        const VehicleOverhaul::Wheeled::Readout readout = VehicleOverhaul::Wheeled::ReadoutOf(car);
        const RealVehicle::Spec* beams = wanted && tuning.solidAxles ? real : nullptr;
        if (driven) {
            const float height = chassis.centreOfMass[2] - chassis.ground;
            g_status = {readout, real, height,
                        chassis.wheelbase > 0.0f ? (chassis.centreOfMass[1] - chassis.rear) / chassis.wheelbase : 0.0f,
                        height > 0.0f ? chassis.track / (2.0f * height) : 0.0f, chassis.grip};
            g_status.motion.rpm = VehicleOverhaul::Drivetrain::Step(car, real, readout, seconds);
        }
        VehicleOverhaul::Axles::Lean(car, beams);

        const Parts parts = VehicleOverhaul::Wheeled::PartsOf(car);
        if (tuned == nullptr) {
            // A free slot; with every slot a live car's, the car keeps the game's values.
            tuned = wanted ? Find(nullptr) : nullptr;
            if (tuned == nullptr) {
                return;
            }
            *tuned = Capture(car, parts, chassis);
        }
        tuned->real = real;
        tuned->rolling = tuning.rollingResistance;

        if (wanted) {
            Write(*tuned, parts, tuning, VehicleOverhaul::Drivetrain::AtRedline(readout));
            // The player's car loses the game's 60 km/h ceiling; the AI has none, and a car no one drives keeps it.
            if (driven) {
                *parts.speedLimiter = 0;
            }
            const VehicleOverhaul::Gearbox::Shifts shifts{
                tuned->upshift,
                real != nullptr && real->downshift > 0.0f ? VehicleOverhaul::Drivetrain::HavokRpm(real, real->downshift)
                                                          : tuned->downshift,
                tuning.shiftTime, tuning.downshiftTime};
            VehicleOverhaul::Gearbox::Step(parts, readout, shifts,
                                           kGroundRollResist * tuning.rollingResistance * readout.gravityDown,
                                           chassis.grip > 0.0f);
        } else {
            Restore(*tuned, parts, driven);
        }

        // After the values, since the solver is built from the suspensions' length.
        const RealVehicle::Spec* centre = wanted && tuning.realCentreOfMass ? real : nullptr;
        const float travel = wanted ? tuning.suspensionTravel : 1.0f;
        const bool moveCentre = (centre != nullptr) != tuned->centreMoved;
        if (moveCentre) {
            PlaceCentreOfMass(*tuned, car, chassis, centre);
        }
        if (moveCentre || travel != tuned->solverTravel) {
            VehicleOverhaul::Wheeled::RebuildSolver(car);
            tuned->solverTravel = travel;
        }
        if (beams != nullptr) {
            VehicleOverhaul::Axles::Hang(parts, *beams);
        }
        tuned->beams = beams != nullptr;
        if (!wanted) {
            *tuned = {};
        }
    }

    float Rolling(Car car) {
        const Retail* tuned = Find(car);
        return tuned != nullptr ? tuned->rolling : 1.0f;
    }

    void Suspend(const void* vehicle, float mass, const VehicleOverhaul::Wheeled::Suspension* wheels, float* forces) {
        for (const Retail& tuned : g_cars) {
            if (tuned.car != nullptr && tuned.vehicle == vehicle) {
                if (tuned.beams) {
                    VehicleOverhaul::Axles::Spring(mass, *tuned.real, wheels, forces);
                }
                return;
            }
        }
    }
}

namespace VehicleOverhaul::Physics {

bool Install() { return Wheeled::Install(&Step, &Rolling, &Suspend, &Gone); }

bool Latest(Status& status) {
    if (Wheeled::Player() == nullptr) {
        return false;
    }
    status = g_status;
    return true;
}

}
