
#ifndef EXAMPLES_VEINS_TRAFFICLIGHTRSUAPP_H_
#define EXAMPLES_VEINS_TRAFFICLIGHTRSUAPP_H_

#include "veins/modules/mobility/traci/TraCIScenarioManager.h"
#include "veins/modules/application/ieee80211p/DemoBaseApplLayer.h"
#include "veins/modules/mobility/traci/TraCICommandInterface.h"

namespace Veins{
class TrafficLightRsuApp : public DemoBaseApplLayer {
public:
    TrafficLightRsuApp();
    virtual ~TrafficLightRsuApp();
protected:
    virtual void initialize(int stage);
    virtual void onWSM(WaveShortMessage* wsm);
    virtual void onWSA(WaveServiceAdvertisment* wsa);
    virtual void onBSM(BasicSafetyMessage * bsm);
    virtual void handleSelfMsg(cMessage* msg);

    TraCIScenarioManager* manager;
    std::string trafficLightId;

    cMessage* initMsg;
    cMessage* phaseMsg;

};
}

#endif /* EXAMPLES_VEINS_TRAFFICLIGHTRSUAPP_H_ */
