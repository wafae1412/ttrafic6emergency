# 🚨 Emergency & Priority Management Module

## Vue d'ensemble

Le module **Emergency & Priority Management** étend le Traffic Core existant avec un système complet de gestion des véhicules d'urgence et de priorité de circulation. Ce module implémente plusieurs design patterns et offre une intégration transparente avec l'architecture existante.

## 🎯 Fonctionnalités Principales

### Véhicules d'Urgence
- **Ambulances** : Priorité critique, transport médical
- **Camions de Pompiers** : Priorité élevée, équipement spécialisé
- **Voitures de Police** : Priorité variable selon la situation
- **Véhicules de Secours** : Priorité élevée, missions spécialisées

### Système de Feux de Circulation
- **États** : Rouge, Jaune, Vert, Préemption d'urgence
- **Préemption automatique** pour véhicules d'urgence
- **Coordination intelligente** des feux sur le trajet
- **Temps de dégagement** après passage du véhicule

### Gestion des Missions
- **Dispatch automatique** ou manuel
- **Suivi en temps réel** des missions actives
- **Calcul de trajets optimisés** pour urgences
- **Statistiques de performance** (temps de réponse, etc.)

## 🏗️ Architecture et Design Patterns

### 1. **Factory Pattern** - Création de Véhicules
```cpp
// EmergencyVehicleFactory
auto ambulance = EmergencyVehicleFactory::createAmbulance(position, id);
auto fireTruck = EmergencyVehicleFactory::createFireTruck(position, id);
auto policeCar = EmergencyVehicleFactory::createPoliceCar(position, id, priority);
```

### 2. **State Pattern** - Gestion des Feux
```cpp
// TrafficLightState
class RedLightState : public TrafficLightState
class YellowLightState : public TrafficLightState  
class GreenLightState : public TrafficLightState
class EmergencyPreemptionState : public TrafficLightState
```

### 3. **Observer Pattern** - Événements d'Urgence
```cpp
// EmergencyObserver
class MyObserver : public EmergencyObserver {
    void onEmergencyDispatch(EmergencyVehicle* vehicle, Vector3 destination) override;
    void onEmergencyComplete(EmergencyVehicle* vehicle) override;
    void onEmergencyVehicleApproaching(EmergencyVehicle* vehicle, Intersection* intersection) override;
};
```

### 4. **Strategy Pattern** - Routage d'Urgence
- Calcul de trajets prioritaires
- Évitement des embouteillages
- Utilisation de voies d'urgence

## 📁 Structure des Fichiers

```
TrafficCore/
├── include/
│   ├── Vehicules/
│   │   ├── EmergencyVehicle.h          # Classes véhicules d'urgence
│   │   └── EmergencyVehicleFactory.h   # Factory pour création
│   ├── TrafficLightState.h             # États des feux (State Pattern)
│   ├── EmergencyManager.h              # Gestionnaire principal
│   └── Intersection.h                  # Extension avec feux intelligents
├── src/
│   ├── vehicles/
│   │   ├── EmergencyVehicle.cpp
│   │   └── EmergencyVehicleFactory.cpp
│   ├── TrafficLightState.cpp
│   ├── EmergencyManager.cpp
│   └── Intersection.cpp                # Mise à jour avec priorités
├── demos/
│   └── emergency_demo.cpp              # Démo complète du système
├── tests/
│   └── test_6_emergency_vehicles.cpp   # Tests unitaires
└── config/
    └── emergency_config.json           # Configuration JSON
```

## 🚀 Compilation et Exécution

### Compilation
```bash
# Depuis le répertoire racine
mkdir build && cd build
cmake ..
cmake --build .
```

### Exécution
```bash
# Démo Emergency & Priority Management
./EmergencyDemo.exe

# Tests unitaires
./test_6_emergency_vehicles.exe

# Simulation originale (avec intégration)
./SmartCity.exe
```

## 🎮 Contrôles de la Démo

### Déclenchement d'Urgences
- **F1** : Appel d'ambulance (transport à l'hôpital)
- **F2** : Urgence incendie (camion de pompiers)
- **F3** : Appel police (intervention)
- **F4** : Scénario hôpital complet

### Caméra
- **1** : Mode Orbital (RTS)
- **2** : Mode Vol Libre (FPS)
- **3** : Suivi véhicule normal
- **4** : Suivi véhicule d'urgence
- **TAB** : Changer de véhicule suivi
- **R** : Reset caméra
- **C** : Mode cinématique

### Simulation
- **SPACE** : Pause/Reprendre
- **V/K** : Ajouter/Supprimer véhicule normal

## ⚙️ Configuration JSON

Le fichier `config/emergency_config.json` permet de configurer :

```json
{
  "emergency_system": {
    "auto_dispatch": false,
    "emergency_spawn_rate": 0.5,
    "stations": [
      {
        "type": "ambulance",
        "location": {"x": -200.0, "y": 0.0, "z": -200.0},
        "available_vehicles": 3,
        "response_radius": 500.0,
        "name": "Central Hospital"
      }
    ],
    "vehicle_configs": {
      "ambulance": {
        "max_speed": 22.0,
        "acceleration": 2.5,
        "priority": "critical",
        "light_color": {"r": 255, "g": 0, "b": 0, "a": 255}
      }
    }
  }
}
```

## 🧪 Tests Unitaires

Le module inclut des tests complets :

```cpp
// Exemples de tests
void testEmergencyVehicleCreation();     // Création véhicules
void testEmergencyVehicleBehavior();     // Comportement d'urgence
void testTrafficLightStates();           // États des feux
void testEmergencyManager();             // Gestionnaire principal
void testPrioritySystem();               // Système de priorités
void testEmergencyScenarios();           // Scénarios complets
```

## 🔧 Intégration avec Traffic Core

### Extension de Classes Existantes
- **Intersection** : Ajout de la gestion des feux intelligents
- **TrafficManager** : Intégration des véhicules d'urgence
- **Vehicule** : Classe de base étendue pour EmergencyVehicle

### Nouveaux Composants
- **EmergencyManager** : Gestionnaire central des urgences
- **TrafficLightState** : Machine à états pour les feux
- **EmergencyVehicleFactory** : Création standardisée des véhicules

## 📊 Fonctionnalités Avancées

### Préemption des Feux
- Détection automatique des véhicules d'urgence approchants
- Changement immédiat au vert sur leur trajet
- Coordination entre intersections multiples
- Temps de dégagement après passage

### Système de Priorités
```cpp
enum class EmergencyPriority {
    LOW = 1,      // Patrouille police
    MEDIUM = 2,   // Intervention police
    HIGH = 3,     // Camion pompiers
    CRITICAL = 4  // Ambulance
};
```

### Calcul de Trajets Optimisés
- Algorithme A* modifié pour urgences
- Évitement des zones congestionnées
- Utilisation de voies dédiées
- Recalcul dynamique en temps réel

### Visualisation 3D
- **Gyrophares** : Effets lumineux clignotants
- **Sirènes** : Indicateurs visuels et zones d'influence
- **Couleurs distinctives** : Rouge (ambulance), Bleu (police), Orange (pompiers)
- **Indicateurs d'intersection** : Signalisation de préemption

## 🎯 Scénarios de Démonstration

### 1. Transport Hospitalier
```cpp
emergencyMgr.createHospitalScenario();
// Ambulance récupère patient → Transport hôpital → Feux préemptés
```

### 2. Intervention Incendie
```cpp
emergencyMgr.triggerFireCall(location);
// Camion pompiers → Lieu incendie → Priorité absolue
```

### 3. Poursuite Police
```cpp
auto policeCar = EmergencyVehicleFactory::createPoliceCar(pos, id, HIGH);
policeCar->activateEmergencyMode();
// Poursuite haute vitesse → Priorité élevée
```

## 📈 Métriques et Statistiques

Le système suit automatiquement :
- **Temps de réponse** moyen des véhicules d'urgence
- **Nombre de missions** actives et complétées
- **Efficacité de préemption** des feux de circulation
- **Taux de réussite** des interventions

## 🔮 Extensions Futures

### Fonctionnalités Planifiées
- **IA avancée** : Prédiction des urgences
- **Coordination multi-véhicules** : Convois d'urgence
- **Intégration IoT** : Capteurs de trafic en temps réel
- **Réalité augmentée** : Visualisation des trajets d'urgence

### Intégrations Possibles
- **Module Weather** : Impact météo sur les urgences
- **Module Events** : Gestion d'événements spéciaux
- **Module Analytics** : Analyse prédictive du trafic

## 🤝 Contribution

Pour contribuer au module :
1. Respecter l'architecture existante
2. Implémenter les design patterns appropriés
3. Ajouter des tests unitaires
4. Documenter les nouvelles fonctionnalités
5. Suivre les conventions de nommage C++

## 📞 Support

Pour questions ou problèmes :
- Consulter les tests unitaires pour exemples d'usage
- Vérifier la configuration JSON
- Examiner les logs de la console pour debug
- Utiliser les outils de visualisation intégrés

---

**🎉 Le module Emergency & Priority Management est maintenant prêt pour l'intégration dans votre Smart City !**