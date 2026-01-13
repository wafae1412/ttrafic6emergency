#pragma once

#include "EmergencyVehicle.h"
#include "raylib.h"
#include <memory>
#include <string>

/**
 * @brief Factory for creating emergency vehicles with proper configuration
 * 
 * Implements Factory Pattern for emergency vehicle creation
 * Handles model loading, configuration, and initialization
 */
class EmergencyVehicleFactory {
public:
    /**
     * @brief Create ambulance with medical configuration
     */
    static std::unique_ptr<Ambulance> createAmbulance(Vector3 position, int id);
    
    /**
     * @brief Create fire truck with firefighting equipment
     */
    static std::unique_ptr<FireTruck> createFireTruck(Vector3 position, int id);
    
    /**
     * @brief Create police car with specified priority level
     */
    static std::unique_ptr<PoliceCar> createPoliceCar(Vector3 position, int id, 
                                                     EmergencyPriority priority = EmergencyPriority::MEDIUM);
    
    /**
     * @brief Create emergency vehicle by type string
     */
    static std::unique_ptr<EmergencyVehicle> createEmergencyVehicle(
        const std::string& type, Vector3 position, int id);
    
    /**
     * @brief Create emergency vehicle from configuration
     */
    struct EmergencyConfig {
        std::string type;
        EmergencyPriority priority;
        Vector3 baseLocation;
        std::string modelPath;
        float maxSpeed;
        float acceleration;
        Color lightColor;
    };
    
    static std::unique_ptr<EmergencyVehicle> createFromConfig(
        const EmergencyConfig& config, Vector3 position, int id);
    
    /**
     * @brief Get default configuration for emergency vehicle type
     */
    static EmergencyConfig getDefaultConfig(EmergencyType type);
    
    /**
     * @brief Load emergency vehicle models
     */
    static void loadEmergencyModels();
    
private:
    static void configureAmbulance(Ambulance* ambulance);
    static void configureFireTruck(FireTruck* fireTruck);
    static void configurePoliceCar(PoliceCar* policeCar);
    
    // Model paths
    static const char* getModelPath(EmergencyType type);
    static Color getDefaultLightColor(EmergencyType type);
    static float getDefaultMaxSpeed(EmergencyType type);
    static float getDefaultAcceleration(EmergencyType type);
};