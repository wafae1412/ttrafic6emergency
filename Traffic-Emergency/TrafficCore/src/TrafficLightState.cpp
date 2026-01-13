#include "TrafficLightState.h"
#include "Intersection.h"
#include "Vehicules/EmergencyVehicle.h"
#include "raymath.h"
#include <iostream>

// ==================== RED LIGHT STATE ====================

RedLightState::RedLightState(float duration) 
    : duration(duration), timer(0.0f) {}

void RedLightState::enter(Intersection* intersection) {
    timer = 0.0f;
    std::cout << "Traffic light entering RED state for " << duration << "s" << std::endl;
}

void RedLightState::update(Intersection* intersection, float deltaTime) {
    timer += deltaTime;
    
    // Transition to green after duration
    if (timer >= duration) {
        intersection->changeState(TrafficLightStateFactory::createGreenState());
    }
}

void RedLightState::exit(Intersection* intersection) {
    std::cout << "Traffic light exiting RED state" << std::endl;
}

bool RedLightState::canEnter(Intersection* intersection) const {
    // Only emergency vehicles can enter during red light
    return false;
}

void RedLightState::handleEmergencyVehicle(Intersection* intersection, 
                                          EmergencyVehicle* vehicle) {
    if (!vehicle || !vehicle->hasRightOfWay()) return;
    
    // Preempt to emergency state
    intersection->changeState(
        TrafficLightStateFactory::createEmergencyState(vehicle, this)
    );
}

// ==================== YELLOW LIGHT STATE ====================

YellowLightState::YellowLightState(float duration) 
    : duration(duration), timer(0.0f) {}

void YellowLightState::enter(Intersection* intersection) {
    timer = 0.0f;
    std::cout << "Traffic light entering YELLOW state for " << duration << "s" << std::endl;
}

void YellowLightState::update(Intersection* intersection, float deltaTime) {
    timer += deltaTime;
    
    // Transition to red after duration
    if (timer >= duration) {
        intersection->changeState(TrafficLightStateFactory::createRedState());
    }
}

void YellowLightState::exit(Intersection* intersection) {
    std::cout << "Traffic light exiting YELLOW state" << std::endl;
}

bool YellowLightState::canEnter(Intersection* intersection) const {
    // Vehicles can enter if they're too close to stop safely
    // TODO: Implement distance-based logic
    return true;
}

void YellowLightState::handleEmergencyVehicle(Intersection* intersection, 
                                             EmergencyVehicle* vehicle) {
    if (!vehicle || !vehicle->hasRightOfWay()) return;
    
    // Preempt to emergency state
    intersection->changeState(
        TrafficLightStateFactory::createEmergencyState(vehicle, this)
    );
}

// ==================== GREEN LIGHT STATE ====================

GreenLightState::GreenLightState(float duration) 
    : duration(duration), timer(0.0f) {}

void GreenLightState::enter(Intersection* intersection) {
    timer = 0.0f;
    std::cout << "Traffic light entering GREEN state for " << duration << "s" << std::endl;
}

void GreenLightState::update(Intersection* intersection, float deltaTime) {
    timer += deltaTime;
    
    // Transition to yellow after duration
    if (timer >= duration) {
        intersection->changeState(TrafficLightStateFactory::createYellowState());
    }
}

void GreenLightState::exit(Intersection* intersection) {
    std::cout << "Traffic light exiting GREEN state" << std::endl;
}

bool GreenLightState::canEnter(Intersection* intersection) const {
    return true;
}

void GreenLightState::handleEmergencyVehicle(Intersection* intersection, 
                                            EmergencyVehicle* vehicle) {
    // Green light doesn't need preemption, emergency vehicle can proceed
    // But we might want to extend green time or notify other directions
}

// ==================== EMERGENCY PREEMPTION STATE ====================

EmergencyPreemptionState::EmergencyPreemptionState(EmergencyVehicle* vehicle, 
                                                   TrafficLightState* prevState)
    : emergencyVehicle(vehicle)
    , previousState(prevState)
    , preemptionTimer(0.0f)
    , clearanceTime(5.0f) // Time to clear intersection after emergency vehicle passes
{
}

EmergencyPreemptionState::~EmergencyPreemptionState() {
    // Don't delete previousState here - it's managed by the intersection
}

void EmergencyPreemptionState::enter(Intersection* intersection) {
    preemptionTimer = 0.0f;
    std::cout << "Traffic light entering EMERGENCY PREEMPTION state" << std::endl;
    
    // Notify emergency vehicle that intersection is preempted
    if (emergencyVehicle) {
        emergencyVehicle->preemptTrafficLight(intersection);
    }
}

void EmergencyPreemptionState::update(Intersection* intersection, float deltaTime) {
    preemptionTimer += deltaTime;
    
    // Check if emergency vehicle has cleared the intersection
    if (isVehicleCleared()) {
        // Wait for clearance time then return to normal operation
        if (preemptionTimer >= clearanceTime) {
            // Return to green state (safe for all traffic)
            intersection->changeState(TrafficLightStateFactory::createGreenState());
        }
    }
}

void EmergencyPreemptionState::exit(Intersection* intersection) {
    std::cout << "Traffic light exiting EMERGENCY PREEMPTION state" << std::endl;
    
    // Release emergency vehicle
    if (emergencyVehicle) {
        emergencyVehicle->releaseTrafficLight(intersection);
    }
}

bool EmergencyPreemptionState::canEnter(Intersection* intersection) const {
    // Only the emergency vehicle that triggered preemption can enter
    // All other traffic must wait
    return false;
}

Color EmergencyPreemptionState::getLightColor() const {
    // Flash between green and off to indicate emergency preemption
    float flashRate = 4.0f; // 4 Hz flashing
    bool isOn = (int)(preemptionTimer * flashRate) % 2 == 0;
    return isOn ? GREEN : Color{0, 100, 0, 255}; // Dim green when "off"
}

void EmergencyPreemptionState::handleEmergencyVehicle(Intersection* intersection, 
                                                     EmergencyVehicle* vehicle) {
    // Check if this is a higher priority emergency vehicle
    if (vehicle && emergencyVehicle && 
        vehicle->shouldYieldToHigherPriority(emergencyVehicle)) {
        // Switch to the higher priority vehicle
        emergencyVehicle->releaseTrafficLight(intersection);
        emergencyVehicle = vehicle;
        vehicle->preemptTrafficLight(intersection);
        preemptionTimer = 0.0f; // Reset timer
    }
}

bool EmergencyPreemptionState::isVehicleCleared() const {
    if (!emergencyVehicle) return true;
    
    // TODO: Implement proper intersection clearance detection
    // For now, assume vehicle is cleared after a certain time
    return preemptionTimer >= 10.0f;
}

// ==================== TRAFFIC LIGHT STATE FACTORY ====================

TrafficLightState* TrafficLightStateFactory::createRedState(float duration) {
    return new RedLightState(duration);
}

TrafficLightState* TrafficLightStateFactory::createYellowState(float duration) {
    return new YellowLightState(duration);
}

TrafficLightState* TrafficLightStateFactory::createGreenState(float duration) {
    return new GreenLightState(duration);
}

TrafficLightState* TrafficLightStateFactory::createEmergencyState(EmergencyVehicle* vehicle, 
                                                                 TrafficLightState* prevState) {
    return new EmergencyPreemptionState(vehicle, prevState);
}