# Network Routing Simulator

This project simulates two fundamental routing algorithms used in computer networks — **Distance Vector Routing (DVR)** and **Link State Routing (LSR)** — using C++. The program reads an adjacency matrix from an input file and outputs the computed routing tables for each node in the network.

It serves as a practical tool to understand how routing decisions evolve in a network and how each node independently learns to forward packets based on cost-efficient paths.

## Routing Algorithms Simulated

### Distance Vector Routing (DVR)

- Based on the **Bellman-Ford algorithm**, each node maintains a vector (table) of the shortest known distances to all other nodes.
- Nodes periodically exchange their distance vectors with directly connected neighbors.
- If a node finds a shorter path via a neighbor, it updates its own table accordingly.
- This simulation iteratively updates the distance tables until no further updates occur (i.e., convergence).
- At each iteration, routing tables are printed for all nodes.

### Link State Routing (LSR)

- Based on **Dijkstra’s algorithm**, each node computes the shortest path to every other node by knowing the full network topology (i.e., link states of all nodes).
- Each node builds a complete map of the network and independently calculates its shortest paths.
- The program simulates this by running Dijkstra’s algorithm from each node and printing the resulting routing table.
- The "Next Hop" is computed by tracing back the first step on the shortest path from source to destination.

## Input Format

The input file must contain:

1. The number of nodes `n` (an integer) on the first line.
2. An `n x n` adjacency matrix representing the cost of direct links between nodes.
   - Use `9999` to represent no direct connection (infinity).

### Example: `input1.txt`
```
4
0 1 3 9999
1 0 1 4
3 1 0 2
9999 4 2 0
```

## Instructions to run
### Compilation
A `Makefile` is provided to compile the program easily. Simply run:
```
make
```

This will compile the `routing_sim.cpp` source file and create an executable named `routing_sim`.

### Execution
To run the simulator, use:
```
./routing_sim input1.txt
```

Replace `input1.txt` with your desired input file.

## Output
The program produces routing tables for each algorithm:
1. ***Distance Vector Routing Simulation***
- Shows routing tables at each iteration.
- Highlights how the tables evolve until convergence.
2. ***Link State Routing Simulation***
- Displays the final routing table for each node based on Dijkstra’s computation.

Each routing table includes:
- Destination Node
- Total Cost to reach it
- Next Hop from the current node

## Collaborators
- Nimmala Rithika Redddy - 220716
- Sanapala Jaswanth - 220955