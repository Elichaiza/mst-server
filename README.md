# MST Server

A multithreaded C++ server. Many clients can connect at once, build graphs over the network, and get the cheapest set of connections between all the points (the minimum spanning tree).

**Built with:** C++17 · TCP sockets · Multithreading · Linux · Make · GitHub Actions

**What I did**

- Built a TCP server that handles several clients at the same time and shares data between them safely
- Implemented two concurrency designs, Leader-Follower and Pipeline, that can be swapped with one flag
- Implemented two graph algorithms, Prim and Kruskal
- Tested the whole server over a real connection, and checked it for data races and memory errors

*Final project of the Operating Systems course, Ariel University. Built with Claude as a coding assistant.*

## Example

```
> MST 1 Prim
MST total weight: 6
Longest distance: 6
Average distance: 3.33333
Shortest distance: 1
```

## How it works

A separate thread reads each client's commands and hands the work to worker threads. This way, one slow request does not stop the server from accepting other clients.

```mermaid
flowchart TD
    C["Clients"] -->|TCP| S["Server: one reading thread per client"]
    S --> L["Leader-Follower: 4 threads, one queue"]
    S --> P["Pipeline: a thread and a queue per stage"]
    L --> G[("Shared graphs, guarded by a mutex")]
    P --> G
    G --> A["Prim / Kruskal"]
```

| | Leader-Follower (`-l`) | Pipeline (`-p`) |
|---|---|---|
| Idea | 4 equal threads that take turns | One thread for each kind of work |
| Strength | Any free thread can run any command | Each stage does one job, in order |
| Weakness | Commands may finish out of order | A busy stage becomes the bottleneck |

## Run it

You need Linux, a C++17 compiler and `make`.

```sh
make
./build/mst-server -l    # or -p for Pipeline
```

From another terminal, run `nc localhost 8080` and type:

```
new_graph 1 4
add_edge 1 0 1 1
add_edge 1 1 2 2
add_edge 1 2 3 3
add_edge 1 0 3 9
MST 1 Prim
```

| Command | What it does |
|---|---|
| `new_graph <id> <vertices>` | Creates a graph with 1 to 500 vertices, numbered from 0 |
| `add_edge <id> <u> <v> <weight>` | Adds an undirected edge |
| `remove_edge <id> <u> <v>` | Removes an edge |
| `print_graph <id>` | Prints the graph |
| `MST <id> <Prim\|Kruskal>` | Finds the tree, and the longest, average and shortest distance along it |

## Technical details

**Main parts**

| Part | Role |
|---|---|
| `Server` | Accepts clients, splits the TCP stream into commands, shuts down cleanly |
| `TaskHandler` | The interface both concurrency designs implement (Strategy) |
| `ActiveObject` | A thread with its own task queue; every pipeline stage is built on one |
| `MSTFactory` | Creates an algorithm by its name (Factory) |
| `PrimMST`, `KruskalMST` | Prim with a priority queue, Kruskal with a disjoint set |

**Tests**

```sh
make test       # unit tests, and end-to-end tests of both designs over TCP
make tsan       # the same tests under ThreadSanitizer (data races)
make memcheck   # the same tests under Valgrind (memory errors)
```

They cover invalid input, commands split across packets, and 8 clients working at once.

**Limits**

- A client should wait for each answer before it sends the next command.
- One lock covers all graphs, so two MST requests never run at the same moment. A lock per graph would fix this.
- Graphs are kept in memory only, and there is no authentication.
