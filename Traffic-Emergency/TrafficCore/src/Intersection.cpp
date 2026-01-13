#include "Intersection.h"
#include "Vehicules/Vehicule.h"
#include "Vehicules/EmergencyVehicle.h"
#include "TrafficLightState.h"
#include "raymath.h"
#include <algorithm>
#include <iostream>

Intersection::Intersection(Node* node) 
    : node(node)
    , currentState(nullptr)
    , trafficLightEnabled(false)
    , stateTimer(0.0f)
    , currentEmergencyVehicle(nullptr)
    , lastVehicleExitTime(0.0f)
    , minimumGapTime(2.0f)
{
    // Si c'est un rond-point, créer sa géométrie
    if (node->GetType() == ROUNDABOUT) {
        roundaboutGeometry = std::make_unique<RoundaboutGeometry>(
            node->GetPosition(),
            node->GetRadius(),
            node->GetRadius() * 0.4f
        );
    }
    
    // Initialize traffic light system for traffic light nodes
    initializeTrafficLight();
}

Intersection::~Intersection() {
    delete currentState;
}

void Intersection::Draw() const {
    // Dessiner le rond-point si c'en est un
    if (roundaboutGeometry) {
        roundaboutGeometry->Draw();
    } else {
        // Sinon, dessiner le noeud normalement
        node->Draw();
    }
    
    // Draw traffic light if enabled
    if (trafficLightEnabled) {
        drawTrafficLight();
    }
    
    // Draw emergency indicator if preempted
    if (currentEmergencyVehicle) {
        drawEmergencyIndicator();
    }
}

bool Intersection::CanEnter(Vehicule* vehicle) const {
    if (!vehicle) return false;
    
    // Check for emergency vehicle priority
    EmergencyVehicle* emergencyVehicle = dynamic_cast<EmergencyVehicle*>(vehicle);
    if (emergencyVehicle && emergencyVehicle->canIgnoreTrafficLights()) {
        return true; // Emergency vehicles always have right of way
    }
    
    // Check traffic light state
    if (currentState) {
        return currentState->canEnter(const_cast<Intersection*>(this));
    }
    
    // Check for collision with other vehicles
    if (wouldCauseCollision(vehicle)) {
        return false;
    }
    
    // Roundabout specific logic
    if (node->GetType() == ROUNDABOUT) {
        // TODO: Implement roundabout entry logic
        return !isOccupied();
    }
    
    return true;
}

void Intersection::Update(float deltaTime) {
    stateTimer += deltaTime;
    
    // Update traffic light state
    if (currentState) {
        currentState->update(this, deltaTime);
    }
    
    // Check for approaching emergency vehicles
    if (checkEmergencyVehicleApproach()) {
        // Emergency vehicle detected - handled in checkEmergencyVehicleApproach()
    }
    
    // Update vehicle queue
    updateVehicleQueue(deltaTime);
}

void Intersection::changeState(TrafficLightState* newState) {
    if (currentState) {
        currentState->exit(this);
        delete currentState;
    }
    
    currentState = newState;
    stateTimer = 0.0f;
    
    if (currentState) {
        currentState->enter(this);
    }
}

bool Intersection::hasTrafficLight() const {
    return trafficLightEnabled && (node->GetType() == TRAFFIC_LIGHT);
}

void Intersection::requestEmergencyPreemption(EmergencyVehicle* vehicle) {
    if (!vehicle || !vehicle->hasRightOfWay()) return;
    
    // Add to preempting vehicles list
    auto it = std::find(preemptingVehicles.begin(), preemptingVehicles.end(), vehicle);
    if (it == preemptingVehicles.end()) {
        preemptingVehicles.push_back(vehicle);
    }
    
    // Set as current emergency vehicle if higher priority
    if (!currentEmergencyVehicle || 
        vehicle->shouldYieldToHigherPriority(currentEmergencyVehicle)) {
        currentEmergencyVehicle = vehicle;
        
        // Trigger emergency preemption in traffic light
        if (currentState) {
            currentState->handleEmergencyVehicle(this, vehicle);
        }
    }
}

void Intersection::releaseEmergencyPreemption(EmergencyVehicle* vehicle) {
    if (!vehicle) return;
    
    // Remove from preempting vehicles list
    auto it = std::find(preemptingVehicles.begin(), preemptingVehicles.end(), vehicle);
    if (it != preemptingVehicles.end()) {
        preemptingVehicles.erase(it);
    }
    
    // Clear current emergency vehicle if it's this one
    if (currentEmergencyVehicle == vehicle) {
        currentEmergencyVehicle = nullptr;
        
        // Find next highest priority emergency vehicle
        for (auto* emergencyVeh : preemptingVehicles) {
            if (!currentEmergencyVehicle || 
                emergencyVeh->shouldYieldToHigherPriority(currentEmergencyVehicle)) {
                currentEmergencyVehicle = emergencyVeh;
            }
        }
    }
}

bool Intersection::isPreemptedBy(EmergencyVehicle* vehicle) const {
    return currentEmergencyVehicle == vehicle;
}

void Intersection::addVehicleToQueue(Vehicule* vehicle) {
    if (!vehicle) return;
    
    auto it = std::find(vehicleQueue.begin(), vehicleQueue.end(), vehicle);
    if (it == vehicleQueue.end()) {
        vehicleQueue.push_back(vehicle);
    }
}

void Intersection::removeVehicleFromQueue(Vehicule* vehicle) {
    if (!vehicle) return;
    
    auto it = std::find(vehicleQueue.begin(), vehicleQueue.end(), vehicle);
    if (it != vehicleQueue.end()) {
        vehicleQueue.erase(it);
        lastVehicleExitTime = stateTimer;
    }
}

Vector3 Intersection::getPosition() const {
    return node ? node->GetPosition() : Vector3{0, 0, 0};
}

float Intersection::getRadius() const {
    return node ? node->GetRadius() : 0.0f;
}

NodeType Intersection::getType() const {
    return node ? node->GetType() : SIMPLE_INTERSECTION;
}

bool Intersection::isOccupied() const {
    return !vehicleQueue.empty();
}

bool Intersection::wouldCauseCollision(Vehicule* vehicle) const {
    if (!vehicle || vehicleQueue.empty()) return false;
    
    Vector3 vehiclePos = vehicle->getPosition();
    float vehicleRadius = 3.0f; // Approximate vehicle radius
    
    // Check collision with vehicles in queue
    for (const auto* queuedVehicle : vehicleQueue) {
        if (queuedVehicle == vehicle) continue;
        
        Vector3 queuedPos = queuedVehicle->getPosition();
        float distance = Vector3Distance(vehiclePos, queuedPos);
        
        if (distance < vehicleRadius * 2) {
            return true; // Collision detected
        }
    }
    
    return false;
}

// ==================== PRIVATE METHODS ====================

void Intersection::initializeTrafficLight() {
    if (node->GetType() == TRAFFIC_LIGHT) {
        trafficLightEnabled = true;
        // Start with red state
        currentState = TrafficLightStateFactory::createRedState(getRedDuration());
        if (currentState) {
            currentState->enter(this);
        }
    }
}

void Intersection::drawTrafficLight() const {
    if (!currentState) return;
    
    Vector3 pos = node->GetPosition();
    Color lightColor = currentState->getLightColor();
    
    // Draw traffic light poles at intersection corners
    float offset = node->GetRadius() + 5.0f;
    Vector3 positions[4] = {
        {pos.x + offset, pos.y, pos.z + offset},
        {pos.x - offset, pos.y, pos.z + offset},
        {pos.x - offset, pos.y, pos.z - offset},
        {pos.x + offset, pos.y, pos.z - offset}
    };
    
    for (int i = 0; i < 4; i++) {
        // Draw pole
        DrawCylinder(positions[i], 0.3f, 0.3f, 8.0f, DARKGRAY);
        
        // Draw light housing
        Vector3 lightPos = {positions[i].x, positions[i].y + 7.0f, positions[i].z};
        DrawCube(lightPos, 1.0f, 2.0f, 0.5f, BLACK);
        
        // Draw active light
        Vector3 activeLightPos = {lightPos.x, lightPos.y, lightPos.z + 0.3f};
        DrawSphere(activeLightPos, 0.3f, lightColor);
        
        // Draw other lights (dimmed)
        if (lightColor.r > lightColor.g && lightColor.r > lightColor.b) {
            // Red is active, draw dim yellow and green
            DrawSphere({activeLightPos.x, activeLightPos.y - 0.7f, activeLightPos.z}, 
                      0.3f, ColorAlpha(YELLOW, 0.3f));
            DrawSphere({activeLightPos.x, activeLightPos.y - 1.4f, activeLightPos.z}, 
                      0.3f, ColorAlpha(GREEN, 0.3f));
        } else if (lightColor.g > lightColor.r && lightColor.g > lightColor.b) {
            // Green is active
            DrawSphere({activeLightPos.x, activeLightPos.y + 0.7f, activeLightPos.z}, 
                      0.3f, ColorAlpha(RED, 0.3f));
            DrawSphere({activeLightPos.x, activeLightPos.y - 0.7f, activeLightPos.z}, 
                      0.3f, ColorAlpha(YELLOW, 0.3f));
        } else {
            // Yellow is active
            DrawSphere({activeLightPos.x, activeLightPos.y + 0.7f, activeLightPos.z}, 
                      0.3f, ColorAlpha(RED, 0.3f));
            DrawSphere({activeLightPos.x, activeLightPos.y - 0.7f, activeLightPos.z}, 
                      0.3f, ColorAlpha(GREEN, 0.3f));
        }
    }
}

void Intersection::drawEmergencyIndicator() const {
    if (!currentEmergencyVehicle) return;
    
    Vector3 pos = node->GetPosition();
    
    // Draw flashing emergency indicator above intersection
    float flashRate = 3.0f;
    bool isFlashing = (int)(stateTimer * flashRate) % 2 == 0;
    
    if (isFlashing) {
        Vector3 indicatorPos = {pos.x, pos.y + 15.0f, pos.z};
        DrawSphere(indicatorPos, 2.0f, RED);
        DrawText("EMERGENCY", (int)(pos.x - 30), (int)(pos.y + 20), 20, WHITE);
    }
}

bool Intersection::checkEmergencyVehicleApproach() {
    // TODO: Implement detection of approaching emergency vehicles
    // This would involve checking vehicles within a certain radius
    // and determining if they're emergency vehicles with active lights/sirens
    return false;
}

void Intersection::updateVehicleQueue(float deltaTime) {
    // Remove vehicles that are no longer at the intersection
    vehicleQueue.erase(
        std::remove_if(vehicleQueue.begin(), vehicleQueue.end(),
            [this](const Vehicule* vehicle) {
                if (!vehicle) return true;
                
                Vector3 vehiclePos = vehicle->getPosition();
                Vector3 intersectionPos = this->getPosition();
                float distance = Vector3Distance(vehiclePos, intersectionPos);
                
                // Remove if vehicle is far from intersection
                return distance > (this->getRadius() + 20.0f);
            }),
        vehicleQueue.end()
    );
}

float Intersection::getRedDuration() const {
    // Base duration with some randomization
    return 25.0f + (rand() % 10); // 25-35 seconds
}

float Intersection::getYellowDuration() const {
    return 3.0f; // Standard yellow light duration
}

float Intersection::getGreenDuration() const {
    // Base duration with some randomization
    return 20.0f + (rand() % 10); // 20-30 seconds
}