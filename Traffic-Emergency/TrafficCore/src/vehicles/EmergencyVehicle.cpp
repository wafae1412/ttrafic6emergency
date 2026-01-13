#include "Vehicules/EmergencyVehicle.h"
#include "Intersection.h"
#include "RoadNetwork.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

// ==================== BASE EMERGENCY VEHICLE ====================

EmergencyVehicle::EmergencyVehicle(EmergencyType type, EmergencyPriority priority, 
                                 Vector3 position, int id)
    : Vehicule(position, id)
    , emergencyType(type)
    , priority(priority)
    , missionState(MissionState::IDLE)
    , lightsActive(false)
    , sirenActive(false)
    , lightFlashTimer(0.0f)
    , sirenRange(100.0f)
    , emergencyDestination({0, 0, 0})
    , baseLocation(position)
    , emergencyMaxSpeed(25.0f)  // Higher than normal vehicles
    , emergencyAcceleration(3.0f)  // Faster acceleration
    , emergencyLightColor(RED)
    , emergencyLightIntensity(1.0f)
{
    // Set emergency-specific performance
    maxSpeed = emergencyMaxSpeed;
    acceleration = emergencyAcceleration;
    
    // Configure based on emergency type
    switch (type) {
        case EmergencyType::AMBULANCE:
            emergencyLightColor = Color{255, 0, 0, 255}; // Red
            sirenRange = 120.0f;
            break;
        case EmergencyType::FIRE_TRUCK:
            emergencyLightColor = Color{255, 100, 0, 255}; // Orange-Red
            sirenRange = 150.0f;
            maxSpeed = 20.0f; // Slower due to size
            break;
        case EmergencyType::POLICE_CAR:
            emergencyLightColor = Color{0, 0, 255, 255}; // Blue
            sirenRange = 100.0f;
            maxSpeed = 30.0f; // Fastest
            break;
        case EmergencyType::RESCUE_VEHICLE:
            emergencyLightColor = Color{255, 255, 0, 255}; // Yellow
            sirenRange = 110.0f;
            break;
    }
}

void EmergencyVehicle::update(float deltaTime) {
    // Update emergency effects (lights, siren)
    updateEmergencyEffects(deltaTime);
    
    // Update mission logic
    updateMissionLogic(deltaTime);
    
    // Influence nearby vehicles if emergency mode is active
    if (lightsActive || sirenActive) {
        influenceNearbyVehicles();
    }
    
    // Update emergency-specific movement
    updateEmergencyMovement(deltaTime);
    
    // Call parent update for basic vehicle behavior
    Vehicule::update(deltaTime);
}

void EmergencyVehicle::draw() {
    // Draw base vehicle
    Vehicule::draw();
    
    // Draw emergency effects
    if (lightsActive) {
        drawEmergencyLights();
    }
    
    if (sirenActive) {
        drawSirenEffect();
    }
}

void EmergencyVehicle::activateEmergencyMode() {
    lightsActive = true;
    sirenActive = true;
    
    // Increase performance for emergency response
    maxSpeed = emergencyMaxSpeed;
    acceleration = emergencyAcceleration;
    
    // Change to emergency state if idle
    if (missionState == MissionState::IDLE) {
        missionState = MissionState::RESPONDING;
    }
}

void EmergencyVehicle::deactivateEmergencyMode() {
    lightsActive = false;
    sirenActive = false;
    
    // Release all preempted intersections
    for (auto* intersection : preemptedIntersections) {
        releaseTrafficLight(intersection);
    }
    preemptedIntersections.clear();
    
    // Return to normal performance
    maxSpeed = 15.0f; // Normal vehicle speed
    acceleration = 1.5f; // Normal acceleration
}

void EmergencyVehicle::startMission(Vector3 destination) {
    emergencyDestination = destination;
    missionState = MissionState::RESPONDING;
    activateEmergencyMode();
    calculateEmergencyRoute();
}

void EmergencyVehicle::completeMission() {
    missionState = MissionState::ON_SCENE;
    deactivateEmergencyMode();
}

void EmergencyVehicle::returnToBase() {
    emergencyDestination = baseLocation;
    missionState = MissionState::RETURNING;
    // Keep lights on but reduce priority during return
    lightsActive = true;
    sirenActive = false;
    calculateEmergencyRoute();
}

bool EmergencyVehicle::canIgnoreTrafficLights() const {
    return (lightsActive || sirenActive) && 
           (missionState == MissionState::RESPONDING || 
            missionState == MissionState::RETURNING);
}

bool EmergencyVehicle::hasRightOfWay() const {
    return lightsActive || sirenActive;
}

float EmergencyVehicle::getInfluenceRadius() const {
    if (!hasRightOfWay()) return 0.0f;
    
    // Influence radius based on priority and speed
    float baseRadius = sirenRange;
    float speedMultiplier = currentSpeed / maxSpeed;
    return baseRadius * (0.5f + 0.5f * speedMultiplier);
}

void EmergencyVehicle::preemptTrafficLight(Intersection* intersection) {
    if (!intersection) return;
    
    // Add to preempted list if not already there
    auto it = std::find(preemptedIntersections.begin(), 
                       preemptedIntersections.end(), intersection);
    if (it == preemptedIntersections.end()) {
        preemptedIntersections.push_back(intersection);
        // TODO: Call intersection->preemptForEmergency(this)
    }
}

void EmergencyVehicle::releaseTrafficLight(Intersection* intersection) {
    if (!intersection) return;
    
    // Remove from preempted list
    auto it = std::find(preemptedIntersections.begin(), 
                       preemptedIntersections.end(), intersection);
    if (it != preemptedIntersections.end()) {
        preemptedIntersections.erase(it);
        // TODO: Call intersection->releasePreemption(this)
    }
}

// ==================== PRIVATE METHODS ====================

void EmergencyVehicle::updateEmergencyEffects(float deltaTime) {
    if (lightsActive) {
        lightFlashTimer += deltaTime;
        
        // Flash lights at 2 Hz (0.5 second intervals)
        if (lightFlashTimer >= 0.5f) {
            lightFlashTimer = 0.0f;
            emergencyLightIntensity = (emergencyLightIntensity > 0.5f) ? 0.3f : 1.0f;
        }
    }
}

void EmergencyVehicle::updateMissionLogic(float deltaTime) {
    switch (missionState) {
        case MissionState::RESPONDING:
            // Check if we've reached the emergency destination
            if (Vector3Distance(position, emergencyDestination) < 5.0f) {
                completeMission();
            }
            break;
            
        case MissionState::ON_SCENE:
            // TODO: Implement on-scene behavior (stay for a duration)
            break;
            
        case MissionState::RETURNING:
            // Check if we've returned to base
            if (Vector3Distance(position, baseLocation) < 5.0f) {
                missionState = MissionState::IDLE;
                deactivateEmergencyMode();
            }
            break;
            
        case MissionState::IDLE:
            // Waiting for next mission
            break;
    }
}

void EmergencyVehicle::calculateEmergencyRoute() {
    // TODO: Implement emergency-specific pathfinding
    // - Shortest path regardless of traffic
    // - Prefer major roads
    // - Consider emergency lanes
    // - Real-time rerouting around obstacles
}

void EmergencyVehicle::influenceNearbyVehicles() {
    // TODO: Implement influence on nearby vehicles
    // - Make other vehicles yield/move aside
    // - Reduce their speed
    // - Change their lane if possible
}

void EmergencyVehicle::drawEmergencyLights() {
    // Draw flashing emergency lights on top of vehicle
    Vector3 lightPos1 = Vector3Add(position, {-2.0f, 3.0f, 1.0f});
    Vector3 lightPos2 = Vector3Add(position, {2.0f, 3.0f, 1.0f});
    
    Color lightColor = ColorAlpha(emergencyLightColor, emergencyLightIntensity);
    
    DrawSphere(lightPos1, 0.5f, lightColor);
    DrawSphere(lightPos2, 0.5f, lightColor);
    
    // Draw light beams if intensity is high
    if (emergencyLightIntensity > 0.7f) {
        DrawCylinderEx(lightPos1, Vector3Add(lightPos1, {0, 10, 0}), 
                      0.1f, 2.0f, 8, ColorAlpha(lightColor, 0.3f));
        DrawCylinderEx(lightPos2, Vector3Add(lightPos2, {0, 10, 0}), 
                      0.1f, 2.0f, 8, ColorAlpha(lightColor, 0.3f));
    }
}

void EmergencyVehicle::drawSirenEffect() {
    if (!sirenActive) return;
    
    // Draw siren influence radius (semi-transparent circle)
    float radius = getInfluenceRadius();
    Vector3 groundPos = {position.x, 0.1f, position.z};
    
    DrawCylinderEx(groundPos, groundPos, radius, radius, 16, 
                  ColorAlpha(emergencyLightColor, 0.1f));
    
    // Draw siren icon above vehicle
    Vector3 iconPos = Vector3Add(position, {0, 5.0f, 0});
    DrawSphere(iconPos, 0.8f, WHITE);
    DrawText("!", (int)(iconPos.x - 5), (int)(iconPos.y + 20), 20, RED);
}

void EmergencyVehicle::updateEmergencyMovement(float deltaTime) {
    // Emergency vehicles can move faster and more aggressively
    if (hasRightOfWay()) {
        // Reduce following distance
        desiredSpacing = 8.0f; // Closer following
        timeHeadway = 1.0f;    // Shorter time headway
        
        // More aggressive acceleration
        idmAccel = emergencyAcceleration;
    } else {
        // Normal behavior when not in emergency mode
        desiredSpacing = 15.0f;
        timeHeadway = 1.8f;
        idmAccel = 1.5f;
    }
}

bool EmergencyVehicle::shouldYieldToHigherPriority(const EmergencyVehicle* other) const {
    if (!other || !other->hasRightOfWay()) return false;
    return static_cast<int>(other->getPriority()) > static_cast<int>(priority);
}

// ==================== SPECIALIZED EMERGENCY VEHICLES ====================

// Ambulance Implementation
Ambulance::Ambulance(Vector3 position, int id)
    : EmergencyVehicle(EmergencyType::AMBULANCE, EmergencyPriority::CRITICAL, position, id)
    , medicalEquipmentWeight(500.0f)
    , patientOnBoard(false)
{
    // Ambulances are slightly slower due to medical equipment
    maxSpeed = 22.0f;
    acceleration = 2.5f;
}

void Ambulance::update(float deltaTime) {
    // Patient on board affects driving behavior
    if (patientOnBoard) {
        // Smoother acceleration/deceleration for patient comfort
        acceleration = 2.0f;
        idmDecel = 3.0f; // Gentler braking
    }
    
    EmergencyVehicle::update(deltaTime);
}

void Ambulance::draw() {
    EmergencyVehicle::draw();
    
    // Draw medical cross symbol
    Vector3 crossPos = Vector3Add(position, {0, 2.5f, 0});
    DrawCube(crossPos, 0.3f, 1.0f, 0.1f, WHITE);
    DrawCube(crossPos, 1.0f, 0.3f, 0.1f, WHITE);
}

// Fire Truck Implementation
FireTruck::FireTruck(Vector3 position, int id)
    : EmergencyVehicle(EmergencyType::FIRE_TRUCK, EmergencyPriority::HIGH, position, id)
    , waterTankLevel(1.0f)
    , ladderExtended(false)
{
    // Fire trucks are larger and heavier
    maxSpeed = 18.0f;
    acceleration = 1.8f;
    scale = 1.5f; // Larger scale
}

void FireTruck::update(float deltaTime) {
    EmergencyVehicle::update(deltaTime);
    
    // TODO: Implement fire truck specific behavior
    // - Water tank management
    // - Ladder operations
    // - Hose deployment
}

void FireTruck::draw() {
    EmergencyVehicle::draw();
    
    // Draw ladder on top (if extended)
    if (ladderExtended) {
        Vector3 ladderPos = Vector3Add(position, {0, 3.0f, 0});
        DrawCube(ladderPos, 0.5f, 0.2f, 8.0f, GRAY);
    }
}

// Police Car Implementation
PoliceCar::PoliceCar(Vector3 position, int id, EmergencyPriority priority)
    : EmergencyVehicle(EmergencyType::POLICE_CAR, priority, position, id)
    , inPursuit(false)
    , pursuitSpeed(35.0f)
{
    // Police cars are fastest emergency vehicles
    maxSpeed = 28.0f;
    acceleration = 3.5f;
}

void PoliceCar::update(float deltaTime) {
    // Pursuit mode increases speed and aggressiveness
    if (inPursuit) {
        maxSpeed = pursuitSpeed;
        acceleration = 4.0f;
        desiredSpacing = 5.0f; // Very close following
    }
    
    EmergencyVehicle::update(deltaTime);
}

void PoliceCar::draw() {
    EmergencyVehicle::draw();
    
    // Draw police badge/star symbol
    Vector3 badgePos = Vector3Add(position, {0, 2.0f, 2.0f});
    DrawSphere(badgePos, 0.4f, GOLD);
}