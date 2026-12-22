# V2X adaptive traffic signals at UP Diliman

How should an intersection allocate green time when vehicles can report where they are and how long they have waited? This undergraduate research project compares fixed-time signals with an adaptive C++ controller on a simulated road network at the University of the Philippines Diliman.

[Published paper](https://doi.org/10.1109/ISMAC65024.2025.11175982) · [Controller](src/veins/modules/application/traci/TraCIDemoRSU11p.cc) · [Setup and replication](MANUAL.md) · [Trip data audit](docs/tripinfo-audit.md)

## From vehicle reports to signal timing

SUMO models traffic on a map derived from OpenStreetMap. OMNeT++ models wireless communication. Veins links the two simulations through TraCI.

1. The [vehicle application](src/veins/modules/application/traci/TraCIDemo11p.cc) sends an ID, position and waiting time when a vehicle slows below 1 m/s. A three-second threshold controls repeat reports.
2. Each roadside unit groups vehicles by their position relative to the intersection. It counts a vehicle ID once per counting window. The controller normally selects the busier axis and checks for recorded waits above 90 seconds to override that choice.
3. The larger directional count on the selected axis determines green time, bounded between 4 and 30 seconds. The controller sends phase commands through TraCI.

**Why use a timer?** In early trials a phase change cleared the counts before some waiting vehicles could report again. The published design clears the counts every 60 seconds independently of phase changes. The resulting counts describe vehicles observed during a window, so they can differ from the instantaneous queue.

## What the archived data shows

The three unsuffixed pairs have matching trip IDs. These figures are arithmetic means of recorded on-road waiting times, including unfinished trips. They describe individual archived scenarios, not averages across demand variants or predictions for real intersections.

| Demand | Trips per file | Fixed time | Adaptive |
|---|---:|---:|---:|
| Low | 887 | 38.95 s | 3.42 s |
| Medium | 1,208 | 40.96 s | 4.15 s |
| High | 1,466 | 47.33 s | 5.53 s |

**Comparability matters.** In the six signed demand variants, the adaptive files contain far fewer trips and much longer delays before vehicles enter the network. Pooling them with the three pairs above could make the on-road improvement look larger. The [audit](docs/tripinfo-audit.md) lists all 22 exports and withholds comparisons for mismatched ID sets. The [replication notes](MANUAL.md) explain the vehicle limit and the remaining checks.

## Explore the project

- [Scenario](examples/veins/) · Start with [omnetpp.ini](examples/veins/omnetpp.ini), which selects the live application classes. The [second scenario folder](SIMULATION%20FILES/) contains copies of the scenario inputs.
- [Trip records](CSV%20OUTPUT%20FILES/) · Inspect SUMO trip data without installing the simulators.
- [Analysis script](tools/audit_tripinfo.py) · Run `python3 tools/audit_tripinfo.py` from the repository root with Python 3.9 or later. It reads CSVs and prints Markdown.

## Publication

John Carlo Crisostomo and Jaybie De Guzman. [Exploring the Potential of Vehicle-to-Everything (V2X) Technology for Smarter Traffic Management in the Philippines](https://doi.org/10.1109/ISMAC65024.2025.11175982). International Symposium on Multimedia and Communications Technology (ISMAC), 2025.

ECE 199 · Smart Systems Laboratory, Electrical and Electronics Engineering Institute, University of the Philippines Diliman. See [COPYING](COPYING) for the repository licence.
