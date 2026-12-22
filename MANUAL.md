# Inspecting and reproducing the V2X study

The CSV analysis below was tested against commit `698311c6b605dbded5f74e81468bba373049e4e3`. The simulator instructions come from inspection of that snapshot. A clean simulator build and a fresh run of both policies remain unverified.

## 1. Audit the original exports

From the repository root, run the following with Python 3.9+ and its standard library.

```sh
python3 tools/audit_tripinfo.py
```

To review a separate set of identically named exports, pass the folder as the first argument. Pass a second argument pointing to a directory of route XML files to also check departure schedules. With no arguments both checks use the repository folders. The script writes to standard output and leaves source files intact. For a fresh report, redirect to a new file and compare with [the archived report](docs/tripinfo-audit.md).

Each semicolon-delimited row represents one trip ID. The script rejects duplicate IDs within a file. It includes unfinished trips (arrival −1) and reports their counts. Percent differences use 100 × (1 − adaptive mean / fixed mean), calculated before rounding. Vehicle reports use a different speed threshold from SUMO's waiting-time metric.

- `new_nv2x_` and `new_v2x_` denote fixed and adaptive exports, respectively.
- `new_v2x_high_+100.csv` is the positive demand variant. `new_v2x_high_100.csv` belongs to the range experiment. Keep them separate.
- The paper tested 100, 300, 500, 700 and 1,000 metres. Four exports carry explicit numeric range suffixes. Confirm the unsuffixed run's range from a run log before assigning it to 300 m.

## 2. Interpret the discrepancy

Demand was varied deliberately. The route XML sets the planned departures over an hour. The vehicle limit controls how many can be on the network at once. The two settings answer different questions.

Each fixed/adaptive pair matches the same candidate schedule by trip ID and planned departure. For example, both low−100 exports match map.rou.xml, which schedules 778 vehicles. The fixed file has 778 records and the adaptive file has 130. The other 648 IDs have no observations in the latter. Assigning them zero waiting time would bias the comparison.

In all six signed demand pairs, fixed-time runs peak at 87–200 simultaneous trips while adaptive runs peak at 10. Mean departure delays in those adaptive exports are 1,378–1,547 seconds, compared with less than one second for each fixed-time counterpart. The [SUMO configuration](examples/veins/map.sumo.cfg) sets `max-num-vehicles` to 10. This is consistent with the pattern, but the archived CSVs do not establish which settings generated each run.

SUMO [delays insertion when a vehicle limit is reached](https://sumo.dlr.de/docs/sumo.html). Its [trip records](https://sumo.dlr.de/docs/Simulation/Output/TripInfo.html) distinguish delay before departure from waiting after entry. A low waiting time can therefore coexist with long delays outside the network. Vehicles that never enter may be absent from the exports altogether.

The high-demand mean in Section V.A of the paper also lies outside its stated range. The unsuffixed high pair gives an 88.31% difference, below both signed variants. That observation helps identify what to check but cannot establish a corrected published range. Preserve the original exports while investigating.

## 3. Prepare an isolated simulation

1. Work in a disposable copy. The original manual lists OMNeT++ 5.6.2 and SUMO 1.8.0 as tested. It mentions Veins 5.1, but [the bundled header](src/veins/veins.h) identifies Veins 5.2.0. Start with the bundled sources to retain the custom applications.
2. Import the project into OMNeT++ and build it. Use [examples/veins](examples/veins/) as the scenario working directory. Its [run script](examples/veins/run) expects the repository's bin directory two levels above. The [scenario](examples/veins/RSUExampleScenario.ned) declares six roadside units.
3. Inspect [the launch file](examples/veins/erlangen.launchd.xml). It copies map.net.xml, map.rou.xml, buildings.poly.xml and map.sumo.cfg. For each run, copy the intended route input to map.rou.xml in the disposable copy. Record its original name and vehicle count. The checked-in active file contains 778 vehicles.
4. Replace the machine-specific Windows tripinfo-output path in the working copy with a unique absolute path in an existing writable directory. Keep unfinished-trip output enabled for comparison. Record the vehicle cap explicitly. To test unrestricted demand, remove the cap in both working copies and retain the originals.
5. Start [veins_launchd](bin/veins_launchd) with SUMO on PATH. The manager expects localhost port 9999. In OMNeT++, select [omnetpp.ini](examples/veins/omnetpp.ini) and the Default configuration. Check that the output is created and record the actual configuration. The checked-in settings use 3,600 seconds and seed 42 for SUMO and the manager.
6. For range studies, inspect both maxInterfDist in the INI and the distance check in [the RSU application](src/veins/modules/application/traci/TraCIDemoRSU11p.cc). Both currently use 1,000 m. Radio reception also depends on propagation and receiver settings. Changing transmit power alone does not establish an exact range.

## 4. Before comparing policies

The named INI configurations adjust beaconing and channel switching. They do not identify a fixed-time baseline. Recover the original fixed-time signal plan and launch settings before claiming replication. Confirm the same route file, vehicle cap, signal plan for the baseline, horizon, seed, routing and output policy for each comparison. Log requested demand, inserted trips, completed trips, unfinished trips, departure delay and waiting time separately.

Check two application details before relying on the nominal timing rules. In [the vehicle sender](src/veins/modules/application/traci/TraCIDemo11p.cc), the repeat counter increases during stops and is not visibly reset in the movement branch. In [the RSU](src/veins/modules/application/traci/TraCIDemoRSU11p.cc), duplicate IDs return before the stored wait is refreshed. Test a vehicle stopping twice and one waiting longer than 90 seconds across reset windows. Keep any experimental fixes in a separate branch.
