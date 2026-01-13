// emergency_demo.cpp - Emergency & Priority Management Demo
#include <utility>
#include "raylib.h"
#include "raymath.h"

// Traffic Core includes
#include "Vehicules/CarFactory.h"
#include "Vehicules/TrafficManager.h"
#include "Vehicules/Car.h"
#include "RoadNetwork.h"
#include "Vehicules/ModelManager.h"

// Emergency System includes
#include "Vehicules/EmergencyVehicle.h"
#include "Vehicules/EmergencyVehicleFactory.h"
#include "EmergencyManager.h"
#include "TrafficLightState.h"

#include <memory>
#include <iostream>
#include <algorithm>
#include <vector>
#include <string>
#include <cmath>
#include <filesystem>

// ==================== CAMERA TYPES ====================
enum CameraControlMode {
    CAM_ORBITAL,
    CAM_FREE_FLY,
    CAM_FOLLOW_VEHICLE,
    CAM_FOLLOW_EMERGENCY
};

// ==================== CAMERA STATE ====================
struct CameraState {
    CameraControlMode mode;
    Vector2 angles;
    float distance;
    Vector3 focusPoint;
    float yaw, pitch;
    int followedVehicleId;
    int followedEmergencyId;
    bool smoothTransition;
    bool cinematicMode;
};

// ==================== GLOBALS ====================
Camera3D g_camera;
CameraState g_camState;

// ==================== PROTOTYPES ====================
void InitCamera();
void UpdateCamera(TrafficManager& trafficMgr, EmergencyManager& emergencyMgr, float dt);
void UpdateCameraOrbital(float dt);
void UpdateCameraFreeFly(float dt);
void UpdateCameraFollow(TrafficManager& trafficMgr, float dt);
void UpdateCameraFollowEmergency(EmergencyManager& emergencyMgr, float dt);
void DrawEnvironment();
void DrawUIPanel(int x, int y, int width, int height, const char* title);
void DrawCameraInfo();
void DrawEmergencyUI(EmergencyManager& emergencyMgr);

CarModel StringToCarModel(const std::string& name);
void CreateTestNetwork(RoadNetwork& network);
std::vector<Vector3> GeneratePathPoints(const RoadNetwork& network, const std::vector<Node*>& nodePath, int samplesPerSegment);

// ==================== EMERGENCY OBSERVER ====================
class DemoEmergencyObserver : public EmergencyObserver {
public:
    void onEmergencyDispatch(EmergencyVehicle* vehicle, Vector3 destination) override {
        std::cout << "🚨 EMERGENCY DISPATCHED: " << getVehicleTypeName(vehicle->getEmergencyType()) 
                  << " to (" << destination.x << ", " << destination.z << ")" << std::endl;
    }
    
    void onEmergencyComplete(EmergencyVehicle* vehicle) override {
        std::cout << "✅ EMERGENCY COMPLETED: " << getVehicleTypeName(vehicle->getEmergencyType()) << std::endl;
    }
    
    void onEmergencyVehicleApproaching(EmergencyVehicle* vehicle, Intersection* intersection) override {
        std::cout << "⚠️  EMERGENCY APPROACHING INTERSECTION: " << getVehicleTypeName(vehicle->getEmergencyType()) << std::endl;
    }
    
private:
    const char* getVehicleTypeName(EmergencyType type) {
        switch (type) {
            case EmergencyType::AMBULANCE: return "AMBULANCE";
            case EmergencyType::FIRE_TRUCK: return "FIRE TRUCK";
            case EmergencyType::POLICE_CAR: return "POLICE CAR";
            default: return "EMERGENCY VEHICLE";
        }
    }
};

// ==================== CAMERA INITIALIZATION ====================
void InitCamera() {
    g_camera.position = {200.0f, 150.0f, 200.0f};
    g_camera.target = {0.0f, 0.0f, 0.0f};
    g_camera.up = {0.0f, 1.0f, 0.0f};
    g_camera.fovy = 60.0f;
    g_camera.projection = CAMERA_PERSPECTIVE;
    
    g_camState.mode = CAM_ORBITAL; 
    g_camState.angles = {45.0f * DEG2RAD, 35.0f * DEG2RAD};
    g_camState.distance = 300.0f;
    g_camState.focusPoint = {0.0f, 0.0f, 0.0f};
    g_camState.yaw = -90.0f;
    g_camState.pitch = 0.0f;
    g_camState.followedVehicleId = -1;
    g_camState.followedEmergencyId = -1;
    g_camState.smoothTransition = true;
    g_camState.cinematicMode = false;
}

// ==================== CAMERA UPDATE ====================
void UpdateCamera(TrafficManager& trafficMgr, EmergencyManager& emergencyMgr, float dt) {
    // Camera mode switching
    if (IsKeyPressed(KEY_ONE)) {
        g_camState.mode = CAM_ORBITAL;
        EnableCursor();
    }
    if (IsKeyPressed(KEY_TWO)) {
        g_camState.mode = CAM_FREE_FLY;
        DisableCursor();
    }
    if (IsKeyPressed(KEY_THREE)) {
        g_camState.mode = CAM_FOLLOW_VEHICLE;
        EnableCursor();
        if (!trafficMgr.getVehicles().empty()) {
            auto* firstCar = dynamic_cast<Car*>(trafficMgr.getVehicles()[0].get());
            if (firstCar) {
                g_camState.followedVehicleId = firstCar->getCarId();
            }
        }
    }
    if (IsKeyPressed(KEY_FOUR)) {
        g_camState.mode = CAM_FOLLOW_EMERGENCY;
        EnableCursor();
        const auto& emergencyVehicles = emergencyMgr.getEmergencyVehicles();
        if (!emergencyVehicles.empty()) {
            g_camState.followedEmergencyId = emergencyVehicles[0]->getId();
        }
    }
    
    // Toggle cinematic mode
    if (IsKeyPressed(KEY_C)) {
        g_camState.cinematicMode = !g_camState.cinematicMode;
    }
    
    // Reset camera
    if (IsKeyPressed(KEY_R)) {
        InitCamera();
    }
    
    switch (g_camState.mode) {
        case CAM_ORBITAL:
            UpdateCameraOrbital(dt);
            break;
        case CAM_FREE_FLY:
            UpdateCameraFreeFly(dt);
            break;
        case CAM_FOLLOW_VEHICLE:
            UpdateCameraFollow(trafficMgr, dt);
            break;
        case CAM_FOLLOW_EMERGENCY:
            UpdateCameraFollowEmergency(emergencyMgr, dt);
            break;
    }
}

void UpdateCameraOrbital(float dt) {
    // Zoom with mouse wheel
    float wheel = GetMouseWheelMove();
    g_camState.distance = Clamp(g_camState.distance - wheel * 20.0f, 50.0f, 800.0f);
    
    // Rotation with right mouse button
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        Vector2 delta = GetMouseDelta();
        g_camState.angles.x -= delta.x * 0.005f;
        g_camState.angles.y = Clamp(g_camState.angles.y - delta.y * 0.005f, 
                                     0.1f, PI/2 - 0.1f);
    }
    
    // Cinematic mode (auto-rotation)
    if (g_camState.cinematicMode) {
        g_camState.angles.x += 0.5f * dt;
    }
    
    // WASD movement
    Vector3 forward = Vector3Normalize(Vector3{
        sinf(g_camState.angles.x), 0, cosf(g_camState.angles.x)
    });
    Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, {0, 1, 0}));
    
    float panSpeed = 100.0f;
    if (IsKeyDown(KEY_LEFT_SHIFT)) panSpeed = 200.0f;
    
    if (IsKeyDown(KEY_W)) {
        g_camState.focusPoint = Vector3Add(g_camState.focusPoint, 
                                           Vector3Scale(forward, panSpeed * dt));
    }
    if (IsKeyDown(KEY_S)) {
        g_camState.focusPoint = Vector3Subtract(g_camState.focusPoint, 
                                                Vector3Scale(forward, panSpeed * dt));
    }
    if (IsKeyDown(KEY_A)) {
        g_camState.focusPoint = Vector3Subtract(g_camState.focusPoint, 
                                                Vector3Scale(right, panSpeed * dt));
    }
    if (IsKeyDown(KEY_D)) {
        g_camState.focusPoint = Vector3Add(g_camState.focusPoint, 
                                           Vector3Scale(right, panSpeed * dt));
    }
    
    // Calculate camera position
    g_camera.target = g_camState.focusPoint;
    g_camera.position = {
        g_camState.focusPoint.x + g_camState.distance * sinf(g_camState.angles.y) * cosf(g_camState.angles.x),
        g_camState.focusPoint.y + g_camState.distance * cosf(g_camState.angles.y),
        g_camState.focusPoint.z + g_camState.distance * sinf(g_camState.angles.y) * sinf(g_camState.angles.x)
    };
}

void UpdateCameraFreeFly(float dt) {
    // Mouse rotation
    Vector2 mouseDelta = GetMouseDelta();
    g_camState.yaw -= mouseDelta.x * 0.15f;
    g_camState.pitch -= mouseDelta.y * 0.15f;
    g_camState.pitch = Clamp(g_camState.pitch, -89.0f, 89.0f);
    
    // Direction calculation
    Vector3 forward = {
        cosf(g_camState.pitch * DEG2RAD) * sinf(g_camState.yaw * DEG2RAD),
        sinf(g_camState.pitch * DEG2RAD),
        cosf(g_camState.pitch * DEG2RAD) * cosf(g_camState.yaw * DEG2RAD)
    };
    forward = Vector3Normalize(forward);
    Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, {0, 1, 0}));
    
    // Speed control
    float speed = 50.0f;
    if (IsKeyDown(KEY_LEFT_SHIFT)) speed = 150.0f;
    if (IsKeyDown(KEY_LEFT_CONTROL)) speed = 20.0f;
    
    // WASD movement
    if (IsKeyDown(KEY_W)) {
        g_camera.position = Vector3Add(g_camera.position, Vector3Scale(forward, speed * dt));
    }
    if (IsKeyDown(KEY_S)) {
        g_camera.position = Vector3Subtract(g_camera.position, Vector3Scale(forward, speed * dt));
    }
    if (IsKeyDown(KEY_A)) {
        g_camera.position = Vector3Subtract(g_camera.position, Vector3Scale(right, speed * dt));
    }
    if (IsKeyDown(KEY_D)) {
        g_camera.position = Vector3Add(g_camera.position, Vector3Scale(right, speed * dt));
    }
    
    // Vertical movement
    if (IsKeyDown(KEY_SPACE)) {
        g_camera.position.y += speed * dt;
    }
    if (IsKeyDown(KEY_LEFT_ALT)) {
        g_camera.position.y -= speed * dt;
        if (g_camera.position.y < 2.0f) g_camera.position.y = 2.0f;
    }
    
    g_camera.target = Vector3Add(g_camera.position, forward);
}

void UpdateCameraFollow(TrafficManager& trafficMgr, float dt) {
    const auto& vehicles = trafficMgr.getVehicles();
    
    // Switch vehicle with Tab
    if (IsKeyPressed(KEY_TAB) && !vehicles.empty()) {
        for (size_t i = 0; i < vehicles.size(); i++) {
            auto* carPtr = dynamic_cast<Car*>(vehicles[i].get());
            if (carPtr && carPtr->getCarId() == g_camState.followedVehicleId) {
                auto* nextCarPtr = dynamic_cast<Car*>(vehicles[(i + 1) % vehicles.size()].get());
                if (nextCarPtr) {
                    g_camState.followedVehicleId = nextCarPtr->getCarId();
                }
                break;
            }
        }
    }
    
    // Find followed vehicle
    Car* followedCar = nullptr;
    for (const auto& vehicle : vehicles) {
        auto* carPtr = dynamic_cast<Car*>(vehicle.get());
        if (carPtr && carPtr->getCarId() == g_camState.followedVehicleId) {
            followedCar = carPtr;
            break;
        }
    }
    
    if (!followedCar && !vehicles.empty()) {
        followedCar = dynamic_cast<Car*>(vehicles[0].get());
        if (followedCar) {
            g_camState.followedVehicleId = followedCar->getCarId();
        }
    }
    
    if (followedCar) {
        Vector3 carPos = followedCar->getPosition();
        float followDistance = 25.0f;
        float followHeight = 10.0f;
        
        float carAngle = followedCar->getRotationAngle() * DEG2RAD;
        Vector3 offset = {
            -sinf(carAngle) * followDistance,
            followHeight,
            -cosf(carAngle) * followDistance
        };
        
        Vector3 targetPos = Vector3Add(carPos, offset);
        if (g_camState.smoothTransition) {
            g_camera.position = Vector3Lerp(g_camera.position, targetPos, 5.0f * dt);
        } else {
            g_camera.position = targetPos;
        }
        
        g_camera.target = Vector3Add(carPos, {0, 2, 0});
    }
}

void UpdateCameraFollowEmergency(EmergencyManager& emergencyMgr, float dt) {
    const auto& emergencyVehicles = emergencyMgr.getEmergencyVehicles();
    
    // Switch emergency vehicle with Tab
    if (IsKeyPressed(KEY_TAB) && !emergencyVehicles.empty()) {
        for (size_t i = 0; i < emergencyVehicles.size(); i++) {
            if (emergencyVehicles[i]->getId() == g_camState.followedEmergencyId) {
                g_camState.followedEmergencyId = emergencyVehicles[(i + 1) % emergencyVehicles.size()]->getId();
                break;
            }
        }
    }
    
    // Find followed emergency vehicle
    EmergencyVehicle* followedEmergency = nullptr;
    for (const auto& vehicle : emergencyVehicles) {
        if (vehicle->getId() == g_camState.followedEmergencyId) {
            followedEmergency = vehicle.get();
            break;
        }
    }
    
    if (!followedEmergency && !emergencyVehicles.empty()) {
        followedEmergency = emergencyVehicles[0].get();
        g_camState.followedEmergencyId = followedEmergency->getId();
    }
    
    if (followedEmergency) {
        Vector3 vehiclePos = followedEmergency->getPosition();
        float followDistance = 30.0f; // Slightly farther for emergency vehicles
        float followHeight = 15.0f;   // Higher for better view
        
        float vehicleAngle = followedEmergency->getRotationAngle() * DEG2RAD;
        Vector3 offset = {
            -sinf(vehicleAngle) * followDistance,
            followHeight,
            -cosf(vehicleAngle) * followDistance
        };
        
        Vector3 targetPos = Vector3Add(vehiclePos, offset);
        if (g_camState.smoothTransition) {
            g_camera.position = Vector3Lerp(g_camera.position, targetPos, 5.0f * dt);
        } else {
            g_camera.position = targetPos;
        }
        
        g_camera.target = Vector3Add(vehiclePos, {0, 3, 0});
    }
}

// ==================== ENVIRONMENT ====================
void DrawEnvironment() {
    ClearBackground(Color{135, 206, 235, 255}); // Sky blue
    
    // Ground
    DrawPlane({0, 0, 0}, {3000, 3000}, DARKGREEN);
    
    // Reference grid
    for (int i = -1500; i <= 1500; i += 100) {
        DrawLine3D({(float)i, 0.01f, -1500}, {(float)i, 0.01f, 1500}, 
                   Fade(DARKGRAY, 0.3f));
        DrawLine3D({-1500, 0.01f, (float)i}, {1500, 0.01f, (float)i}, 
                   Fade(DARKGRAY, 0.3f));
    }
    
    // Sun
    Vector3 sunPos = {500, 800, -500};
    DrawSphere(sunPos, 50, YELLOW);
    
    // Reference axes
    DrawLine3D({0, 0, 0}, {100, 0, 0}, RED);
    DrawLine3D({0, 0, 0}, {0, 100, 0}, GREEN);
    DrawLine3D({0, 0, 0}, {0, 0, 100}, BLUE);
}

// ==================== UI ====================
void DrawCameraInfo() {
    const char* modeText = "";
    switch (g_camState.mode) {
        case CAM_ORBITAL: modeText = "ORBITAL (RTS)"; break;
        case CAM_FREE_FLY: modeText = "FREE FLY (FPS)"; break;
        case CAM_FOLLOW_VEHICLE: modeText = "FOLLOW VEHICLE"; break;
        case CAM_FOLLOW_EMERGENCY: modeText = "FOLLOW EMERGENCY"; break;
    }
    
    DrawText(TextFormat("Camera: %s", modeText), 20, 130, 16, YELLOW);
    DrawText(TextFormat("Pos: (%.0f, %.0f, %.0f)", 
             g_camera.position.x, g_camera.position.y, g_camera.position.z),
             20, 150, 14, LIGHTGRAY);
}

void DrawEmergencyUI(EmergencyManager& emergencyMgr) {
    const auto& stats = emergencyMgr.getStatistics();
    const auto& activeMissions = emergencyMgr.getActiveMissions();
    
    // Emergency statistics panel
    DrawUIPanel(1200, 10, 380, 200, "EMERGENCY SYSTEM");
    
    int yPos = 40;
    DrawText(TextFormat("Active Missions: %d", stats.totalMissions - stats.completedMissions), 
             1220, yPos, 16, GREEN);
    yPos += 25;
    
    DrawText(TextFormat("Completed: %d", stats.completedMissions), 
             1220, yPos, 16, SKYBLUE);
    yPos += 25;
    
    DrawText(TextFormat("Emergency Vehicles: %d", stats.activeEmergencyVehicles), 
             1220, yPos, 16, ORANGE);
    yPos += 25;
    
    if (stats.averageResponseTime > 0) {
        DrawText(TextFormat("Avg Response: %.1fs", stats.averageResponseTime), 
                 1220, yPos, 16, LIGHTGRAY);
        yPos += 25;
    }
    
    // Active missions list
    if (!activeMissions.empty()) {
        yPos += 10;
        DrawText("ACTIVE MISSIONS:", 1220, yPos, 14, YELLOW);
        yPos += 20;
        
        for (const auto& mission : activeMissions) {
            if (mission.isActive) {
                Color missionColor = WHITE;
                switch (mission.priority) {
                    case EmergencyPriority::CRITICAL: missionColor = RED; break;
                    case EmergencyPriority::HIGH: missionColor = ORANGE; break;
                    case EmergencyPriority::MEDIUM: missionColor = YELLOW; break;
                    case EmergencyPriority::LOW: missionColor = LIGHTGRAY; break;
                }
                
                std::string missionText = "M" + std::to_string(mission.missionId) + ": " + 
                                        mission.description.substr(0, 25);
                DrawText(missionText.c_str(), 1220, yPos, 12, missionColor);
                yPos += 18;
            }
        }
    }
}

void DrawUIPanel(int x, int y, int width, int height, const char* title) {
    DrawRectangle(x, y, width, height, Fade(BLACK, 0.8f));
    DrawRectangleLines(x, y, width, height, YELLOW);
    DrawText(title, x + 10, y + 8, 16, YELLOW);
}

// ==================== HELPER FUNCTIONS ====================
CarModel StringToCarModel(const std::string& name) {
    if (name == "Tesla") return CarModel::TESLA;
    if (name == "Truck") return CarModel::TRUCK;
    if (name == "Convertible") return CarModel::CONVERTIBLE;
    if (name == "CarBlanc") return CarModel::CAR_BLANC;
    return CarModel::CAR_BLANC;
}

void CreateTestNetwork(RoadNetwork& network) {
    // Create test network with traffic lights for emergency vehicle testing
    Node* n1 = network.AddNode({1050.0f, 0.0f, -450.0f}, SIMPLE_INTERSECTION, 20.0f);
    Node* n2 = network.AddNode({700.0f, 0.0f, -450.0f}, TRAFFIC_LIGHT, 25.0f); // Traffic light
    Node* n3 = network.AddNode({700.0f, 0.0f, -250.0f}, SIMPLE_INTERSECTION, 8.0f);
    Node* n4 = network.AddNode({350.0f, 0.0f, -450.0f}, TRAFFIC_LIGHT, 25.0f); // Traffic light
    Node* n5 = network.AddNode({350.0f, 0.1f, 0.0f}, ROUNDABOUT, 60.0f);
    Node* n6 = network.AddNode({0.0f, 0.1f, -450.0f}, TRAFFIC_LIGHT, 25.0f); // Traffic light
    Node* n7 = network.AddNode({0.0f, 0.0f, -600.0f}, SIMPLE_INTERSECTION, 20.0f);
    Node* n8 = network.AddNode({0.0f, 0.0f, 0.0f}, TRAFFIC_LIGHT, 25.0f); // Traffic light
    Node* n9 = network.AddNode({0.0f, 0.0f, 150.0f}, SIMPLE_INTERSECTION, 20.0f);
    Node* n10 = network.AddNode({-150.0f, 0.0f, 0.0f}, SIMPLE_INTERSECTION, 20.0f);
    
    // Hospital location
    Node* hospital = network.AddNode({-200.0f, 0.0f, -200.0f}, SIMPLE_INTERSECTION, 15.0f);
    
    // Fire station location
    Node* fireStation = network.AddNode({200.0f, 0.0f, 200.0f}, SIMPLE_INTERSECTION, 15.0f);
    
    // Police station location
    Node* policeStation = network.AddNode({0.0f, 0.0f, -300.0f}, SIMPLE_INTERSECTION, 15.0f);
    
    // Connect nodes with roads
    network.AddRoadSegment(n1, n2, 4, false);
    network.AddRoadSegment(n2, n1, 4, false);
    network.AddRoadSegment(n2, n3, 2, false);
    network.AddRoadSegment(n3, n2, 2, false);
    network.AddRoadSegment(n2, n4, 4, false);
    network.AddRoadSegment(n4, n2, 4, false);
    network.AddRoadSegment(n4, n5, 4, false);
    network.AddRoadSegment(n4, n6, 4, false);
    network.AddRoadSegment(n6, n4, 4, false);
    network.AddRoadSegment(n7, n6, 4, false);
    network.AddRoadSegment(n6, n7, 4, false);
    network.AddRoadSegment(n6, n8, 4, false);
    network.AddRoadSegment(n8, n6, 4, false);
    network.AddRoadSegment(n8, n9, 4, false);
    network.AddRoadSegment(n9, n8, 4, false);
    network.AddRoadSegment(n8, n10, 4, false);
    network.AddRoadSegment(n10, n8, 4, false);
    network.AddRoadSegment(n5, n8, 4, false);
    
    // Connect emergency stations
    network.AddRoadSegment(hospital, n8, 4, false);
    network.AddRoadSegment(n8, hospital, 4, false);
    network.AddRoadSegment(fireStation, n5, 4, false);
    network.AddRoadSegment(n5, fireStation, 4, false);
    network.AddRoadSegment(policeStation, n6, 4, false);
    network.AddRoadSegment(n6, policeStation, 4, false);
    
    // Add intersections
    network.AddIntersection(n1);
    network.AddIntersection(n2);
    network.AddIntersection(n3);
    network.AddIntersection(n4);
    network.AddIntersection(n5);
    network.AddIntersection(n6);
    network.AddIntersection(n7);
    network.AddIntersection(n8);
    network.AddIntersection(n9);
    network.AddIntersection(n10);
    network.AddIntersection(hospital);
    network.AddIntersection(fireStation);
    network.AddIntersection(policeStation);
}

std::vector<Vector3> GeneratePathPoints(const RoadNetwork& network, const std::vector<Node*>& nodePath, int samplesPerSegment) {
    std::vector<Vector3> points;
    if (nodePath.size() < 2) return points;

    for (size_t i = 0; i < nodePath.size() - 1; ++i) {
        Node* startNode = nodePath[i];
        Node* endNode = nodePath[i+1];
        
        // Find connecting road
        RoadSegment* connecting = nullptr;
        for (const auto& segPtr : network.GetRoadSegments()) {
            RoadSegment* s = segPtr.get();
            if (!s) continue;
            if ((s->GetStartNode() == startNode && s->GetEndNode() == endNode) ||
                (s->GetStartNode() == endNode && s->GetEndNode() == startNode)) {
                connecting = s;
                break;
            }
        }
        
        if (!connecting) {
            points.push_back(startNode->GetPosition());
            continue;
        }

        // Sample the road segment
        bool isReverse = (connecting->GetEndNode() == startNode);
        int laneIdx = connecting->GetLanes() > 1 ? connecting->GetLanes() / 2 : 0;
        
        for (int s = 0; s <= samplesPerSegment; ++s) {
            float t = s / (float)samplesPerSegment;
            Vector3 p = isReverse ? connecting->GetLanePosition(laneIdx, 1.0f - t) 
                                  : connecting->GetLanePosition(laneIdx, t);
            points.push_back(p);
        }
    }
    return points;
}

// ==================== MAIN ====================
int main() {
    InitWindow(1600, 900, "EMERGENCY & PRIORITY MANAGEMENT - Smart City Demo");
    SetTargetFPS(60);
    
    InitCamera();
    
    // Initialize systems
    TrafficManager trafficMgr;
    RoadNetwork network;
    CreateTestNetwork(network);
    
    // Initialize Emergency Management System
    EmergencyManager emergencyMgr(&network, &trafficMgr);
    DemoEmergencyObserver emergencyObserver;
    emergencyMgr.addObserver(&emergencyObserver);
    
    // Load emergency vehicle models
    EmergencyVehicleFactory::loadEmergencyModels();
    
    // Center camera on network
    Vector3 networkCenter = {0, 0, 0};
    int nodeCount = 0;
    for (const auto& nPtr : network.GetNodes()) {
        networkCenter = Vector3Add(networkCenter, nPtr->GetPosition());
        nodeCount++;
    }
    if (nodeCount > 0) {
        networkCenter = Vector3Scale(networkCenter, 1.0f / (float)nodeCount);
        g_camState.focusPoint = networkCenter;
        g_camera.target = networkCenter;
    }
    
    // Load regular vehicle models
    ModelManager& mm = ModelManager::getInstance();
    std::vector<std::string> candidateDirs = {
        "assets/models",
        "../assets/models",
        "../../assets/models",
        "../TrafficCore/assets/models",
        "TrafficCore/assets/models"
    };
    
    for (const auto& dir : candidateDirs) {
        try {
            if (!std::filesystem::exists(dir)) continue;
            for (const auto& entry : std::filesystem::directory_iterator(dir)) {
                if (!entry.is_regular_file()) continue;
                auto path = entry.path();
                if (path.has_extension() && 
                    (path.extension() == ".glb" || path.extension() == ".GLB")) {
                    std::string filename = path.filename().string();
                    std::string lowercase = filename;
                    std::transform(lowercase.begin(), lowercase.end(), 
                                 lowercase.begin(), ::tolower);
                    
                    // Filter out non-vehicle models
                    if (lowercase.find("fountain") != std::string::npos) continue;
                    if (lowercase.find("school") != std::string::npos) continue;
                    if (lowercase.find("tree") != std::string::npos) continue;
                    if (lowercase.find("plant") != std::string::npos) continue;
                    if (lowercase.find("building") != std::string::npos) continue;
                    if (lowercase.find("stadium") != std::string::npos) continue;
                    if (lowercase.find("abribus") != std::string::npos) continue;
                    if (lowercase.find("busstop") != std::string::npos) continue;
                    
                    std::string category = "CAR";
                    if (lowercase.find("truck") != std::string::npos) category = "TRUCK";
                    else if (lowercase.find("bus") != std::string::npos) category = "BUS";
                    
                    mm.loadModel(category, std::filesystem::absolute(path).string());
                }
            }
            break;
        } catch (...) {}
    }
    
    // Create initial regular vehicles
    std::vector<std::string> availableModels = {
        "Tesla", "Truck", "Convertible", "CarBlanc"
    };
    
    int nextCarId = 1;
    int sampleCountPerSegment = 12;
    const auto& nodes = network.GetNodes();
    int desiredVehicles = 8; // Fewer regular vehicles to focus on emergency vehicles
    int vehiclesCreated = 0;
    int maxAttempts = desiredVehicles * 3;
    int attempts = 0;
    
    while (vehiclesCreated < desiredVehicles && attempts < maxAttempts) {
        attempts++;
        if (nodes.empty()) break;
        
        Node* start = nodes[GetRandomValue(0, (int)nodes.size()-1)].get();
        Node* end = start;
        int tries = 0;
        while (end == start && tries < 10) {
            end = nodes[GetRandomValue(0, (int)nodes.size()-1)].get();
            tries++;
        }
        
        auto nodePath = network.FindPath(start, end);
        if (nodePath.size() < 2) continue;
        
        std::vector<Vector3> pathPoints = GeneratePathPoints(network, nodePath, sampleCountPerSegment);
        if (pathPoints.size() < 2) continue;
        
        auto car = CarFactory::createCar(
            StringToCarModel(availableModels[GetRandomValue(0, availableModels.size()-1)]), 
            pathPoints.front(), 
            nextCarId++
        );
        car->normalizeSize(10.0f);
        car->setItinerary(pathPoints);
        trafficMgr.addVehicle(std::move(car));
        vehiclesCreated++;
    }
    
    bool paused = false;
    float simTime = 0.0f;
    
    std::cout << "\n🚨 EMERGENCY & PRIORITY MANAGEMENT DEMO 🚨" << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  F1 - Trigger Ambulance Call" << std::endl;
    std::cout << "  F2 - Trigger Fire Emergency" << std::endl;
    std::cout << "  F3 - Trigger Police Call" << std::endl;
    std::cout << "  F4 - Hospital Scenario" << std::endl;
    std::cout << "  1/2/3/4 - Camera modes (4 = Follow Emergency)" << std::endl;
    std::cout << "  SPACE - Pause/Resume" << std::endl;
    std::cout << "  V/K - Add/Remove regular vehicle" << std::endl;
    
    // ==================== MAIN LOOP ====================
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (!paused) simTime += dt;
        
        // Input handling
        if (IsKeyPressed(KEY_SPACE)) paused = !paused;
        
        // Emergency triggers
        if (IsKeyPressed(KEY_F1)) {
            Vector3 emergencyLocation = {500, 0, -200};
            emergencyMgr.triggerAmbulanceCall(emergencyLocation);
        }
        if (IsKeyPressed(KEY_F2)) {
            Vector3 fireLocation = {350, 0, -450};
            emergencyMgr.triggerFireCall(fireLocation);
        }
        if (IsKeyPressed(KEY_F3)) {
            Vector3 policeLocation = {700, 0, -450};
            emergencyMgr.triggerPoliceCall(policeLocation);
        }
        if (IsKeyPressed(KEY_F4)) {
            emergencyMgr.createHospitalScenario();
        }
        
        // Camera update
        UpdateCamera(trafficMgr, emergencyMgr, dt);
        
        // Add regular vehicle
        if (IsKeyPressed(KEY_V) && !nodes.empty()) {
            Node* randomNode = nodes[GetRandomValue(0, nodes.size()-1)].get();
            Vector3 pos = randomNode->GetPosition();
            auto car = CarFactory::createCar(
                StringToCarModel(availableModels[GetRandomValue(0, availableModels.size()-1)]),
                pos,
                nextCarId++
            );
            car->normalizeSize(10.0f);
            trafficMgr.addVehicle(std::move(car));
        }
        
        // Remove regular vehicle
        if (IsKeyPressed(KEY_K) && trafficMgr.getVehicleCount() > 0) {
            auto& vehicles = trafficMgr.getVehiclesCheck();
            if (!vehicles.empty()) {
                vehicles.pop_back();
            }
        }
        
        // Update systems
        if (!paused) {
            trafficMgr.update(dt);
            emergencyMgr.update(dt);
            trafficMgr.removeFinishedVehicles();
        }
        
        // ==================== DRAW ====================
        BeginDrawing();
        
        BeginMode3D(g_camera);
            DrawEnvironment();
            network.Draw();
            
            // Draw regular vehicles
            for (const auto& car : trafficMgr.getVehicles()) {
                car->draw();
            }
            
            // Emergency vehicles are drawn by the emergency manager
            emergencyMgr.draw();
            
        EndMode3D();
        
        // UI
        DrawUIPanel(10, 10, 350, 180, "SMART CITY - EMERGENCY DEMO");
        DrawText(TextFormat("Regular Vehicles: %d", trafficMgr.getVehicleCount()), 
                 20, 50, 18, GREEN);
        DrawText(TextFormat("Time: %.1f s", simTime), 20, 75, 16, SKYBLUE);
        DrawText(paused ? "PAUSED" : "RUNNING", 20, 100, 16, paused ? RED : GREEN);
        DrawCameraInfo();
        
        // Emergency UI
        DrawEmergencyUI(emergencyMgr);
        
        // Controls
        DrawUIPanel(10, 200, 350, 280, "EMERGENCY CONTROLS");
        DrawText("F1 : Ambulance Call", 20, 225, 13, RED);
        DrawText("F2 : Fire Emergency", 20, 243, 13, ORANGE);
        DrawText("F3 : Police Call", 20, 261, 13, BLUE);
        DrawText("F4 : Hospital Scenario", 20, 279, 13, PINK);
        
        DrawText("SPACE : Pause/Resume", 20, 310, 13, WHITE);
        DrawText("V / K : Add / Delete Vehicle", 20, 328, 13, WHITE);
        DrawText("R     : Reset Camera", 20, 346, 13, WHITE);
        DrawText("C     : Cinematic Mode", 20, 364, 13, SKYBLUE);
        
        DrawText("1/2/3/4 : Camera Modes", 20, 395, 13, YELLOW);
        DrawText("  4 = Follow Emergency", 20, 411, 12, LIGHTGRAY);
        DrawText("TAB     : Switch Vehicle", 20, 427, 12, GREEN);
        DrawText("WASD    : Move/Rotate", 20, 443, 12, GREEN);
        
        DrawFPS(1450, 870);
        DrawText("Emergency & Priority Management", 1200, 870, 16, RED);
        
        EndDrawing();
    }
    
    EnableCursor();
    CloseWindow();
    return 0;
}