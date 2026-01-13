// test_6_emergency_vehicles.cpp
#include <iostream>
#include <cassert>
#include <memory>
#include <vector>

// Include emergency vehicle system
#include "Vehicules/EmergencyVehicle.h"
#include "Vehicules/EmergencyVehicleFactory.h"
#include "EmergencyManager.h"
#include "TrafficLightState.h"
#include "RoadNetwork.h"
#include "Vehicules/TrafficManager.h"

// Test helper class
class TestEmergencyObserver : public EmergencyObserver {
private:
    int dispatchCount = 0;
    int completeCount = 0;
    int approachingCount = 0;
    
public:
    void onEmergencyDispatch(EmergencyVehicle* vehicle, Vector3 destination) override {
        dispatchCount++;
        std::cout << "Observer: Emergency dispatched to (" << destination.x << ", " << destination.z << ")" << std::endl;
    }
    
    void onEmergencyComplete(EmergencyVehicle* vehicle) override {
        completeCount++;
        std::cout << "Observer: Emergency completed" << std::endl;
    }
    
    void onEmergencyVehicleApproaching(EmergencyVehicle* vehicle, Intersection* intersection) override {
        approachingCount++;
        std::cout << "Observer: Emergency vehicle approaching intersection" << std::endl;
    }
    
    int getDispatchCount() const { return dispatchCount; }
    int getCompleteCount() const { return completeCount; }
    int getApproachingCount() const { return approachingCount; }
};

// ==================== TEST FUNCTIONS ====================

void testEmergencyVehicleCreation() {
    std::cout << "\n=== Testing Emergency Vehicle Creation ===" << std::endl;
    
    Vector3 testPos = {100, 0, 100};
    
    // Test Ambulance creation
    auto ambulance = EmergencyVehicleFactory::createAmbulance(testPos, 1001);
    assert(ambulance != nullptr);
    assert(ambulance->getEmergencyType() == EmergencyType::AMBULANCE);
    assert(ambulance->getPriority() == EmergencyPriority::CRITICAL);
    assert(ambulance->getMissionState() == MissionState::IDLE);
    std::cout << "✓ Ambulance created successfully" << std::endl;
    
    // Test Fire Truck creation
    auto fireTruck = EmergencyVehicleFactory::createFireTruck(testPos, 1002);
    assert(fireTruck != nullptr);
    assert(fireTruck->getEmergencyType() == EmergencyType::FIRE_TRUCK);
    assert(fireTruck->getPriority() == EmergencyPriority::HIGH);
    std::cout << "✓ Fire Truck created successfully" << std::endl;
    
    // Test Police Car creation
    auto policeCar = EmergencyVehicleFactory::createPoliceCar(testPos, 1003);
    assert(policeCar != nullptr);
    assert(policeCar->getEmergencyType() == EmergencyType::POLICE_CAR);
    assert(policeCar->getPriority() == EmergencyPriority::MEDIUM);
    std::cout << "✓ Police Car created successfully" << std::endl;
    
    std::cout << "Emergency vehicle creation tests passed!" << std::endl;
}

void testEmergencyVehicleBehavior() {
    std::cout << "\n=== Testing Emergency Vehicle Behavior ===" << std::endl;
    
    Vector3 testPos = {0, 0, 0};
    auto ambulance = EmergencyVehicleFactory::createAmbulance(testPos, 2001);
    
    // Test initial state
    assert(!ambulance->isLightsActive());
    assert(!ambulance->isSirenActive());
    assert(!ambulance->canIgnoreTrafficLights());
    assert(!ambulance->hasRightOfWay());
    std::cout << "✓ Initial state correct" << std::endl;
    
    // Test emergency activation
    ambulance->activateEmergencyMode();
    assert(ambulance->isLightsActive());
    assert(ambulance->isSirenActive());
    assert(ambulance->canIgnoreTrafficLights());
    assert(ambulance->hasRightOfWay());
    std::cout << "✓ Emergency mode activation works" << std::endl;
    
    // Test mission start
    Vector3 destination = {200, 0, 200};
    ambulance->startMission(destination);
    assert(ambulance->getMissionState() == MissionState::RESPONDING);
    assert(Vector3Distance(ambulance->getEmergencyDestination(), destination) < 0.1f);
    std::cout << "✓ Mission start works" << std::endl;
    
    // Test emergency deactivation
    ambulance->deactivateEmergencyMode();
    assert(!ambulance->isLightsActive());
    assert(!ambulance->isSirenActive());
    assert(!ambulance->canIgnoreTrafficLights());
    assert(!ambulance->hasRightOfWay());
    std::cout << "✓ Emergency mode deactivation works" << std::endl;
    
    std::cout << "Emergency vehicle behavior tests passed!" << std::endl;
}

void testTrafficLightStates() {
    std::cout << "\n=== Testing Traffic Light States ===" << std::endl;
    
    // Create test intersection
    Vector3 nodePos = {0, 0, 0};
    auto node = std::make_unique<Node>(nodePos, TRAFFIC_LIGHT, 25.0f);
    Intersection intersection(node.get());
    
    // Test Red State
    auto redState = TrafficLightStateFactory::createRedState(5.0f);
    assert(redState != nullptr);
    assert(redState->getLightColor().r > redState->getLightColor().g);
    assert(!redState->canEnter(&intersection));
    assert(redState->canPreempt());
    std::cout << "✓ Red light state works" << std::endl;
    
    // Test Green State
    auto greenState = TrafficLightStateFactory::createGreenState(10.0f);
    assert(greenState != nullptr);
    assert(greenState->getLightColor().g > greenState->getLightColor().r);
    assert(greenState->canEnter(&intersection));
    assert(!greenState->canPreempt());
    std::cout << "✓ Green light state works" << std::endl;
    
    // Test Yellow State
    auto yellowState = TrafficLightStateFactory::createYellowState(3.0f);
    assert(yellowState != nullptr);
    assert(yellowState->getLightColor().r > 100 && yellowState->getLightColor().g > 100);
    assert(yellowState->canPreempt());
    std::cout << "✓ Yellow light state works" << std::endl;
    
    // Test Emergency Preemption State
    Vector3 emergencyPos = {50, 0, 50};
    auto emergencyVehicle = EmergencyVehicleFactory::createAmbulance(emergencyPos, 3001);
    emergencyVehicle->activateEmergencyMode();
    
    auto emergencyState = TrafficLightStateFactory::createEmergencyState(
        emergencyVehicle.get(), redState);
    assert(emergencyState != nullptr);
    assert(!emergencyState->canPreempt());
    std::cout << "✓ Emergency preemption state works" << std::endl;
    
    // Cleanup
    delete redState;
    delete greenState;
    delete yellowState;
    delete emergencyState;
    
    std::cout << "Traffic light state tests passed!" << std::endl;
}

void testEmergencyManager() {
    std::cout << "\n=== Testing Emergency Manager ===" << std::endl;
    
    // Create test network and traffic manager
    RoadNetwork network;
    TrafficManager trafficMgr;
    
    // Add some test nodes
    auto node1 = network.AddNode({0, 0, 0}, TRAFFIC_LIGHT, 25.0f);
    auto node2 = network.AddNode({200, 0, 0}, SIMPLE_INTERSECTION, 20.0f);
    network.AddRoadSegment(node1, node2, 4, false);
    
    // Create emergency manager
    EmergencyManager emergencyMgr(&network, &trafficMgr);
    
    // Test observer pattern
    TestEmergencyObserver observer;
    emergencyMgr.addObserver(&observer);
    
    // Test emergency dispatch
    Vector3 emergencyLocation = {150, 0, 0};
    int missionId = emergencyMgr.dispatchEmergency(
        EmergencyType::AMBULANCE, 
        emergencyLocation, 
        EmergencyPriority::CRITICAL,
        "Test Emergency"
    );
    
    assert(missionId > 0);
    assert(observer.getDispatchCount() == 1);
    std::cout << "✓ Emergency dispatch works" << std::endl;
    
    // Test mission tracking
    const auto& activeMissions = emergencyMgr.getActiveMissions();
    assert(activeMissions.size() == 1);
    assert(activeMissions[0].missionId == missionId);
    assert(activeMissions[0].isActive);
    std::cout << "✓ Mission tracking works" << std::endl;
    
    // Test emergency vehicle creation
    const auto& emergencyVehicles = emergencyMgr.getEmergencyVehicles();
    assert(emergencyVehicles.size() == 1);
    assert(emergencyVehicles[0]->getEmergencyType() == EmergencyType::AMBULANCE);
    std::cout << "✓ Emergency vehicle creation works" << std::endl;
    
    // Test statistics
    const auto& stats = emergencyMgr.getStatistics();
    assert(stats.totalMissions == 1);
    assert(stats.activeEmergencyVehicles == 1);
    std::cout << "✓ Statistics tracking works" << std::endl;
    
    std::cout << "Emergency manager tests passed!" << std::endl;
}

void testPrioritySystem() {
    std::cout << "\n=== Testing Priority System ===" << std::endl;
    
    Vector3 pos1 = {0, 0, 0};
    Vector3 pos2 = {100, 0, 0};
    
    // Create vehicles with different priorities
    auto ambulance = EmergencyVehicleFactory::createAmbulance(pos1, 4001);
    auto policeCar = EmergencyVehicleFactory::createPoliceCar(pos2, 4002, EmergencyPriority::MEDIUM);
    
    ambulance->activateEmergencyMode();
    policeCar->activateEmergencyMode();
    
    // Test priority comparison
    assert(ambulance->getPriority() == EmergencyPriority::CRITICAL);
    assert(policeCar->getPriority() == EmergencyPriority::MEDIUM);
    
    // Police car should yield to ambulance (higher priority)
    assert(policeCar->shouldYieldToHigherPriority(ambulance.get()));
    assert(!ambulance->shouldYieldToHigherPriority(policeCar.get()));
    
    std::cout << "✓ Priority system works correctly" << std::endl;
    
    std::cout << "Priority system tests passed!" << std::endl;
}

void testEmergencyScenarios() {
    std::cout << "\n=== Testing Emergency Scenarios ===" << std::endl;
    
    RoadNetwork network;
    TrafficManager trafficMgr;
    EmergencyManager emergencyMgr(&network, &trafficMgr);
    
    // Add test nodes for hospital scenario
    auto hospital = network.AddNode({-200, 0, -200}, SIMPLE_INTERSECTION, 20.0f);
    auto accident = network.AddNode({500, 0, -200}, SIMPLE_INTERSECTION, 20.0f);
    network.AddRoadSegment(hospital, accident, 4, false);
    
    // Test hospital scenario
    emergencyMgr.createHospitalScenario();
    
    const auto& missions = emergencyMgr.getActiveMissions();
    assert(!missions.empty());
    
    bool foundHospitalMission = false;
    for (const auto& mission : missions) {
        if (mission.description.find("SCENARIO") != std::string::npos) {
            foundHospitalMission = true;
            assert(mission.vehicleType == EmergencyType::AMBULANCE);
            assert(mission.priority == EmergencyPriority::CRITICAL);
            break;
        }
    }
    assert(foundHospitalMission);
    
    std::cout << "✓ Hospital scenario works" << std::endl;
    
    std::cout << "Emergency scenario tests passed!" << std::endl;
}

// ==================== MAIN TEST RUNNER ====================

int main() {
    std::cout << "Starting Emergency Vehicle System Tests..." << std::endl;
    
    try {
        testEmergencyVehicleCreation();
        testEmergencyVehicleBehavior();
        testTrafficLightStates();
        testEmergencyManager();
        testPrioritySystem();
        testEmergencyScenarios();
        
        std::cout << "\n🎉 ALL EMERGENCY VEHICLE TESTS PASSED! 🎉" << std::endl;
        std::cout << "\nEmergency & Priority Management module is ready for integration!" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "\n❌ TEST FAILED: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "\n❌ UNKNOWN TEST FAILURE" << std::endl;
        return 1;
    }
    
    return 0;
}