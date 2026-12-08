ASSIGNMENT 7 - NETWORK ROUTING
Dijkstra and Bellman-Ford | C | TCP sockets | Ubuntu/Linux
========================================================

CONTENTS
01_Dijkstra/sender.c, receiver.c, Example_Output.txt
02_Bellman_Ford/sender.c, receiver.c, Example_Output.txt

HOW TO RUN
Extract this ZIP. Open two terminals in the same algorithm folder.
Terminal 1 (start first):
    gcc receiver.c -o receiver
    ./receiver
Terminal 2:
    gcc sender.c -o sender
    ./sender

No additional libraries or -lm are needed. The receiver listens on localhost
(127.0.0.1). Dijkstra uses TCP port 9201; Bellman-Ford uses TCP port 9202.
Restart both programs for each new test. If a port is occupied, choose a free
port and change PORT in both source files before recompiling.

INPUT FORMAT
Enter vertex count, edge count, edge triples (source destination weight),
and source vertex. Nodes are numbered 0 to V-1 and displayed as A to Z.
Edges are DIRECTED; for an undirected link enter both directions separately
and count both edges in E. Input limits: 1-26 nodes, 0-676 directed edges,
integer weights between -1000000 and +1000000. Dijkstra rejects negative
weights. Parallel edges and self-loops are permitted. Invalid input exits;
restart the sender to try again. An already waiting receiver can still be
used when the sender rejects input before connecting.

RECOMMENDED DEMO (BOTH ALGORITHMS)
Paste the following into the sender:
6
9
0 1 4
0 2 2
2 1 1
1 3 5
2 3 8
2 4 10
3 4 2
3 5 6
4 5 3
0

Expected final distances: A=0, B=3, C=2, D=8, E=10, F=13.
Dijkstra selection order: A -> C -> B -> D -> E -> F.
Bellman-Ford runs 5 levels plus one negative-cycle check.
The shortest path to F is A -> C -> B -> D -> E -> F, cost 13.

NEGATIVE EDGE (Dijkstra rejects; Bellman-Ford returns 0,4,2)
3
3
0 1 4
0 2 5
1 2 -2
0

NEGATIVE CYCLE (Bellman-Ford detects cycle B -> C -> B, weight -2)
3
3
0 1 1
1 2 -3
2 1 1
0

DESIGN NOTES
The sender collects the graph and sends it over a real TCP connection.
The receiver computes and prints the complete step-by-step output. Each
integer is transmitted in network byte order; weights are offset by MAXW
on the wire and restored at the receiver. send_int and recv_int handle
partial TCP writes/reads. "Graph sent" means the socket send operations
succeeded, not that the receiver has completed the algorithm.

Dijkstra selects the minimum-cost unvisited node, relaxes outgoing edges,
and prints the visited list, every distance table and the final routing
paths/next hops. Ties in selecting a node are resolved alphabetically;
equal-cost alternatives retain the earlier recorded path. Unreachable
vertices remain INF and are not selected.

Bellman-Ford uses synchronous (previous-level) relaxation rather than
in-place updates. Level k therefore represents shortest distances using
at most k edges. Every V-1 level is printed, even if distances stabilize
earlier. One extra level checks for reachable negative cycles. If detected,
a negative cycle witness and weight are printed and the final routing
table is omitted. Paths are reconstructed using level-specific edge
choices. INF means INFINITY (no known path). The exact choice of path can
vary for equal-cost alternatives. These are single-source algorithms,
not distributed RIP or OSPF protocol implementations.

No pow, log2, strlen, strcpy, memset or other unnecessary mathematical or
string helpers are used. Essential input/output and operating-system socket
functions remain. The two source files in each folder are standalone.

WIRESHARK (optional): capture on lo (loopback). Use display filter
    tcp.port == 9201
or  tcp.port == 9202
The graph travels in the TCP byte stream; per-step calculations occur
locally on the receiver, not as separate routing update packets.

VERIFICATION
All four files compiled with gcc -std=c11 -Wall -Wextra -Werror.
113 actual localhost sender/receiver sessions passed: 10 sample cases,
100 randomized graphs, and 3 additional boundary cases. Tests compared
shortest costs and paths to an independent reference, checked negative
cycle detection, and checked the complete six-node iteration tables.
Example_Output.txt contains actual captured outputs from five examples per
algorithm. Input was redirected in the tests, so the sender's input values
are listed separately and are not echoed beside its prompts.
