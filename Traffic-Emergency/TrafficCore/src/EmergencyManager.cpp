#include "EmergencyManager.h"
#include "Vehicules/TrafficManager.h"
#include "Vehicules/EmergencyVehicleFactory.h"
#include "Intersection.h"
#include "raymath.h"
#include <algorithm>
#include <iostream>
#include <random>
#include <fstream>

EmergencyManager::EmergencyManager(RoadNetwork* network, TrafficManager* trafficMgr)
    : roadNetwork(network)
    , trafficManager(trafficMgr)
    , nextMissionId(1)
    , nextVehicleId(1000) // Start emergency vehicle IDs at 1000
    , lastEmergencyTime(0.0f)
    , emergencyTimer(0.0f)
{
    // Initialize default configuration
    initializeDefaultConfig();
    
    // Create default emergency stations
    createDefaultStations();
    
    // Initialize statistics
    stats = {};
    
    std::cout << "EmergencyManager initialized with " << config.stations.size() << " stations" << std::endl;
}

EmergencyManager::~EmergencyManager() {
    // Cleanup is handled by smart pointers
}

void EmergencyManager::update(float deltaTime) {
    emergencyTimer += deltaTime;
    
    // Update missions
    updateMissions(deltaTime);
    
    // Update emergency vehicles
    updateVehicles(deltaTime);
    
    // Check for vehicle proximity to intersections
    checkVehicleProximityToIntersections();
    
    // Coordinate emergency vehicles
    coordinateEmergencyVehicles();
    
    // Generate automatic emergencies if enabled
    if (config.autoDispatch) {
        float timeSinceLastEmergency = emergencyTimer - lastEmergencyTime;
        float emergencyInterval = 60.0f / config.emergencySpawnRate; // Convert rate to interval
        
        if (timeSinceLastEmergency >= emergencyInterval) {
            generateRandomEmergency();
            lastEmergencyTime = emergencyTimer;
        }
    }
    
    // Update statistics
    updateStatistics();
}

void EmergencyManager::draw() {
    // Draw emergency vehicles (they handle their own rendering)
    for (const auto& vehicle : emergencyVehicles) {
        if (vehicle) {
            vehicle->draw();
        }
    }
    
    // Draw mission information on screen
    int yOffset = 600;
    DrawText("=== EMERGENCY MISSIONS ===", 10, yOffset, 16, YELLOW);
    yOffset += 25;
    
    for (const auto& mission : activeMissions) {
        if (mission.isActive) {
            std::string missionText = "Mission " + std::to_string(mission.missionId) + 
                                    ": " + mission.description;
            DrawText(missionText.c_str(), 10, yOffset, 14, WHITE);
            yOffset += 20;
        }
    }
    
    // Draw statistics
    yOffset += 10;
    DrawText("=== EMERGENCY STATS ===", 10, yOffset, 16, YELLOW);
    yOffset += 25;
    
    DrawText(("Active Missions: " + std::to_string(stats.totalMissions - stats.completedMissions)).c_str(), 
             10, yOffset, 14, GREEN);
    yOffset += 20;
    
    DrawText(("Completed Missions: " + std::to_string(stats.completedMissions)).c_str(), 
             10, yOffset, 14, GREEN);
    yOffset += 20;
    
    DrawText(("Emergency Vehicles: " + std::to_string(stats.activeEmergencyVehicles)).c_str(), 
             10, yOffset, 14, GREEN);
}

int EmergencyManager::dispatchEmergency(EmergencyType type, Vector3 destination, 
                                       EmergencyPriority priority, const std::string& description) {
    // Find nearest available vehicle
    EmergencyVehicle* vehicle = findNearestAvailableVehicle(type, destination);
    
    if (!vehicle) {
        // Create new emergency vehicle if none available
        Vector3 stationLocation = {0, 0, 0}; // Default location
        
        // Find appropriate station
        for (const auto& station : config.stations) {
            if (station.type == type) {
                stationLocation = station.location;
                break;
            }
        }
        
        // Create vehicle using factory
        std::unique_ptr<EmergencyVehicle> newVehicle;
        switch (type) {
            case EmergencyType::AMBULANCE:
                newVehicle = EmergencyVehicleFactory::createAmbulance(stationLocation, nextVehicleId++);
                break;
            case EmergencyType::FIRE_TRUCK:
                newVehicle = EmergencyVehicleFactory::createFireTruck(stationLocation, nextVehicleId++);
                break;
            case EmergencyType::POLICE_CAR:
                newVehicle = EmergencyVehicleFactory::createPoliceCar(stationLocation, nextVehicleId++, priority);
                break;
            default:
                newVehicle = EmergencyVehicleFactory::createAmbulance(stationLocation, nextVehicleId++);
                break;
        }
        
        vehicle = newVehicle.get();
        addEmergencyVehicle(std::move(newVehicle));
    }
    
    // Create mission
    EmergencyMission mission;
    mission.missionId = nextMissionId++;
    mission.vehicleType = type;
    mission.priority = priority;
    mission.origin = vehicle->getPosition();
    mission.destination = destination;
    mission.description = description.empty() ? "Emergency Response" : description;
    mission.timeCreated = emergencyTimer;
    mission.timeDispatched = emergencyTimer;
    mission.isActive = true;
    mission.isCompleted = false;
    
    activeMissions.push_back(mission);
    
    // Dispatch vehicle
    vehicle->startMission(destination);
    
    // Calculate emergency route
    std::vector<Vector3> route = calculateEmergencyRoute(vehicle->getPosition(), destination, priority);
    if (!route.empty()) {
        vehicle->setItinerary(route);
    }
    
    // Notify observers
    notifyEmergencyDispatch(vehicle, destination);
    
    std::cout << "Emergency dispatched: Mission " << mission.missionId << 
                 " (" << mission.description << ")" << std::endl;
    
    return mission.missionId;
}

void EmergencyManager::completeMission(int missionId) {
    auto* mission = findMission(missionId);
    if (!mission || !mission->isActive) return;
    
    mission->isCompleted = true;
    mission->isActive = false;
    mission->timeCompleted = emergencyTimer;
    
    // Move to completed missions
    completedMissions.push_back(*mission);
    
    // Remove from active missions
    activeMissions.erase(
        std::remove_if(activeMissions.begin(), activeMissions.end(),
            [missionId](const EmergencyMission& m) { return m.missionId == missionId; }),
        activeMissions.end()
    );
    
    std::cout << "Mission " << missionId << " completed" << std::endl;
}

void EmergencyManager::addEmergencyVehicle(std::unique_ptr<EmergencyVehicle> vehicle) {
    if (!vehicle) return;
    
    // Add to traffic manager as well
    if (trafficManager) {
        // Create a copy for traffic manager (it expects Vehicule*)
        // Note: This is a design consideration - emergency vehicles need to be in both systems
        trafficManager->addVehicle(std::unique_ptr<Vehicule>(
            static_cast<Vehicule*>(vehicle.get())
        ));
    }
    
    emergencyVehicles.push_back(std::move(vehicle));
}

EmergencyVehicle* EmergencyManager::findNearestAvailableVehicle(EmergencyType type, Vector3 location) {
    EmergencyVehicle* nearest = nullptr;
    float minDistance = std::numeric_limits<float>::max();
    
    for (const auto& vehicle : emergencyVehicles) {
        if (!vehicle || vehicle->getEmergencyType() != type) continue;
        if (vehicle->getMissionState() != MissionState::IDLE) continue;
        
        float distance = Vector3Distance(vehicle->getPosition(), location);
        if (distance < minDistance) {
            minDistance = distance;
            nearest = vehicle.get();
        }
    }
    
    return nearest;
}

void EmergencyManager::addObserver(EmergencyObserver* observer) {
    if (!observer) return;
    
    auto it = std::find(observers.begin(), observers.end(), observer);
    if (it == observers.end()) {
        observers.push_back(observer);
    }
}

void EmergencyManager::removeObserver(EmergencyObserver* observer) {
    auto it = std::find(observers.begin(), observers.end(), observer);
    if (it != observers.end()) {
        observers.erase(it);
    }
}

void EmergencyManager::notifyEmergencyDispatch(EmergencyVehicle* vehicle, Vector3 destination) {
    for (auto* observer : observers) {
        observer->onEmergencyDispatch(vehicle, destination);
    }
}

void EmergencyManager::notifyEmergencyComplete(EmergencyVehicle* vehicle) {
    for (auto* observer : observers) {
        observer->onEmergencyComplete(vehicle);
    }
}

void EmergencyManager::notifyVehicleApproaching(EmergencyVehicle* vehicle, Intersection* intersection) {
    for (auto* observer : observers) {
        observer->onEmergencyVehicleApproaching(vehicle, intersection);
    }
}

void EmergencyManager::generateRandomEmergency() {
    EmergencyType type = selectRandomEmergencyType();
    EmergencyPriority priority = selectRandomPriority(type);
    Vector3 location = generateRandomEmergencyLocation();
    
    std::string description;
    switch (type) {
        case EmergencyType::AMBULANCE:
            description = "Medical Emergency";
            break;
        case EmergencyType::FIRE_TRUCK:
            description = "Fire Emergency";
            break;
        case EmergencyType::POLICE_CAR:
            description = "Police Response";
            break;
        default:
            description = "Emergency Response";
            break;
    }
    
    dispatchEmergency(type, location, priority, description);
}

std::vector<Vector3> EmergencyManager::calculateEmergencyRoute(Vector3 start, Vector3 end, 
                                                             EmergencyPriority priority) {
    if (!roadNetwork) return {};
    
    // Find nearest nodes to start and end positions
    Node* startNode = nullptr;
    Node* endNode = nullptr;
    float minStartDist = std::numeric_limits<float>::max();
    float minEndDist = std::numeric_limits<float>::max();
    
    for (const auto& nodePtr : roadNetwork->GetNodes()) {
        float startDist = Vector3Distance(start, nodePtr->GetPosition());
        float endDist = Vector3Distance(end, nodePtr->GetPosition());
        
        if (startDist < minStartDist) {
            minStartDist = startDist;
            startNode = nodePtr.get();
        }
        
        if (endDist < minEndDist) {
            minEndDist = endDist;
            endNode = nodePtr.get();
        }
    }
    
    if (!startNode || !endNode) return {};
    
    // Use A* pathfinding (emergency vehicles get priority routing)
    auto nodePath = roadNetwork->FindPath(startNode, endNode);
    
    // Convert node path to detailed waypoints
    std::vector<Vector3> waypoints;
    if (nodePath.size() >= 2) {
        // TODO: Implement detailed waypoint generation
        // For now, just use node positions
        for (const auto* node : nodePath) {
            waypoints.push_back(node->GetPosition());
        }
    }
    
    return waypoints;
}

void EmergencyManager::triggerAmbulanceCall(Vector3 location) {
    Vector3 hospital = findNearestHospital(location);
    dispatchEmergency(EmergencyType::AMBULANCE, hospital, EmergencyPriority::CRITICAL, 
                     "Medical Emergency - Transport to Hospital");
}

void EmergencyManager::triggerFireCall(Vector3 location) {
    dispatchEmergency(EmergencyType::FIRE_TRUCK, location, EmergencyPriority::HIGH, 
                     "Fire Emergency - Building Fire");
}

void EmergencyManager::triggerPoliceCall(Vector3 location) {
    dispatchEmergency(EmergencyType::POLICE_CAR, location, EmergencyPriority::MEDIUM, 
                     "Police Response - Incident Report");
}

void EmergencyManager::createHospitalScenario() {
    // Create ambulance scenario: pickup patient and transport to hospital
    Vector3 accidentLocation = {500, 0, -200}; // Accident scene
    Vector3 hospitalLocation = {-200, 0, -200}; // Hospital
    
    // Dispatch ambulance to accident
    int missionId = dispatchEmergency(EmergencyType::AMBULANCE, accidentLocation, 
                                    EmergencyPriority::CRITICAL, 
                                    "SCENARIO: Traffic Accident - Patient Transport");
    
    std::cout << "Hospital scenario started - Mission " << missionId << std::endl;
}

// ==================== PRIVATE METHODS ====================

void EmergencyManager::updateMissions(float deltaTime) {
    for (auto& mission : activeMissions) {
        if (!mission.isActive) continue;
        
        // Check if mission should be completed
        // TODO: Implement proper mission completion detection
        // For now, complete missions after a certain time
        float missionDuration = emergencyTimer - mission.timeDispatched;
        if (missionDuration > 60.0f) { // 60 seconds
            completeMission(mission.missionId);
        }
    }
}

void EmergencyManager::updateVehicles(float deltaTime) {
    for (const auto& vehicle : emergencyVehicles) {
        if (!vehicle) continue;
        
        // Emergency vehicles update themselves
        vehicle->update(deltaTime);
        
        // Check if vehicle completed its mission
        if (vehicle->getMissionState() == MissionState::IDLE) {
            // Find and complete associated mission
            for (auto& mission : activeMissions) {
                if (mission.isActive && mission.vehicleType == vehicle->getEmergencyType()) {
                    // TODO: Better mission-vehicle association
                    completeMission(mission.missionId);
                    notifyEmergencyComplete(vehicle.get());
                    break;
                }
            }
        }
    }
}

void EmergencyManager::updateStatistics() {
    stats.totalMissions = activeMissions.size() + completedMissions.size();
    stats.completedMissions = completedMissions.size();
    stats.activeEmergencyVehicles = emergencyVehicles.size();
    
    // Calculate average response time
    if (!completedMissions.empty()) {
        float totalResponseTime = 0.0f;
        for (const auto& mission : completedMissions) {
            totalResponseTime += (mission.timeCompleted - mission.timeCreated);
        }
        stats.averageResponseTime = totalResponseTime / completedMissions.size();
    }
}

void EmergencyManager::checkVehicleProximityToIntersections() {
    if (!roadNetwork) return;
    
    for (const auto& vehicle : emergencyVehicles) {
        if (!vehicle || !vehicle->hasRightOfWay()) continue;
        
        Vector3 vehiclePos = vehicle->getPosition();
        
        // Check proximity to intersections
        for (const auto& intersection : roadNetwork->GetIntersections()) {
            if (!intersection) continue;
            
            Vector3 intersectionPos = intersection->getPosition();
            float distance = Vector3Distance(vehiclePos, intersectionPos);
            
            // If vehicle is approaching intersection (within influence radius)
            if (distance <= vehicle->getInfluenceRadius()) {
                intersection->requestEmergencyPreemption(vehicle.get());
                notifyVehicleApproaching(vehicle.get(), intersection.get());
            }
        }
    }
}

void EmergencyManager::coordinateEmergencyVehicles() {
    // TODO: Implement coordination between multiple emergency vehicles
    // - Avoid conflicts at intersections
    // - Coordinate convoy movements
    // - Priority resolution between different emergency types
}

EmergencyMission* EmergencyManager::findMission(int missionId) {
    auto it = std::find_if(activeMissions.begin(), activeMissions.end(),
        [missionId](const EmergencyMission& m) { return m.missionId == missionId; });
    
    return (it != activeMissions.end()) ? &(*it) : nullptr;
}

EmergencyVehicle* EmergencyManager::findVehicle(int vehicleId) {
    auto it = std::find_if(emergencyVehicles.begin(), emergencyVehicles.end(),
        [vehicleId](const std::unique_ptr<EmergencyVehicle>& v) { 
            return v && v->getId() == vehicleId; 
        });
    
    return (it != emergencyVehicles.end()) ? it->get() : nullptr;
}

Vector3 EmergencyManager::findNearestHospital(Vector3 location) {
    // TODO: Implement proper hospital location system
    // For now, return a fixed hospital location
    return {-200, 0, -200};
}

Vector3 EmergencyManager::generateRandomEmergencyLocation() {
    // Generate random location within road network bounds
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> xDist(-500, 500);
    std::uniform_real_distribution<float> zDist(-500, 500);
    
    return {xDist(gen), 0, zDist(gen)};
}

EmergencyType EmergencyManager::selectRandomEmergencyType() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(0, 2);
    
    switch (dist(gen)) {
        case 0: return EmergencyType::AMBULANCE;
        case 1: return EmergencyType::FIRE_TRUCK;
        case 2: return EmergencyType::POLICE_CAR;
        default: return EmergencyType::AMBULANCE;
    }
}

EmergencyPriority EmergencyManager::selectRandomPriority(EmergencyType type) {
    switch (type) {
        case EmergencyType::AMBULANCE:
            return EmergencyPriority::CRITICAL;
        case EmergencyType::FIRE_TRUCK:
            return EmergencyPriority::HIGH;
        case EmergencyType::POLICE_CAR:
            return EmergencyPriority::MEDIUM;
        default:
            return EmergencyPriority::MEDIUM;
    }
}

void EmergencyManager::initializeDefaultConfig() {
    config.emergencySpawnRate = 0.5f; // 0.5 emergencies per minute
    config.autoDispatch = false; // Disabled by default
    config.maxResponseTime = 300.0f; // 5 minutes max response time
}

void EmergencyManager::createDefaultStations() {
    // Create default emergency stations
    EmergencyConfig::VehicleStation hospital;
    hospital.type = EmergencyType::AMBULANCE;
    hospital.location = {-200, 0, -200};
    hospital.availableVehicles = 3;
    hospital.responseRadius = 500.0f;
    config.stations.push_back(hospital);
    
    EmergencyConfig::VehicleStation fireStation;
    fireStation.type = EmergencyType::FIRE_TRUCK;
    fireStation.location = {200, 0, 200};
    fireStation.availableVehicles = 2;
    fireStation.responseRadius = 600.0f;
    config.stations.push_back(fireStation);
    
    EmergencyConfig::VehicleStation policeStation;
    policeStation.type = EmergencyType::POLICE_CAR;
    policeStation.location = {0, 0, -300};
    policeStation.availableVehicles = 4;
    policeStation.responseRadius = 400.0f;
    config.stations.push_back(policeStation);
}