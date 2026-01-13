#pragma once

#include "Vehicules/EmergencyVehicle.h"
#include "RoadNetwork.h"
#include "raylib.h"
#include <vector>
#include <memory>
#include <string>
#include <functional>

// Forward declarations
class TrafficManager;
class Intersection;

/**
 * @brief Observer interface for emergency events
 */
class EmergencyObserver {
public:
    virtual ~EmergencyObserver() = default;
    virtual void onEmergencyDispatch(EmergencyVehicle* vehicle, Vector3 destination) = 0;
    virtual void onEmergencyComplete(EmergencyVehicle* vehicle) = 0;
    virtual void onEmergencyVehicleApproaching(EmergencyVehicle* vehicle, Intersection* intersection) = 0;
};

/**
 * @brief Emergency mission data
 */
struct EmergencyMission {
    int missionId;
    EmergencyType vehicleType;
    EmergencyPriority priority;
    Vector3 origin;
    Vector3 destination;
    std::string description;
    float timeCreated;
    float timeDispatched;
    float timeCompleted;
    bool isActive;
    bool isCompleted;
    
    EmergencyMission() : missionId(0), vehicleType(EmergencyType::AMBULANCE), 
                        priority(EmergencyPriority::MEDIUM), origin({0,0,0}), 
                        destination({0,0,0}), timeCreated(0), timeDispatched(0), 
                        timeCompleted(0), isActive(false), isCompleted(false) {}
};

/**
 * @brief Emergency dispatch configuration
 */
struct EmergencyConfig {
    struct VehicleStation {
        EmergencyType type;
        Vector3 location;
        int availableVehicles;
        float responseRadius;
    };
    
    std::vector<VehicleStation> stations;
    float emergencySpawnRate; // Emergencies per minute
    bool autoDispatch;
    float maxResponseTime;
};

/**
 * @brief Central Emergency Management System
 * 
 * Features:
 * - Emergency mission dispatch and tracking
 * - Observer pattern for emergency events
 * - Automatic emergency generation
 * - Route optimization for emergency vehicles
 * - Traffic light preemption coordination
 * - Performance metrics and statistics
 */
class EmergencyManager {
private:
    // Core systems
    RoadNetwork* roadNetwork;
    TrafficManager* trafficManager;
    
    // Emergency vehicles and missions
    std::vector<std::unique_ptr<EmergencyVehicle>> emergencyVehicles;
    std::vector<EmergencyMission> activeMissions;
    std::vector<EmergencyMission> completedMissions;
    
    // Observer pattern
    std::vector<EmergencyObserver*> observers;
    
    // Configuration
    EmergencyConfig config;
    
    // State tracking
    int nextMissionId;
    int nextVehicleId;
    float lastEmergencyTime;
    float emergencyTimer;
    
    // Statistics
    struct Statistics {
        int totalMissions;
        int completedMissions;
        float averageResponseTime;
        float averageCompletionTime;
        int activeEmergencyVehicles;
    } stats;

public:
    EmergencyManager(RoadNetwork* network, TrafficManager* trafficMgr);
    ~EmergencyManager();
    
    // Core functionality
    void update(float deltaTime);
    void draw();
    
    // Mission management
    int dispatchEmergency(EmergencyType type, Vector3 destination, 
                         EmergencyPriority priority = EmergencyPriority::MEDIUM,
                         const std::string& description = "");
    void completeMission(int missionId);
    void cancelMission(int missionId);
    
    // Vehicle management
    void addEmergencyVehicle(std::unique_ptr<EmergencyVehicle> vehicle);
    void removeEmergencyVehicle(int vehicleId);
    EmergencyVehicle* findNearestAvailableVehicle(EmergencyType type, Vector3 location);
    
    // Observer pattern
    void addObserver(EmergencyObserver* observer);
    void removeObserver(EmergencyObserver* observer);
    void notifyEmergencyDispatch(EmergencyVehicle* vehicle, Vector3 destination);
    void notifyEmergencyComplete(EmergencyVehicle* vehicle);
    void notifyVehicleApproaching(EmergencyVehicle* vehicle, Intersection* intersection);
    
    // Configuration
    void loadConfiguration(const std::string& configFile);
    void saveConfiguration(const std::string& configFile);
    void setEmergencyConfig(const EmergencyConfig& newConfig);
    const EmergencyConfig& getEmergencyConfig() const { return config; }
    
    // Automatic emergency generation
    void enableAutoEmergencies(bool enable);
    void setEmergencySpawnRate(float rate); // emergencies per minute
    void generateRandomEmergency();
    
    // Route optimization
    std::vector<Vector3> calculateEmergencyRoute(Vector3 start, Vector3 end, 
                                               EmergencyPriority priority);
    void optimizeAllEmergencyRoutes();
    
    // Traffic coordination
    void preemptTrafficLights(EmergencyVehicle* vehicle);
    void releaseTrafficLights(EmergencyVehicle* vehicle);
    void coordinateEmergencyVehicles();
    
    // Getters
    const std::vector<std::unique_ptr<EmergencyVehicle>>& getEmergencyVehicles() const { 
        return emergencyVehicles; 
    }
    const std::vector<EmergencyMission>& getActiveMissions() const { return activeMissions; }
    const std::vector<EmergencyMission>& getCompletedMissions() const { return completedMissions; }
    const Statistics& getStatistics() const { return stats; }
    
    // Manual emergency triggers (for demo/testing)
    void triggerAmbulanceCall(Vector3 location);
    void triggerFireCall(Vector3 location);
    void triggerPoliceCall(Vector3 location);
    
    // Scenario management
    void startEmergencyScenario(const std::string& scenarioName);
    void createHospitalScenario(); // Ambulance to hospital demo
    void createFireScenario();     // Fire truck to building demo
    void createPoliceScenario();   // Police pursuit demo

private:
    // Internal methods
    void updateMissions(float deltaTime);
    void updateVehicles(float deltaTime);
    void updateStatistics();
    void checkVehicleProximityToIntersections();
    
    // Mission helpers
    EmergencyMission* findMission(int missionId);
    EmergencyVehicle* findVehicle(int vehicleId);
    Vector3 findNearestHospital(Vector3 location);
    Vector3 findNearestFireStation(Vector3 location);
    Vector3 findNearestPoliceStation(Vector3 location);
    
    // Auto-generation helpers
    Vector3 generateRandomEmergencyLocation();
    EmergencyType selectRandomEmergencyType();
    EmergencyPriority selectRandomPriority(EmergencyType type);
    
    // Configuration helpers
    void initializeDefaultConfig();
    void createDefaultStations();
};