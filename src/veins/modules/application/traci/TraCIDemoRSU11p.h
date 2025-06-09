//
// Copyright (C) 2016 David Eckhoff <david.eckhoff@fau.de>
//
// Documentation for these modules is at http://veins.car2x.org/
//
// SPDX-License-Identifier: GPL-2.0-or-later
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software
// Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
//

#pragma once

#include <map>
#include <string>

#include "veins/modules/mobility/traci/TraCICommandInterface.h"
#include "veins/modules/mobility/traci/TraCIScenarioManager.h"
#include "veins/modules/application/ieee80211p/DemoBaseApplLayer.h"

namespace veins {

/**
 * Small RSU Demo using 11p
 */
class VEINS_API TraCIDemoRSU11p : public DemoBaseApplLayer {
protected:
    void initialize(int stage) override;
    std::map<std::string, int> vehicleCount; // Store vehicle counts per lane
    void updateTrafficLight(const std::string& trafficLightId);
    void updateVehicleCount(const std::string& rsuId, const std::string& vehicleId, double posX, double posY, double waitingTime);
    std::map<std::string, int> laneVehicleCount;
    std::string trafficLightId;
    std::map<std::string, simtime_t> lastUpdateTime;
    std::map<std::string, std::string> rsuToTrafficLight; // RSU to Traffic Light mapping
    std::map<std::string, std::map<std::string, std::vector<double>>> rsuLaneWaitTimes;

    TraCIScenarioManager* manager;
    TraCICommandInterface* traci;
    void onWSM(BaseFrame1609_4* wsm) override;
    void onWSA(DemoServiceAdvertisment* wsa) override;
    virtual void handleSelfMsg(cMessage* msg) override;
};

} // namespace veins
