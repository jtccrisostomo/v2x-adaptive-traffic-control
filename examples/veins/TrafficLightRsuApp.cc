//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with this program.  If not, see http://www.gnu.org/licenses/.
// 

#include "TrafficLightRsuApp.h"

TrafficLightRsuApp::TrafficLightRsuApp() {
    // TODO Auto-generated constructor stub

}

TrafficLightRsuApp::~TrafficLightRsuApp() {
    // TODO Auto-generated destructor stub
}

void TrafficLightRsuApp::handleSelfMsg(cMessage* msg) {
    BaseWaveApplLayer::handleSelfMsg(msg);
    switch (msg->getKind()) {
        case 77:
            manager = TraCIScenarioManagerAccess().get();
            traci = manager->getCommandInterface();
            switch (myId) {
                case 7: // first traffic light
                    trafficLightId = "light2";
                    traci->trafficlight(trafficLightId).setProgram("program2");
                    break;
                case 8: // second traffic light
                    trafficLightId = "light1";
                    traci->trafficlight(trafficLightId).setProgram("program2");
                    break;
                default:
                    assert(0); // something wrong, it's not a traffic light, crash the program
                    break;
            }
            break;
        case 88:
            traci->trafficlight(trafficLightId).setProgram("program2");
            break;
        default:
            assert(0);
            break;
    }
}
