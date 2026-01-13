#ifndef INTERSECTION_H
#define INTERSECTION_H

#include "Node.h"
#include "geometry/RoundaboutGeometry.h"
#include <memory>
#include <vector>

// Forward declarations
class Vehicule;
class EmergencyVehicle;
class TrafficLightState;

/**
 * @brief Enhanced Intersection with traffic light management and emergency vehicle priority
 * 
 * Features:
 * - Traffic light state machine (Red/Yellow/Green/Emergency)
 * - Emergency vehicle preemption
 * - Vehicle queue management
 * - Collision detection and prevention
 */
class Intersection {
public:
    Intersection(Node* node);
    ~Intersection();
    
    // Core functionality
    void Draw() const;
    bool CanEnter(Vehicule* vehicle) const;
    void Update(float deltaTime);
    
    // Traffic light management
    void changeState(TrafficLightState* newState);
    TrafficLightState* getCurrentState() const { return currentState; }
    bool hasTrafficLight() const;
    
    // Emergency vehicle interaction
    void requestEmergencyPreemption(EmergencyVehicle* vehicle);
    void releaseEmergencyPreemption(EmergencyVehicle* vehicle);
    bool isPreemptedBy(EmergencyVehicle* vehicle) const;
    
    // Vehicle management
    void addVehicleToQueue(Vehicule* vehicle);
    void removeVehicleFromQueue(Vehicule* vehicle);
    const std::vector<Vehicule*>& getVehicleQueue() const { return vehicleQueue; }
    
    // Getters
    Node* getNode() const { return node; }
    Vector3 getPosition() const;
    float getRadius() const;
    NodeType getType() const;
    
    // Collision detection
    bool isOccupied() const;
    bool wouldCauseCollision(Vehicule* vehicle) const;
    
private:
    Node* node;
    std::unique_ptr<RoundaboutGeometry> roundaboutGeometry;
    
    // Traffic light system
    TrafficLightState* currentState;
    bool trafficLightEnabled;
    float stateTimer;
    
    // Emergency management
    std::vector<EmergencyVehicle*> preemptingVehicles;
    EmergencyVehicle* currentEmergencyVehicle;
    
    // Vehicle management
    std::vector<Vehicule*> vehicleQueue;
    float lastVehicleExitTime;
    float minimumGapTime;
    
    // Private methods
    void initializeTrafficLight();
    void drawTrafficLight() const;
    void drawEmergencyIndicator() const;
    bool checkEmergencyVehicleApproach();
    void updateVehicleQueue(float deltaTime);
    
    // Traffic light timing
    float getRedDuration() const;
    float getYellowDuration() const;
    float getGreenDuration() const;
};

#endif // INTERSECTION_H
