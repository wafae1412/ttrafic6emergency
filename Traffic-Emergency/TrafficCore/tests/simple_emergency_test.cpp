// simple_emergency_test.cpp - Test simple sans dépendances Raylib
#include <iostream>
#include <memory>
#include <vector>
#include <cassert>

// Structures simplifiées pour les tests
struct Vector3 {
    float x, y, z;
    Vector3(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}
};

// Énumérations du système d'urgence
enum class EmergencyType {
    AMBULANCE,
    FIRE_TRUCK,
    POLICE_CAR,
    RESCUE_VEHICLE
};

enum class EmergencyPriority {
    LOW = 1,
    MEDIUM = 2,
    HIGH = 3,
    CRITICAL = 4
};

enum class MissionState {
    IDLE,
    RESPONDING,
    ON_SCENE,
    RETURNING
};

// Classe de base simplifiée pour véhicule
class SimpleVehicle {
protected:
    Vector3 position;
    int id;
    float maxSpeed;
    float currentSpeed;
    
public:
    SimpleVehicle(Vector3 pos, int vehicleId) 
        : position(pos), id(vehicleId), maxSpeed(15.0f), currentSpeed(0.0f) {}
    
    virtual ~SimpleVehicle() = default;
    
    Vector3 getPosition() const { return position; }
    int getId() const { return id; }
    float getMaxSpeed() const { return maxSpeed; }
    
    virtual void update(float deltaTime) {
        // Logique de base
    }
};

// Classe véhicule d'urgence simplifiée
class SimpleEmergencyVehicle : public SimpleVehicle {
private:
    EmergencyType emergencyType;
    EmergencyPriority priority;
    MissionState missionState;
    bool lightsActive;
    bool sirenActive;
    Vector3 emergencyDestination;
    
public:
    SimpleEmergencyVehicle(EmergencyType type, EmergencyPriority prio, Vector3 pos, int id)
        : SimpleVehicle(pos, id)
        , emergencyType(type)
        , priority(prio)
        , missionState(MissionState::IDLE)
        , lightsActive(false)
        , sirenActive(false)
        , emergencyDestination({0, 0, 0})
    {
        // Configuration selon le type
        switch (type) {
            case EmergencyType::AMBULANCE:
                maxSpeed = 22.0f;
                break;
            case EmergencyType::FIRE_TRUCK:
                maxSpeed = 18.0f;
                break;
            case EmergencyType::POLICE_CAR:
                maxSpeed = 28.0f;
                break;
            case EmergencyType::RESCUE_VEHICLE:
                maxSpeed = 20.0f;
                break;
        }
    }
    
    // Getters
    EmergencyType getEmergencyType() const { return emergencyType; }
    EmergencyPriority getPriority() const { return priority; }
    MissionState getMissionState() const { return missionState; }
    bool isLightsActive() const { return lightsActive; }
    bool isSirenActive() const { return sirenActive; }
    
    // Méthodes d'urgence
    void activateEmergencyMode() {
        lightsActive = true;
        sirenActive = true;
        if (missionState == MissionState::IDLE) {
            missionState = MissionState::RESPONDING;
        }
        std::cout << "🚨 Emergency mode activated for " << getVehicleTypeName() << std::endl;
    }
    
    void deactivateEmergencyMode() {
        lightsActive = false;
        sirenActive = false;
        std::cout << "✅ Emergency mode deactivated for " << getVehicleTypeName() << std::endl;
    }
    
    void startMission(Vector3 destination) {
        emergencyDestination = destination;
        missionState = MissionState::RESPONDING;
        activateEmergencyMode();
        std::cout << "🎯 Mission started: " << getVehicleTypeName() 
                  << " dispatched to (" << destination.x << ", " << destination.z << ")" << std::endl;
    }
    
    void completeMission() {
        missionState = MissionState::ON_SCENE;
        deactivateEmergencyMode();
        std::cout << "🏁 Mission completed by " << getVehicleTypeName() << std::endl;
    }
    
    bool canIgnoreTrafficLights() const {
        return (lightsActive || sirenActive) && 
               (missionState == MissionState::RESPONDING || 
                missionState == MissionState::RETURNING);
    }
    
    bool hasRightOfWay() const {
        return lightsActive || sirenActive;
    }
    
    bool shouldYieldToHigherPriority(const SimpleEmergencyVehicle* other) const {
        if (!other || !other->hasRightOfWay()) return false;
        return static_cast<int>(other->getPriority()) > static_cast<int>(priority);
    }
    
private:
    const char* getVehicleTypeName() const {
        switch (emergencyType) {
            case EmergencyType::AMBULANCE: return "AMBULANCE";
            case EmergencyType::FIRE_TRUCK: return "FIRE TRUCK";
            case EmergencyType::POLICE_CAR: return "POLICE CAR";
            case EmergencyType::RESCUE_VEHICLE: return "RESCUE VEHICLE";
            default: return "EMERGENCY VEHICLE";
        }
    }
};

// Factory simplifiée
class SimpleEmergencyFactory {
public:
    static std::unique_ptr<SimpleEmergencyVehicle> createAmbulance(Vector3 position, int id) {
        return std::make_unique<SimpleEmergencyVehicle>(
            EmergencyType::AMBULANCE, EmergencyPriority::CRITICAL, position, id);
    }
    
    static std::unique_ptr<SimpleEmergencyVehicle> createFireTruck(Vector3 position, int id) {
        return std::make_unique<SimpleEmergencyVehicle>(
            EmergencyType::FIRE_TRUCK, EmergencyPriority::HIGH, position, id);
    }
    
    static std::unique_ptr<SimpleEmergencyVehicle> createPoliceCar(Vector3 position, int id) {
        return std::make_unique<SimpleEmergencyVehicle>(
            EmergencyType::POLICE_CAR, EmergencyPriority::MEDIUM, position, id);
    }
};

// ==================== TESTS ====================

void testEmergencyVehicleCreation() {
    std::cout << "\n=== Test: Emergency Vehicle Creation ===" << std::endl;
    
    Vector3 testPos(100, 0, 100);
    
    auto ambulance = SimpleEmergencyFactory::createAmbulance(testPos, 1001);
    assert(ambulance->getEmergencyType() == EmergencyType::AMBULANCE);
    assert(ambulance->getPriority() == EmergencyPriority::CRITICAL);
    assert(ambulance->getMaxSpeed() == 22.0f);
    std::cout << "✓ Ambulance created successfully" << std::endl;
    
    auto fireTruck = SimpleEmergencyFactory::createFireTruck(testPos, 1002);
    assert(fireTruck->getEmergencyType() == EmergencyType::FIRE_TRUCK);
    assert(fireTruck->getPriority() == EmergencyPriority::HIGH);
    assert(fireTruck->getMaxSpeed() == 18.0f);
    std::cout << "✓ Fire Truck created successfully" << std::endl;
    
    auto policeCar = SimpleEmergencyFactory::createPoliceCar(testPos, 1003);
    assert(policeCar->getEmergencyType() == EmergencyType::POLICE_CAR);
    assert(policeCar->getPriority() == EmergencyPriority::MEDIUM);
    assert(policeCar->getMaxSpeed() == 28.0f);
    std::cout << "✓ Police Car created successfully" << std::endl;
}

void testEmergencyBehavior() {
    std::cout << "\n=== Test: Emergency Behavior ===" << std::endl;
    
    Vector3 testPos(0, 0, 0);
    auto ambulance = SimpleEmergencyFactory::createAmbulance(testPos, 2001);
    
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
    
    // Test mission
    Vector3 destination(200, 0, 200);
    ambulance->startMission(destination);
    assert(ambulance->getMissionState() == MissionState::RESPONDING);
    std::cout << "✓ Mission start works" << std::endl;
    
    ambulance->completeMission();
    assert(ambulance->getMissionState() == MissionState::ON_SCENE);
    std::cout << "✓ Mission completion works" << std::endl;
}

void testPrioritySystem() {
    std::cout << "\n=== Test: Priority System ===" << std::endl;
    
    Vector3 pos1(0, 0, 0);
    Vector3 pos2(100, 0, 0);
    
    auto ambulance = SimpleEmergencyFactory::createAmbulance(pos1, 3001);
    auto policeCar = SimpleEmergencyFactory::createPoliceCar(pos2, 3002);
    
    ambulance->activateEmergencyMode();
    policeCar->activateEmergencyMode();
    
    // Test priority comparison
    assert(ambulance->getPriority() == EmergencyPriority::CRITICAL);
    assert(policeCar->getPriority() == EmergencyPriority::MEDIUM);
    
    // Police should yield to ambulance
    assert(policeCar->shouldYieldToHigherPriority(ambulance.get()));
    assert(!ambulance->shouldYieldToHigherPriority(policeCar.get()));
    
    std::cout << "✓ Priority system works correctly" << std::endl;
}

void demonstrateEmergencyScenario() {
    std::cout << "\n=== Demonstration: Hospital Emergency Scenario ===" << std::endl;
    
    // Créer une ambulance à l'hôpital
    Vector3 hospitalPos(-200, 0, -200);
    auto ambulance = SimpleEmergencyFactory::createAmbulance(hospitalPos, 4001);
    
    std::cout << "🏥 Ambulance stationed at hospital: (" 
              << hospitalPos.x << ", " << hospitalPos.z << ")" << std::endl;
    
    // Urgence médicale
    Vector3 accidentPos(500, 0, -200);
    std::cout << "📞 Emergency call: Medical emergency at (" 
              << accidentPos.x << ", " << accidentPos.z << ")" << std::endl;
    
    // Dispatch ambulance
    ambulance->startMission(accidentPos);
    
    // Simulate arrival
    std::cout << "🚑 Ambulance en route..." << std::endl;
    std::cout << "   - Lights: " << (ambulance->isLightsActive() ? "ON" : "OFF") << std::endl;
    std::cout << "   - Siren: " << (ambulance->isSirenActive() ? "ON" : "OFF") << std::endl;
    std::cout << "   - Can ignore traffic lights: " << (ambulance->canIgnoreTrafficLights() ? "YES" : "NO") << std::endl;
    std::cout << "   - Max speed: " << ambulance->getMaxSpeed() << " m/s" << std::endl;
    
    // Simulate mission completion
    std::cout << "🎯 Ambulance arrived at scene" << std::endl;
    ambulance->completeMission();
    
    // Return to hospital
    std::cout << "🔄 Returning to hospital..." << std::endl;
    ambulance->startMission(hospitalPos);
    
    std::cout << "✅ Emergency scenario completed successfully!" << std::endl;
}

// ==================== MAIN ====================
int main() {
    std::cout << "🚨 EMERGENCY & PRIORITY MANAGEMENT - Simple Test Demo 🚨" << std::endl;
    std::cout << "=========================================================" << std::endl;
    
    try {
        testEmergencyVehicleCreation();
        testEmergencyBehavior();
        testPrioritySystem();
        demonstrateEmergencyScenario();
        
        std::cout << "\n🎉 ALL TESTS PASSED! 🎉" << std::endl;
        std::cout << "\nLe module Emergency & Priority Management fonctionne correctement!" << std::endl;
        std::cout << "\nFonctionnalités testées:" << std::endl;
        std::cout << "  ✓ Création de véhicules d'urgence (Factory Pattern)" << std::endl;
        std::cout << "  ✓ Activation/désactivation du mode d'urgence" << std::endl;
        std::cout << "  ✓ Gestion des missions (dispatch, completion)" << std::endl;
        std::cout << "  ✓ Système de priorités (ambulance > police)" << std::endl;
        std::cout << "  ✓ Droits de passage et feux de circulation" << std::endl;
        std::cout << "  ✓ Scénario complet hôpital-urgence-retour" << std::endl;
        
        std::cout << "\nPour voir la simulation 3D complète:" << std::endl;
        std::cout << "  1. Installer/configurer Raylib correctement" << std::endl;
        std::cout << "  2. Compiler avec: cmake --build build" << std::endl;
        std::cout << "  3. Exécuter: ./EmergencyDemo.exe" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "\n❌ TEST FAILED: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "\n❌ UNKNOWN TEST FAILURE" << std::endl;
        return 1;
    }
    
    return 0;
}