#pragma once

#include "raylib.h"

// Forward declarations
class Intersection;
class EmergencyVehicle;

/**
 * @brief Traffic Light State Pattern Implementation
 * 
 * States: RED, YELLOW, GREEN, EMERGENCY_PREEMPTION
 * Handles timing, transitions, and emergency vehicle preemption
 */
class TrafficLightState {
public:
    virtual ~TrafficLightState() = default;
    
    // State behavior methods
    virtual void enter(Intersection* intersection) = 0;
    virtual void update(Intersection* intersection, float deltaTime) = 0;
    virtual void exit(Intersection* intersection) = 0;
    
    // Traffic control methods
    virtual bool canEnter(Intersection* intersection) const = 0;
    virtual Color getLightColor() const = 0;
    virtual const char* getStateName() const = 0;
    
    // Emergency vehicle interaction
    virtual bool canPreempt() const = 0;
    virtual void handleEmergencyVehicle(Intersection* intersection, 
                                       EmergencyVehicle* vehicle) = 0;
};

/**
 * @brief Red Light State - Vehicles must stop
 */
class RedLightState : public TrafficLightState {
private:
    float duration;
    float timer;
    
public:
    RedLightState(float duration = 30.0f);
    
    void enter(Intersection* intersection) override;
    void update(Intersection* intersection, float deltaTime) override;
    void exit(Intersection* intersection) override;
    
    bool canEnter(Intersection* intersection) const override;
    Color getLightColor() const override { return RED; }
    const char* getStateName() const override { return "RED"; }
    
    bool canPreempt() const override { return true; }
    void handleEmergencyVehicle(Intersection* intersection, 
                               EmergencyVehicle* vehicle) override;
};

/**
 * @brief Yellow Light State - Caution, prepare to stop
 */
class YellowLightState : public TrafficLightState {
private:
    float duration;
    float timer;
    
public:
    YellowLightState(float duration = 3.0f);
    
    void enter(Intersection* intersection) override;
    void update(Intersection* intersection, float deltaTime) override;
    void exit(Intersection* intersection) override;
    
    bool canEnter(Intersection* intersection) const override;
    Color getLightColor() const override { return YELLOW; }
    const char* getStateName() const override { return "YELLOW"; }
    
    bool canPreempt() const override { return true; }
    void handleEmergencyVehicle(Intersection* intersection, 
                               EmergencyVehicle* vehicle) override;
};

/**
 * @brief Green Light State - Vehicles can proceed
 */
class GreenLightState : public TrafficLightState {
private:
    float duration;
    float timer;
    
public:
    GreenLightState(float duration = 25.0f);
    
    void enter(Intersection* intersection) override;
    void update(Intersection* intersection, float deltaTime) override;
    void exit(Intersection* intersection) override;
    
    bool canEnter(Intersection* intersection) const override;
    Color getLightColor() const override { return GREEN; }
    const char* getStateName() const override { return "GREEN"; }
    
    bool canPreempt() const override { return false; }
    void handleEmergencyVehicle(Intersection* intersection, 
                               EmergencyVehicle* vehicle) override;
};

/**
 * @brief Emergency Preemption State - Emergency vehicle has priority
 */
class EmergencyPreemptionState : public TrafficLightState {
private:
    EmergencyVehicle* emergencyVehicle;
    TrafficLightState* previousState;
    float preemptionTimer;
    float clearanceTime;
    
public:
    EmergencyPreemptionState(EmergencyVehicle* vehicle, 
                           TrafficLightState* prevState);
    ~EmergencyPreemptionState();
    
    void enter(Intersection* intersection) override;
    void update(Intersection* intersection, float deltaTime) override;
    void exit(Intersection* intersection) override;
    
    bool canEnter(Intersection* intersection) const override;
    Color getLightColor() const override;
    const char* getStateName() const override { return "EMERGENCY"; }
    
    bool canPreempt() const override { return false; }
    void handleEmergencyVehicle(Intersection* intersection, 
                               EmergencyVehicle* vehicle) override;
    
    EmergencyVehicle* getEmergencyVehicle() const { return emergencyVehicle; }
    bool isVehicleCleared() const;
};

/**
 * @brief Traffic Light State Factory
 */
class TrafficLightStateFactory {
public:
    static TrafficLightState* createRedState(float duration = 30.0f);
    static TrafficLightState* createYellowState(float duration = 3.0f);
    static TrafficLightState* createGreenState(float duration = 25.0f);
    static TrafficLightState* createEmergencyState(EmergencyVehicle* vehicle, 
                                                  TrafficLightState* prevState);
};