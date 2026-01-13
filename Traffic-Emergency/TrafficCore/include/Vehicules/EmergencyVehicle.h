#pragma once

#include "Vehicule.h"
#include "raylib.h"
#include <vector>
#include <memory>

// Forward declarations
class Intersection;
class RoadNetwork;

// Emergency vehicle priority levels
enum class EmergencyPriority {
    LOW = 1,      // Police patrol
    MEDIUM = 2,   // Police response
    HIGH = 3,     // Fire truck
    CRITICAL = 4  // Ambulance
};

// Emergency vehicle types
enum class EmergencyType {
    AMBULANCE,
    FIRE_TRUCK,
    POLICE_CAR,
    RESCUE_VEHICLE
};

// Emergency mission state
enum class MissionState {
    IDLE,
    RESPONDING,
    ON_SCENE,
    RETURNING
};

/**
 * @brief Emergency vehicle with priority management capabilities
 * 
 * Features:
 * - Priority-based traffic light preemption
 * - Dynamic route optimization
 * - Special traffic behavior (other vehicles yield)
 * - Emergency lights and siren visualization
 */
class EmergencyVehicle : public Vehicule {
private:
    EmergencyType emergencyType;
    EmergencyPriority priority;
    MissionState missionState;
    
    // Emergency-specific attributes
    bool lightsActive;
    bool sirenActive;
    float lightFlashTimer;
    float sirenRange;
    
    // Mission data
    Vector3 emergencyDestination;
    Vector3 baseLocation;
    std::vector<Intersection*> preemptedIntersections;
    
    // Performance characteristics
    float emergencyMaxSpeed;
    float emergencyAcceleration;
    
    // Visual effects
    Color emergencyLightColor;
    float emergencyLightIntensity;

public:
    /**
     * @brief Construct emergency vehicle
     * @param type Emergency vehicle type
     * @param priority Priority level
     * @param position Initial position
     * @param id Unique vehicle ID
     */
    EmergencyVehicle(EmergencyType type, EmergencyPriority priority, 
                    Vector3 position, int id);
    
    virtual ~EmergencyVehicle() = default;

    // Core vehicle overrides
    void update(float deltaTime) override;
    void draw() override;
    
    // Emergency-specific methods
    void activateEmergencyMode();
    void deactivateEmergencyMode();
    void startMission(Vector3 destination);
    void completeMission();
    void returnToBase();
    
    // Traffic interaction
    bool canIgnoreTrafficLights() const;
    bool hasRightOfWay() const;
    float getInfluenceRadius() const;
    void preemptTrafficLight(Intersection* intersection);
    void releaseTrafficLight(Intersection* intersection);
    
    // Getters
    EmergencyType getEmergencyType() const { return emergencyType; }
    EmergencyPriority getPriority() const { return priority; }
    MissionState getMissionState() const { return missionState; }
    bool isLightsActive() const { return lightsActive; }
    bool isSirenActive() const { return sirenActive; }
    Vector3 getEmergencyDestination() const { return emergencyDestination; }
    
    // Setters
    void setLightsActive(bool active) { lightsActive = active; }
    void setSirenActive(bool active) { sirenActive = active; }
    void setEmergencyDestination(Vector3 dest) { emergencyDestination = dest; }
    void setBaseLocation(Vector3 base) { baseLocation = base; }

private:
    void updateEmergencyEffects(float deltaTime);
    void updateMissionLogic(float deltaTime);
    void calculateEmergencyRoute();
    void influenceNearbyVehicles();
    void drawEmergencyLights();
    void drawSirenEffect();
    
    // Emergency-specific movement
    void updateEmergencyMovement(float deltaTime);
    bool shouldYieldToHigherPriority(const EmergencyVehicle* other) const;
};

/**
 * @brief Ambulance - Highest priority emergency vehicle
 */
class Ambulance : public EmergencyVehicle {
public:
    Ambulance(Vector3 position, int id);
    void update(float deltaTime) override;
    void draw() override;
    
private:
    float medicalEquipmentWeight;
    bool patientOnBoard;
};

/**
 * @brief Fire Truck - High priority with special equipment
 */
class FireTruck : public EmergencyVehicle {
public:
    FireTruck(Vector3 position, int id);
    void update(float deltaTime) override;
    void draw() override;
    
private:
    float waterTankLevel;
    bool ladderExtended;
};

/**
 * @brief Police Car - Variable priority based on situation
 */
class PoliceCar : public EmergencyVehicle {
public:
    PoliceCar(Vector3 position, int id, EmergencyPriority priority = EmergencyPriority::MEDIUM);
    void update(float deltaTime) override;
    void draw() override;
    
private:
    bool inPursuit;
    float pursuitSpeed;
};