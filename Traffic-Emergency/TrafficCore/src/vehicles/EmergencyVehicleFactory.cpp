#include "Vehicules/EmergencyVehicleFactory.h"
#include "Vehicules/ModelManager.h"
#include <iostream>

// ==================== PUBLIC FACTORY METHODS ====================

std::unique_ptr<Ambulance> EmergencyVehicleFactory::createAmbulance(Vector3 position, int id) {
    auto ambulance = std::make_unique<Ambulance>(position, id);
    configureAmbulance(ambulance.get());
    return ambulance;
}

std::unique_ptr<FireTruck> EmergencyVehicleFactory::createFireTruck(Vector3 position, int id) {
    auto fireTruck = std::make_unique<FireTruck>(position, id);
    configureFireTruck(fireTruck.get());
    return fireTruck;
}

std::unique_ptr<PoliceCar> EmergencyVehicleFactory::createPoliceCar(Vector3 position, int id, 
                                                                   EmergencyPriority priority) {
    auto policeCar = std::make_unique<PoliceCar>(position, id, priority);
    configurePoliceCar(policeCar.get());
    return policeCar;
}

std::unique_ptr<EmergencyVehicle> EmergencyVehicleFactory::createEmergencyVehicle(
    const std::string& type, Vector3 position, int id) {
    
    if (type == "ambulance" || type == "AMBULANCE") {
        return createAmbulance(position, id);
    } else if (type == "fire_truck" || type == "FIRE_TRUCK" || type == "firetruck") {
        return createFireTruck(position, id);
    } else if (type == "police_car" || type == "POLICE_CAR" || type == "police") {
        return createPoliceCar(position, id);
    } else {
        std::cerr << "Unknown emergency vehicle type: " << type << std::endl;
        return createAmbulance(position, id); // Default fallback
    }
}

std::unique_ptr<EmergencyVehicle> EmergencyVehicleFactory::createFromConfig(
    const EmergencyConfig& config, Vector3 position, int id) {
    
    std::unique_ptr<EmergencyVehicle> vehicle;
    
    if (config.type == "ambulance") {
        vehicle = std::make_unique<Ambulance>(position, id);
    } else if (config.type == "fire_truck") {
        vehicle = std::make_unique<FireTruck>(position, id);
    } else if (config.type == "police_car") {
        vehicle = std::make_unique<PoliceCar>(position, id, config.priority);
    } else {
        vehicle = std::make_unique<Ambulance>(position, id); // Default
    }
    
    // Apply configuration
    if (vehicle) {
        vehicle->setBaseLocation(config.baseLocation);
        // TODO: Apply other config parameters (model, speed, etc.)
    }
    
    return vehicle;
}

EmergencyVehicleFactory::EmergencyConfig EmergencyVehicleFactory::getDefaultConfig(EmergencyType type) {
    EmergencyConfig config;
    
    switch (type) {
        case EmergencyType::AMBULANCE:
            config.type = "ambulance";
            config.priority = EmergencyPriority::CRITICAL;
            config.maxSpeed = getDefaultMaxSpeed(type);
            config.acceleration = getDefaultAcceleration(type);
            config.lightColor = getDefaultLightColor(type);
            config.modelPath = getModelPath(type);
            break;
            
        case EmergencyType::FIRE_TRUCK:
            config.type = "fire_truck";
            config.priority = EmergencyPriority::HIGH;
            config.maxSpeed = getDefaultMaxSpeed(type);
            config.acceleration = getDefaultAcceleration(type);
            config.lightColor = getDefaultLightColor(type);
            config.modelPath = getModelPath(type);
            break;
            
        case EmergencyType::POLICE_CAR:
            config.type = "police_car";
            config.priority = EmergencyPriority::MEDIUM;
            config.maxSpeed = getDefaultMaxSpeed(type);
            config.acceleration = getDefaultAcceleration(type);
            config.lightColor = getDefaultLightColor(type);
            config.modelPath = getModelPath(type);
            break;
            
        case EmergencyType::RESCUE_VEHICLE:
            config.type = "rescue_vehicle";
            config.priority = EmergencyPriority::HIGH;
            config.maxSpeed = getDefaultMaxSpeed(type);
            config.acceleration = getDefaultAcceleration(type);
            config.lightColor = getDefaultLightColor(type);
            config.modelPath = getModelPath(type);
            break;
    }
    
    config.baseLocation = {0, 0, 0}; // Default base location
    return config;
}

void EmergencyVehicleFactory::loadEmergencyModels() {
    ModelManager& mm = ModelManager::getInstance();
    
    // Load emergency vehicle models
    try {
        // Try to load specific emergency vehicle models
        mm.loadModel("AMBULANCE", "assets/models/ambulance.glb");
        mm.loadModel("FIRE_TRUCK", "assets/models/fire_truck.glb");
        mm.loadModel("POLICE_CAR", "assets/models/police_car.glb");
        
        std::cout << "Emergency vehicle models loaded successfully" << std::endl;
    } catch (...) {
        // Fallback to existing models
        std::cout << "Using fallback models for emergency vehicles" << std::endl;
        
        // Use existing car models as fallbacks
        mm.loadModel("AMBULANCE", "assets/models/carblanc.glb");
        mm.loadModel("FIRE_TRUCK", "assets/models/truck.glb");
        mm.loadModel("POLICE_CAR", "assets/models/Convertible.glb");
    }
}

// ==================== PRIVATE CONFIGURATION METHODS ====================

void EmergencyVehicleFactory::configureAmbulance(Ambulance* ambulance) {
    if (!ambulance) return;
    
    // Set ambulance-specific properties
    ambulance->setBaseLocation({-200, 0, -200}); // Hospital location
    ambulance->normalizeSize(12.0f); // Slightly larger than normal cars
    
    // Load ambulance model
    ModelManager& mm = ModelManager::getInstance();
    try {
        // Try to use specific ambulance model, fallback to white car
        ambulance->setModel(mm.getModel("AMBULANCE"));
    } catch (...) {
        ambulance->setModel(mm.getModel("CAR")); // Fallback
    }
}

void EmergencyVehicleFactory::configureFireTruck(FireTruck* fireTruck) {
    if (!fireTruck) return;
    
    // Set fire truck-specific properties
    fireTruck->setBaseLocation({200, 0, 200}); // Fire station location
    fireTruck->normalizeSize(16.0f); // Larger than normal vehicles
    
    // Load fire truck model
    ModelManager& mm = ModelManager::getInstance();
    try {
        fireTruck->setModel(mm.getModel("FIRE_TRUCK"));
    } catch (...) {
        fireTruck->setModel(mm.getModel("TRUCK")); // Fallback to truck
    }
}

void EmergencyVehicleFactory::configurePoliceCar(PoliceCar* policeCar) {
    if (!policeCar) return;
    
    // Set police car-specific properties
    policeCar->setBaseLocation({0, 0, -300}); // Police station location
    policeCar->normalizeSize(11.0f); // Similar to normal cars
    
    // Load police car model
    ModelManager& mm = ModelManager::getInstance();
    try {
        policeCar->setModel(mm.getModel("POLICE_CAR"));
    } catch (...) {
        policeCar->setModel(mm.getModel("CAR")); // Fallback
    }
}

// ==================== UTILITY METHODS ====================

const char* EmergencyVehicleFactory::getModelPath(EmergencyType type) {
    switch (type) {
        case EmergencyType::AMBULANCE:
            return "assets/models/ambulance.glb";
        case EmergencyType::FIRE_TRUCK:
            return "assets/models/fire_truck.glb";
        case EmergencyType::POLICE_CAR:
            return "assets/models/police_car.glb";
        case EmergencyType::RESCUE_VEHICLE:
            return "assets/models/rescue_vehicle.glb";
        default:
            return "assets/models/carblanc.glb"; // Fallback
    }
}

Color EmergencyVehicleFactory::getDefaultLightColor(EmergencyType type) {
    switch (type) {
        case EmergencyType::AMBULANCE:
            return Color{255, 0, 0, 255}; // Red
        case EmergencyType::FIRE_TRUCK:
            return Color{255, 100, 0, 255}; // Orange-Red
        case EmergencyType::POLICE_CAR:
            return Color{0, 0, 255, 255}; // Blue
        case EmergencyType::RESCUE_VEHICLE:
            return Color{255, 255, 0, 255}; // Yellow
        default:
            return RED;
    }
}

float EmergencyVehicleFactory::getDefaultMaxSpeed(EmergencyType type) {
    switch (type) {
        case EmergencyType::AMBULANCE:
            return 22.0f; // m/s
        case EmergencyType::FIRE_TRUCK:
            return 18.0f; // Slower due to size and weight
        case EmergencyType::POLICE_CAR:
            return 28.0f; // Fastest
        case EmergencyType::RESCUE_VEHICLE:
            return 20.0f;
        default:
            return 20.0f;
    }
}

float EmergencyVehicleFactory::getDefaultAcceleration(EmergencyType type) {
    switch (type) {
        case EmergencyType::AMBULANCE:
            return 2.5f; // m/s²
        case EmergencyType::FIRE_TRUCK:
            return 1.8f; // Slower acceleration due to weight
        case EmergencyType::POLICE_CAR:
            return 3.5f; // Fastest acceleration
        case EmergencyType::RESCUE_VEHICLE:
            return 2.2f;
        default:
            return 2.0f;
    }
}