#include <map>
#include <set>
#include <cmath>
#include "veins/modules/mobility/traci/TraCICommandInterface.h"
#include "veins/modules/mobility/traci/TraCIScenarioManager.h"
#include "veins/modules/application/traci/TraCIDemoRSU11p.h"
#include "veins/modules/application/traci/TraCIDemo11pMessage_m.h"

std::map<std::string, std::map<std::string, int>> rsuVehicleCount;
std::map<std::string, std::set<std::string>> countedVehicles;
std::map<std::string, simtime_t> lastUpdateTime;
std::map<std::string, double> pendingPhaseDuration;
std::map<std::string, bool> isTrafficLightUpdating;
std::map<std::string, std::map<std::string, std::vector<double>>> rsuLaneWaitTimes;

veins::TraCIScenarioManager* manager;
veins::TraCICommandInterface* traci;

using namespace veins;
Define_Module(veins::TraCIDemoRSU11p);

void TraCIDemoRSU11p::initialize(int stage) {
    DemoBaseApplLayer::initialize(stage);
    if (stage == 0) {
        scheduleAt(simTime() + 1, new cMessage("InitTraCI", 77));
        rsuToTrafficLight = {
            {"rsu[0]", "light1"},
            {"rsu[1]", "light3"},
            {"rsu[2]", "light2"},
            {"rsu[3]", "light5"},
            {"rsu[4]", "light4"},
            {"rsu[5]", "light7"},
        };
        scheduleAt(simTime() + 60, new cMessage("PeriodicClear", 66));
    }
}

void TraCIDemoRSU11p::handleSelfMsg(cMessage* msg) {
    if (msg->getKind() == 77) { // Initialize TraCI
        manager = TraCIScenarioManagerAccess().get();
        traci = manager->getCommandInterface();
    }
    else if (msg->getKind() == 88) { // Apply pending duration
        std::string myRsuId = findHost()->getFullName();
        if (pendingPhaseDuration.count(myRsuId)) {
            double duration = pendingPhaseDuration[myRsuId];
            if (duration > 0) {
                try {
                    std::string trafficLightId = rsuToTrafficLight[myRsuId];
                    traci->trafficlight(trafficLightId).setPhaseDuration(duration);
                    EV_INFO << "Set phase duration to " << duration << "s for " << trafficLightId << endl;
                } catch (std::exception& e) {
                    EV_ERROR << "Exception setting duration: " << e.what() << endl;
                }
            }
            pendingPhaseDuration.erase(myRsuId);
        }
    }
    else if (msg->getKind() == 99) { // Cooldown end
        std::string trafficLightId = msg->par("trafficLightId").stringValue();
        isTrafficLightUpdating[trafficLightId] = false;
        EV_INFO << "Cooldown ended for " << trafficLightId << ". Ready for next update." << endl;
    }
    else if (msg->getKind() == 66) { // Periodic clear
        for (auto& entry : rsuToTrafficLight) {
            std::string rsuId = entry.first;
            rsuVehicleCount[rsuId].clear();
            countedVehicles[rsuId].clear();
            rsuLaneWaitTimes[rsuId].clear();
        }
        scheduleAt(simTime() + 60, msg); // Reschedule
        return;
    }
    delete msg;
}

void TraCIDemoRSU11p::updateVehicleCount(const std::string& rsuId, const std::string& vehicleId, double posX, double posY, double waitingTime) {
    if (countedVehicles[rsuId].count(vehicleId)) return;

    try {
        BaseMobility* rsuMobility = check_and_cast<BaseMobility*>(getParentModule()->getSubmodule("mobility"));
        Coord rsuPos = rsuMobility->getPositionAt(simTime());

        double deltaX = fabs(posX - rsuPos.x);
        double deltaY = fabs(posY - rsuPos.y);
        std::string direction = (deltaX > deltaY) ? ((posX > rsuPos.x) ? "east" : "west")
                                                  : ((posY < rsuPos.y) ? "north" : "south");

        rsuVehicleCount[rsuId][direction]++;
        countedVehicles[rsuId].insert(vehicleId);
        rsuLaneWaitTimes[rsuId][direction].push_back(waitingTime);

        EV_INFO << "RSU " << rsuId << " updated count: N=" << rsuVehicleCount[rsuId]["north"]
                << ", S=" << rsuVehicleCount[rsuId]["south"]
                << ", E=" << rsuVehicleCount[rsuId]["east"]
                << ", W=" << rsuVehicleCount[rsuId]["west"] << endl;
    } catch (std::exception& e) {
        EV_ERROR << "updateVehicleCount error: " << e.what() << endl;
    }
}

void TraCIDemoRSU11p::onWSM(BaseFrame1609_4* frame) {
    auto* wsm = dynamic_cast<TraCIDemo11pMessage*>(frame);
    if (!wsm) return;

    std::string carId = wsm->getCarId();
    double posX = wsm->getPosX(), posY = wsm->getPosY(), waitTime = wsm->getWaitingTime();
    std::string myRsuId = findHost()->getFullName();

    BaseMobility* rsuMobility = check_and_cast<BaseMobility*>(getParentModule()->getSubmodule("mobility"));
    Coord rsuPos = rsuMobility->getPositionAt(simTime());
    Coord vehiclePos(posX, posY);
    double distance = vehiclePos.distance(rsuPos);

    if (distance <= 1000) {
        updateVehicleCount(myRsuId, carId, posX, posY, waitTime);
        updateTrafficLight(myRsuId);
    }
}

void TraCIDemoRSU11p::updateTrafficLight(const std::string& rsuId) {
    if (rsuToTrafficLight.find(rsuId) == rsuToTrafficLight.end()) return;
    std::string trafficLightId = rsuToTrafficLight[rsuId];

    if (isTrafficLightUpdating[trafficLightId]) return;

    std::string prioritizedLane;
    for (const auto& lane : rsuLaneWaitTimes[rsuId]) {
        for (double wait : lane.second) {
            if (wait > 90.0) {
                prioritizedLane = lane.first;
                break;
            }
        }
        if (!prioritizedLane.empty()) break;
    }

    int ns = rsuVehicleCount[rsuId]["north"] + rsuVehicleCount[rsuId]["south"];
    int ew = rsuVehicleCount[rsuId]["east"] + rsuVehicleCount[rsuId]["west"];
    int vehicleCount;
    int32_t targetPhase = 0;

    if (!prioritizedLane.empty()) {
        if (prioritizedLane == "east" || prioritizedLane == "west") {
            vehicleCount = std::max(rsuVehicleCount[rsuId]["east"], rsuVehicleCount[rsuId]["west"]);
            targetPhase = 0;
        } else {
            vehicleCount = std::max(rsuVehicleCount[rsuId]["north"], rsuVehicleCount[rsuId]["south"]);
            targetPhase = 2;
        }
    } else {
        if (ns >= ew) {
            vehicleCount = std::max(rsuVehicleCount[rsuId]["north"], rsuVehicleCount[rsuId]["south"]);
            targetPhase = 2;
        } else {
            vehicleCount = std::max(rsuVehicleCount[rsuId]["east"], rsuVehicleCount[rsuId]["west"]);
            targetPhase = 0;
        }
    }

    double duration = (vehicleCount < 4) ? 4.0 : (vehicleCount > 30) ? 30.0 : vehicleCount;

    try {
        int32_t currentPhase = traci->trafficlight(trafficLightId).getCurrentPhaseIndex();
        if (currentPhase == 1) {
            currentPhase = 2;
            traci->trafficlight(trafficLightId).setPhaseIndex(2);
        } else if (currentPhase == 3) {
            currentPhase = 0;
            traci->trafficlight(trafficLightId).setPhaseIndex(0);
        }

        if (currentPhase == targetPhase) {
            pendingPhaseDuration[rsuId] = duration;
            scheduleAt(simTime(), new cMessage("CheckTrafficLight", 88));
        } else {
            traci->trafficlight(trafficLightId).setPhaseIndex(targetPhase);
            pendingPhaseDuration[rsuId] = duration;
            scheduleAt(simTime() + 5, new cMessage("CheckTrafficLight", 88)); // delay before applying duration
        }

        isTrafficLightUpdating[trafficLightId] = true;
        auto* cooldown = new cMessage("CooldownEnd", 99);
        cooldown->addPar("trafficLightId") = trafficLightId.c_str();
        scheduleAt(simTime() + duration + 5, cooldown); // added buffer for transitional phase

        EV_INFO << "Switched to phase " << targetPhase << " for " << trafficLightId << " with duration " << duration << "s" << endl;
        lastUpdateTime[trafficLightId] = simTime();
    } catch (std::exception& e) {
    }
}

void TraCIDemoRSU11p::onWSA(DemoServiceAdvertisment* wsa) {
    if (wsa->getPsid() == 42) {
        mac->changeServiceChannel(static_cast<Channel>(wsa->getTargetChannel()));
    }
}
