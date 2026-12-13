# Chapter 5: The Network Layer: Control Plane

## Overview

This chapter covers the network layer's control plane: the network-wide logic that decides which end-to-end paths datagrams follow and how network-layer devices and services are configured and managed. It presents the two classic least-cost routing algorithms (link-state with Dijkstra, distance-vector with Bellman-Ford) and shows how they are used in OSPF, for routing inside an autonomous system, and BGP, the inter-AS protocol that glues the Internet together. It then contrasts this traditional per-router approach with the SDN control plane, where a logically centralized controller programs switch flow tables via OpenFlow. The chapter ends with operational tools: ICMP for error reporting and diagnostics, and network management with SNMP/MIB and NETCONF/YANG. Together these explain how forwarding tables actually get populated in a real network.

## 5.1 Introduction

Forwarding tables (destination-based) and flow tables (generalized match-plus-action) link the data plane and the control plane. This chapter asks how those tables are computed, maintained, and installed. There are two approaches:

- Per-router control: every router runs a routing algorithm and contains both forwarding and routing functions. Routing components in different routers exchange messages to compute each router's table. This is the Internet's traditional approach; OSPF and BGP work this way.
- Logically centralized control: a separate, usually remote, controller computes tables and distributes them. Each router runs a minimal control agent (CA) that talks only to the controller and does what it is told. CAs do not interact with each other or compute tables, which is the key difference from per-router control.
- "Logically centralized" means the service behaves like a single point of control, even though it is typically implemented on several servers for fault tolerance and scalability.
- Centralized SDN control is used in practice in Google's B4 inter-datacenter WAN, Microsoft's SWAN, large ISPs, and 4G/5G cellular networks.

## 5.2 Routing Algorithms

A routing algorithm finds a good path (route) from sender to receiver through the network of routers. "Good" usually means least cost, though policy constraints also matter in practice.

### Graph model and classification

- The network is a graph $G = (N, E)$. Nodes are routers and edges are links, each with a cost $c(x,y)$ (reflecting length, speed, or money). If $(x,y) \notin E$, $c(x,y) = \infty$. Links are assumed undirected, so $c(x,y) = c(y,x)$.
- The cost of a path $(x_1, \ldots, x_p)$ is $\sum_{i=1}^{p-1} c(x_i, x_{i+1})$. The goal is a least-cost path. If all costs are equal, this is the shortest (fewest-hop) path.

| Dimension | Options | Notes |
|---|---|---|
| Information | Centralized (global) vs decentralized | Global algorithms know all topology and link costs (link-state). Decentralized ones start with local link costs and iterate with neighbors (distance-vector). |
| Time behavior | Static vs dynamic | Dynamic algorithms react to load or topology changes but are more prone to loops and oscillation. |
| Load | Load-sensitive vs load-insensitive | RIP, OSPF, and BGP are load-insensitive; early ARPAnet load-sensitive routing caused problems. |

A "centralized" algorithm can still run in every router (as in OSPF); what defines it is complete information.

### 5.2.1 The Link-State (LS) Routing Algorithm

- Each node broadcasts link-state packets containing its attached links and their costs. Afterwards every node has the same complete map and can compute the same least-cost paths.
- The algorithm is Dijkstra's algorithm, which computes least-cost paths from one source $u$ to all nodes. After $k$ iterations, the least-cost paths to the $k$ cheapest destinations are known.

Notation: $D(v)$ is the current least-cost estimate from $u$ to $v$; $p(v)$ is $v$'s predecessor on that path; $N'$ is the set of nodes whose least-cost path is final.

```text
Initialization:
    N' = {u}
    for each node v:
        D(v) = c(u,v) if v is a neighbor of u, else infinity

Repeat until N' == N:
    choose w not in N' with minimum D(w)
    add w to N'
    for each neighbor v of w not in N':
        D(v) = min( D(v), D(w) + c(w,v) )   // update p(v) = w if improved
```

- The update says the best known cost to $v$ is either its old value or the final cost to $w$ plus the link $w \to v$.
- When done, predecessor pointers give the full path to each destination; the forwarding table stores only the next hop for each destination.
- Complexity: with $n$ nodes, the scans total $n(n+1)/2$, so $O(n^2)$ worst case. A heap makes finding the minimum logarithmic and reduces this.

Oscillation problem:

- If link cost equals the traffic load it carries, routes can oscillate. In a ring where several nodes send to $w$, all nodes move to the currently cheap direction after one LS run, making it expensive, and then move back on the next run.
- This applies to any algorithm with congestion- or delay-based costs.
- Making costs load-independent avoids it but defeats congestion avoidance. A better fix is to keep routers from running the algorithm simultaneously. Since routers tend to self-synchronize, each should randomize when it sends link advertisements.

### 5.2.2 The Distance-Vector (DV) Routing Algorithm

DV is distributed (nodes exchange information only with neighbors), iterative (runs until no more exchanges), asynchronous (no lockstep), and self-terminating (no explicit stop signal).

The Bellman-Ford equation relates least costs, where $d_x(y)$ is the least cost from $x$ to $y$ and the minimum is over $x$'s neighbors $v$:

$$d_x(y) = \min_v \{\, c(x,v) + d_v(y) \,\}$$

- Any path from $x$ first goes to some neighbor $v$ and should then follow $v$'s best path.
- Example check: $d_u(z) = \min\{2+5,\; 5+3,\; 1+3\} = 4$, matching Dijkstra on the same graph.
- The minimizing neighbor $v^*$ is the next hop for $y$ in $x$'s forwarding table.

Each node $x$ keeps the cost $c(x,v)$ to each neighbor, its own distance vector $\mathbf{D}_x = [D_x(y) : y \in N]$, and the latest distance vector of each neighbor. On receiving a vector or seeing a local link-cost change, it recomputes

$$D_x(y) \leftarrow \min_v \{\, c(x,v) + D_v(y) \,\} \quad \forall y \in N$$

and sends its vector to all neighbors if anything changed. With continued asynchronous exchanges, $D_x(y)$ converges to $d_x(y)$.

```text
Initialization:
    D_x(y) = c(x,y) for all y          // infinity if not a neighbor
    neighbor vectors unknown
    send D_x to all neighbors

Loop forever:
    wait for a local link-cost change or a vector from a neighbor
    for each y: D_x(y) = min over v of c(x,v) + D_v(y); note next hop
    if D_x changed: send D_x to all neighbors
```

- When no updates are being sent, the network is quiescent until the next link-cost change.
- DV-style algorithms are used in RIP, BGP, ISO IDRP, Novell IPX, and the original ARPAnet.

Link-cost changes:

- Good news travels fast: a cost decrease propagates and the network settles in a couple of iterations.
- Bad news travels slowly. With $c(y,x)$ rising from 4 to 60, $c(z,x) = 50$, $c(y,z) = 1$: y still believes z reaches x at cost 5, so it computes $D_y(x) = \min\{60, 1+5\} = 6$ and routes via z, while z routes via y. That is a routing loop.
- y and z then raise their estimates step by step (6, 7, 8, ...) for 44 exchanges until z prefers its direct link. With costs like 10,000 this would take much longer. This is the count-to-infinity problem.

Poisoned reverse:

- If z routes to x via y, z advertises $D_z(x) = \infty$ to y, so y never routes to x through z.
- In the example, y keeps its direct link (cost 60), z switches to its direct link (50), and y then settles on 51 via z while poisoning its own advertisement back to z.
- It only prevents loops between two neighbors; loops of three or more nodes are not detected, so count-to-infinity is not solved in general.

### Comparison of LS and DV

In DV a node talks only to neighbors but reports costs to all destinations; in LS a node broadcasts to all nodes but reports only its own link costs.

| Property | Link-state (LS) | Distance-vector (DV) |
|---|---|---|
| Information | Global topology and link costs | Own link costs plus neighbors' vectors |
| Message complexity | $O(\lvert N\rvert \lvert E\rvert)$; every cost change goes to all nodes | Neighbor exchanges only; a change propagates only if it alters a least-cost path |
| Convergence | $O(\lvert N\rvert^2)$ computation, predictable | Can be slow; loops during convergence; count-to-infinity |
| Robustness | A faulty node can only misreport its own links; each node computes its own table | A faulty node can advertise wrong costs to any destination, and errors spread network-wide |
| Examples | OSPF, IS-IS | RIP, BGP (path-vector) |

Neither wins outright; both are used in the Internet.

## 5.3 Intra-AS Routing in the Internet: OSPF

### Autonomous systems

A flat network where every router runs one algorithm fails on two counts:

- Scale: with hundreds of millions of routers, storing all routes, flooding all link state, or iterating DV is infeasible.
- Administrative autonomy: each ISP wants to run its network as it likes and hide internal details.

The fix is to group routers into autonomous systems (ASs) under a single administrative control. An ISP may be one AS or many. Each AS has a globally unique AS number (ASN) assigned by ICANN regional registries. Routers within an AS run the same intra-autonomous system routing protocol.

### Open Shortest Path First (OSPF)

- OSPF (and its relative IS-IS) is widely used inside ASs. "Open" means the specification is public (OSPFv2, RFC 2328).
- It is a link-state protocol: link state is flooded, each router builds a full map of the AS and runs Dijkstra to get a shortest-path tree to all subnets with itself as root.
- Link weights are set by the administrator; OSPF supplies the mechanism, not the policy. All weights 1 gives minimum-hop routing; weights inversely proportional to capacity discourage slow links. Operators also do the reverse: choose weights to achieve traffic engineering goals such as minimizing maximum link utilization.
- Link state is broadcast to all routers in the AS whenever a link changes, and periodically (at least every 30 minutes) for robustness.
- OSPF messages go directly over IP (protocol number 89), so OSPF implements its own reliable transfer and link-state broadcast. HELLO messages check that links to neighbors are up, and a router can obtain a neighbor's link-state database.

### OSPF features

- Authentication: off by default, so packets can be forged. Simple authentication sends a shared plaintext password (weak). MD5 authentication appends a hash of the packet plus a shared secret key; receivers recompute and compare, and sequence numbers protect against replay.
- Multiple equal-cost paths can be used simultaneously.
- Integrated multicast: MOSPF adds a new link-state advertisement type to the existing database.
- Hierarchy: an AS can be split into areas, each running its own LS algorithm with flooding limited to the area. Area border routers route traffic out of areas. Exactly one backbone area routes traffic between areas and contains all area border routers. Inter-area traffic goes source area, backbone, destination area.

## 5.4 Routing Among the ISPs: BGP

Routing across ASs needs a common inter-autonomous system routing protocol. In the Internet this is the Border Gateway Protocol (BGP, RFC 4271), arguably as important as IP itself. BGP is decentralized and asynchronous, in the distance-vector family.

### 5.4.1 The Role of BGP

- Destinations inside the AS come from the intra-AS protocol; BGP supplies entries for destinations outside it.
- BGP routes to CIDR prefixes (e.g. 138.16.68/22), so forwarding entries look like (prefix, interface).
- BGP lets each router (1) obtain prefix reachability information from neighboring ASs, so each subnet can announce its existence to the Internet, and (2) determine the best route to each prefix based on reachability and policy.

### 5.4.2 Advertising BGP Route Information

- A gateway router sits on an AS edge and connects to routers in other ASs; an internal router connects only within its AS.
- Conceptually, AS3 announces "AS3 x" to AS2, which announces "AS2 AS3 x" to AS1, so ASs learn both that x exists and an AS path to it.
- Actually, routers exchange messages over semi-permanent TCP connections on port 179 (BGP connections or sessions).
  - eBGP: between routers in different ASs, usually one per inter-AS link.
  - iBGP: between routers in the same AS, often a full mesh that need not match physical links.
- Example: gateway 3a sends "AS3 x" via eBGP to 2c; 2c spreads it via iBGP in AS2; gateway 2a sends "AS2 AS3 x" via eBGP to 1c; 1c spreads it via iBGP in AS1.
- Multiple paths can exist, e.g. an extra AS1-AS3 link adds the route "AS3 x".

### 5.4.3 Determining the Best Routes

A prefix advertised with its BGP attributes is called a route. Two key attributes:

- AS-PATH: the ASs the advertisement has passed through; each AS adds its ASN. A router rejects any advertisement containing its own AS, which prevents loops.
- NEXT-HOP: the IP address of the router interface that begins the AS-PATH (in a neighboring AS, on a subnet attached to the local AS). It ties inter-AS routing to intra-AS routing, since the intra-AS protocol tells the router how to reach the NEXT-HOP.

#### Hot potato routing

Choose the route whose NEXT-HOP has the least intra-AS cost. To install prefix x:

1. Learn from BGP that x is reachable via several gateways.
2. Use intra-AS routing (e.g. OSPF) to find the cost to each gateway.
3. Pick the cheapest gateway.
4. Find the interface I toward that gateway from the forwarding table.
5. Add (x, I) to the forwarding table.

Both BGP and the intra-AS protocol are needed. Hot potato routing is selfish: it minimizes cost inside the AS and ignores the rest of the path. Two routers in the same AS may pick different AS paths to the same prefix.

#### BGP route-selection algorithm

With several routes to one prefix, apply these rules in order until one route remains:

1. Highest local preference (a policy value set by the AS administrator).
2. Shortest AS-PATH. Alone, this would make BGP a DV algorithm with AS hops as the metric.
3. Closest NEXT-HOP router (hot potato routing).
4. BGP identifiers as a tie-breaker.

Since rule 2 precedes rule 3, BGP is not purely selfish. In the example, router 1b prefers the shorter "AS3 x" route over the hot potato route via AS2. Tier-1 BGP tables hold over half a million routes.

### 5.4.4 IP-Anycast

- Goal: replicate content on servers in many locations and send each user to the nearest one.
- Assign the same IP address to every replica and advertise it via BGP from each site. Routers treat the advertisements as alternative paths to one destination and pick the best (e.g. fewest AS hops), so each client reaches the closest replica.
- CDNs generally avoid it because BGP route changes can send packets of one TCP connection to different servers.
- DNS uses it heavily: each of the 13 root server addresses is served by many physical servers worldwide, and anycast routes queries to the nearest.

### 5.4.5 Routing Policy

- Policy can override all other criteria. It enters selection through local preference and is also enforced through selective route advertisement.
- Example: A, B, C are backbone providers; W, X, Y are access (customer) networks whose traffic must originate or terminate there.
- X is multi-homed (connected to B and C). To avoid carrying transit traffic between B and C, it advertises only routes to itself, not paths such as XCY.
- If B learns path AW from A, it advertises BAW to its customer X but may refuse to advertise it to fellow backbone C, so it does not carry A-C traffic for free.
- Rule of thumb: traffic crossing an ISP's backbone must have a source or destination in one of its customer networks. Peering agreements are negotiated pairwise and often confidential.

### Why separate intra-AS and inter-AS protocols?

| Aspect | Intra-AS (OSPF) | Inter-AS (BGP) |
|---|---|---|
| Policy | Single administration; policy matters little | Dominant: who routes through whom, which transit is carried |
| Scale | Less critical; can split into areas or ASs | Critical; must scale across all networks |
| Performance | Primary focus, via configured link costs | Secondary to policy; only AS hop count as cost |
| Algorithm | Link-state (Dijkstra) | Path-vector, DV-like |
| Transport | IP, protocol 89 | TCP, port 179 |
| Information exchanged | Link state of the whole AS or area | Prefixes with AS-PATH, NEXT-HOP, and other attributes |

### 5.4.6 Putting the Pieces Together: Obtaining Internet Presence

A new company gets connectivity and an address block (e.g. a /24) from a local ISP, assigns addresses to its servers and gateway router, registers a domain name and gives the registrar its DNS server's name and address (placed in the TLD servers), and adds hostname-to-address records in its own DNS server. The last step is BGP: the ISP advertises the company's prefix to neighboring ISPs, which propagate it, so all Internet routers learn the prefix (or an aggregate) and can forward to it.

## 5.5 The SDN Control Plane

The SDN control plane controls forwarding among SDN-enabled devices (called packet switches, since they can match on headers at several layers) and manages their configuration.

### Key characteristics

- Flow-based forwarding: forwarding can use many link-, network-, and transport-layer header fields (OpenFlow 1.0 supports eleven), not just destination IP. The control plane computes and installs flow table entries.
- Separation of data and control planes: simple, fast switches execute match-plus-action rules; servers and software manage the tables.
- Control functions external to switches: control runs on remote servers and consists of an SDN controller (network operating system) and network-control applications. The controller is logically centralized but physically distributed.
- Programmable network: network-control applications (routing, access control, load balancing) are the "brains", using the controller's APIs.

SDN unbundles networking: switches, controllers, and applications can come from different vendors, much like the move from vertically integrated mainframes to PCs.

### 5.5.1 SDN Controller and Network-Control Applications

| Controller layer | Role |
|---|---|
| Communication layer (southbound API) | Protocol to controlled devices: sends commands down, receives events up (link changes, new devices, heartbeats). OpenFlow is the main example; SNMP may also be used. |
| Network-wide state management | Up-to-date state of links, hosts, switches, flow tables, and statistics, kept in a distributed, robust store |
| Interface to applications (northbound API) | Lets apps read and write state and flow tables and register for event notifications; often a REST API, possibly with network-graph or intent abstractions |

Distributing the controller over many servers raises classic distributed-systems issues such as event ordering, consistency, and consensus. The architecture matches NOX (the first controller) and today's OpenDaylight and ONOS.

### 5.5.2 OpenFlow Protocol

OpenFlow runs between controller and switch over TCP, default port 6653.

| Direction | Message | Purpose |
|---|---|---|
| Controller to switch | Configuration | Query and set switch configuration parameters |
| Controller to switch | Modify-State | Add, delete, or modify flow table entries; set port properties |
| Controller to switch | Read-State | Collect statistics and counters from flow tables and ports |
| Controller to switch | Send-Packet | Send a given packet (in the payload) out of a specified port |
| Switch to controller | Flow-Removed | A flow entry was removed (timeout or modify-state) |
| Switch to controller | Port-status | A port's status changed |
| Switch to controller | Packet-in | Send a packet to the controller, because it matched no entry or a rule's action says so |

### 5.5.3 Data and Control Plane Interaction: An Example

Unlike per-router OSPF, Dijkstra runs as an application outside the switches, and switches report link changes to the controller rather than flooding them. When link s1-s2 fails:

1. s1 sends an OpenFlow port-status message to the controller.
2. The controller updates the link-state database via its link-state manager.
3. The Dijkstra routing application, registered for link-state events, is notified.
4. It reads the updated state and computes new least-cost paths.
5. It passes results to the flow table manager, which works out which tables must change.
6. The flow table manager updates the affected switches via OpenFlow (s1, s2, and s4, with s1-s2 traffic now going through s4).

Changing routing behavior then only means changing controller software, instead of updating every router from possibly many vendors.

### 5.5.4 SDN: Past and Future

- Roots include proposals around 2004 to separate data and control planes, earlier ATM control frameworks, and the Ethane project (2007), which evolved into OpenFlow.
- Network functions virtualization (NFV) applies a similar idea to middleboxes, replacing them with commodity hardware. Research also aims to extend SDN to inter-AS routing.
- OpenDaylight centers on a Service Abstraction Layer that connects controller components and abstracts southbound protocols (OpenFlow, SNMP, NETCONF, OVSDB). Apps use REST APIs (AD-SAL) or a model-driven approach (MD-SAL) based on YANG models and NETCONF.
- ONOS offers a northbound intent framework (apps request services such as "connect host A and B" without specifying how), a distributed core of identical instances, and southbound abstractions that hide device heterogeneity.

## 5.6 ICMP: The Internet Control Message Protocol

- ICMP (RFC 792) lets hosts and routers exchange network-layer information, mostly error reports (e.g. destination network unreachable).
- It sits just above IP: ICMP messages are carried as IP payload with upper-layer protocol number 1.
- Each message has a type and a code and includes the header and first 8 bytes of the datagram that caused it, so the sender can identify it.

| Type | Code | Description |
|---|---|---|
| 0 | 0 | Echo reply (to ping) |
| 3 | 0 | Destination network unreachable |
| 3 | 1 | Destination host unreachable |
| 3 | 2 | Destination protocol unreachable |
| 3 | 3 | Destination port unreachable |
| 3 | 6 | Destination network unknown |
| 3 | 7 | Destination host unknown |
| 4 | 0 | Source quench (congestion control) |
| 8 | 0 | Echo request |
| 9 | 0 | Router advertisement |
| 10 | 0 | Router discovery |
| 11 | 0 | TTL expired |
| 12 | 0 | IP header bad |

- Ping: sends type 8 code 0; the target replies with type 0 code 0. The responder is normally built into the OS.
- Source quench: meant to let congested routers tell hosts to slow down; rarely used, since TCP congestion control and ECN handle this.

### Traceroute

- The source sends IP datagrams carrying UDP segments to an unlikely port, with TTL = 1, 2, 3, ..., timing each one.
- Router $n$ sees TTL expire on datagram $n$, discards it, and returns ICMP type 11 code 0, revealing its name and address. The source records the RTT.
- When a probe reaches the destination, the unused port triggers ICMP type 3 code 3 (port unreachable), and the source stops.
- Standard traceroute sends three probes per TTL. The program needs to set TTLs on outgoing datagrams and receive incoming ICMP messages from the OS.

ICMPv6 (RFC 4443) reorganizes types and codes for IPv6 and adds new ones, such as "Packet Too Big" and an "unrecognized IPv6 options" error.

## 5.7 Network Management, SNMP, and NETCONF/YANG

Network management means coordinating hardware, software, and people to monitor, test, poll, configure, analyze, evaluate, and control network resources to meet performance and QoS requirements at reasonable cost. The chapter covers only architecture, protocols, and data.

### 5.7.1 The Network Management Framework

- Managing server: application in the network operations center (NOC), usually with humans in the loop, that collects and analyzes information and issues commands.
- Managed device: any networked equipment (router, switch, host, middlebox, sensor) with manageable components and parameters.
- Data on each device: configuration data (set by the manager, e.g. an interface IP), operational data (learned while running, e.g. OSPF neighbors), and device statistics (counters such as dropped packets). The managing server also stores copies plus network-wide data such as topology.
- Network management agent: software on the device that talks to the server and acts locally on its commands.
- Network management protocol: lets the server query and act on devices and lets agents report exceptional events. The protocol provides capabilities; it does not manage the network itself.

| Approach | Description | Assessment |
|---|---|---|
| CLI | Commands on the console or over Telnet/SSH, maybe scripted; HTTP menus on home routers | Vendor-specific, error-prone, hard to automate and scale |
| SNMP/MIB | Query or set MIB object values via SNMP | Good for monitoring state and statistics; weak for configuration; per-device |
| NETCONF/YANG | Network-wide configuration management with correctness constraints and atomic multi-device operations | Designed to fix SNMP's configuration and scaling limits (RFC 3535) |

### 5.7.2 SNMP and the MIB

- SNMPv3 (RFC 3410) is an application-layer protocol between a managing server and agents.
- Request-response mode: the server gets or sets MIB object values. Trap mode: an agent sends an unsolicited message about an exceptional event (e.g. a link going down).
- MIB objects are defined in SMI (Structure of Management Information), a formal language ensuring unambiguous syntax and semantics. Related objects form MIB modules; there are over 400 MIB-related RFCs plus many vendor modules (e.g. IP/ICMP in RFC 4293, TCP in RFC 4022, UDP in RFC 4113).
- Example object: `ipSystemStatsInDelivers`, a read-only `Counter32` counting datagrams delivered to upper-layer protocols.

| PDU type | Sender to receiver | Purpose |
|---|---|---|
| GetRequest | manager to agent | Get values of one or more MIB object instances |
| GetNextRequest | manager to agent | Get the next instance in a list or table; repeated to walk a table |
| GetBulkRequest | manager to agent | Get a large block of values (e.g. a big table) at once |
| InformRequest | manager to manager | Tell another manager about MIB values it cannot access |
| SetRequest | manager to agent | Set values of one or more MIB object instances |
| Response | agent to manager, or manager to manager | Reply to get, set, or inform requests |
| SNMPv2-Trap | agent to manager | Asynchronous event notification; no reply required |

- Get/set PDUs carry a type, request ID, error status, error index, and name-value bindings. Trap PDUs carry enterprise, agent address, trap type, specific code, and timestamp.
- Standard traps include cold/warm start, link up/down, neighbor loss, and authentication failure.
- SNMP usually runs over UDP. The request ID lets the server match replies and detect losses; retransmission policy is left to the server.
- SNMPv3 is essentially SNMPv2 with added security and administration. Weak security in early versions confined SNMP mostly to monitoring.

### 5.7.3 NETCONF and YANG

NETCONF (RFC 6241) lets the managing server retrieve, set, and modify configuration data, query operational data and statistics, and subscribe to device notifications.

- Configurations are structured XML documents that the server sends and then activates on the device.
- It uses remote procedure calls with XML-encoded messages over a secure, connection-oriented session such as TLS over TCP. In NETCONF terms the manager is the "client" and the device the "server".
- Session: secure connection, `<hello>` exchange declaring capabilities, `<rpc>`/`<rpc-reply>` exchanges, asynchronous `<notification>` messages from the device, and `<close-session>`.

| Operation | Description |
|---|---|
| `<get-config>` | Retrieve all or part of a configuration (there is always a running configuration) |
| `<get>` | Retrieve configuration and operational state data |
| `<edit-config>` | Modify a configuration; replies with `<ok>` on success or `<rpc-error>` on failure, with rollback possible |
| `<lock>`, `<unlock>` | Briefly lock the device's configuration datastore against changes from other NETCONF, SNMP, or CLI sources |
| `<create-subscription>`, `<notification>` | Subscribe to asynchronous event notifications |

- These operations can be combined into multi-device transactions that either succeed everywhere or are fully rolled back, so operators can configure the network as a whole.
- Example: an `<rpc>` with a message ID containing `<edit-config>` targeting the running configuration can set an interface's MTU to 1500 bytes; the device answers with an `<rpc-reply>` carrying the same ID and `<ok/>`. XML messages are fairly human-readable, closer to HTTP/HTML than SNMP's PDU format.

YANG (RFC 6020) is the data modeling language for NETCONF, playing the role SMI plays for MIBs. It defines the structure, syntax, and semantics of management data in modules, from which XML device descriptions can be generated. Beyond a small set of built-in types, it lets modelers state constraints that valid configurations must satisfy, and it is also used to define notifications.

## 5.8 Summary

- The control plane determines end-to-end routes and how network-layer components are configured and managed.
- It can be built with per-router control (routers cooperate to compute tables) or SDN (a logically centralized controller computes and installs them).
- LS (Dijkstra) and DV (Bellman-Ford) are the fundamental routing algorithms, used in OSPF and BGP respectively.
- ASs address scale and autonomy: intra-AS routing optimizes performance, while inter-AS routing is driven by policy.
- SDN controllers combine a southbound protocol such as OpenFlow, network-wide state management, and a northbound API for control applications.
- ICMP supports error reporting and diagnostics, and SNMP/MIB and NETCONF/YANG support monitoring and configuration.

## Key Terms

| Term | Definition |
|---|---|
| Control plane | Network-wide logic that computes routes and configures network-layer devices |
| Per-router control | Each router runs a routing algorithm and cooperates with others to build its table |
| Logically centralized control | A controller, possibly physically distributed, computes and installs tables in all routers |
| Control agent (CA) | Minimal router software that communicates with the controller and follows its commands |
| Link-state (LS) algorithm | Routing with global knowledge of topology and link costs |
| Dijkstra's algorithm | Iterative LS algorithm for least-cost paths from one source; $O(n^2)$ |
| Distance-vector (DV) algorithm | Distributed, iterative, asynchronous routing based on neighbor cost estimates |
| Bellman-Ford equation | $d_x(y) = \min_v \{c(x,v) + d_v(y)\}$ |
| Count-to-infinity | Slow DV convergence with routing loops after a link-cost increase |
| Poisoned reverse | Advertising infinite cost to the neighbor you route through; only stops two-node loops |
| Route oscillation | Routes flipping back and forth when costs depend on load |
| Autonomous system (AS) | Routers under one administrative control, identified by an ASN |
| Intra-AS routing protocol | Routing inside one AS, e.g. OSPF or IS-IS |
| OSPF | Open link-state intra-AS protocol over IP (protocol 89) |
| OSPF area / backbone | Subdivision of an AS / the area that routes traffic between areas |
| Area border router | Router connecting an OSPF area to the backbone |
| BGP | Inter-AS path-vector protocol over TCP port 179 |
| eBGP / iBGP | BGP sessions between ASs / within an AS |
| Gateway router | Router at an AS edge with links to other ASs |
| AS-PATH | BGP attribute listing traversed ASs; used for loop detection and path length |
| NEXT-HOP | BGP attribute: IP address of the interface that begins the AS-PATH |
| Local preference | Policy attribute; first BGP selection criterion |
| Hot potato routing | Choosing the route with the cheapest intra-AS path to its NEXT-HOP |
| IP anycast | Same address advertised from many sites so BGP steers clients to the nearest |
| Multi-homed stub network | Customer network with several providers that carries no transit traffic |
| SDN controller | Logically centralized network operating system managing state and flow tables |
| Northbound / southbound API | Controller interface to applications / to devices |
| OpenFlow | Controller-switch protocol over TCP port 6653 |
| ICMP | Error and diagnostic protocol carried in IP (protocol 1), with type and code |
| Traceroute | Path discovery using increasing TTLs and ICMP replies |
| SNMP | UDP-based protocol to get/set MIB objects and send traps |
| MIB / SMI | Collection of managed objects / language defining them |
| Trap | Unsolicited SNMP event notification from agent to manager |
| NETCONF | XML RPC protocol over secure TCP for device configuration |
| YANG | Data modeling language with constraints for NETCONF data |

## Key Takeaways

- Tables are computed either cooperatively by routers (OSPF, BGP) or by a logically centralized SDN controller that installs them through control agents.
- Dijkstra needs the full topology, runs $n$ iterations in $O(n^2)$, and yields next hops from predecessor pointers. Load-based costs can cause oscillation; randomized advertisement timing helps.
- DV applies $D_x(y) = \min_v\{c(x,v) + D_v(y)\}$ with neighbor-only exchanges. Good news spreads fast, bad news slowly (count-to-infinity); poisoned reverse fixes only two-node loops.
- LS costs $O(|N||E|)$ messages but converges predictably and contains errors; DV is cheaper per message but can loop and spread bad routes.
- ASs solve scale and autonomy. OSPF floods link state (on change and at least every 30 minutes), runs over IP protocol 89, and supports authentication, equal-cost multipath, MOSPF, and areas with a backbone.
- BGP uses eBGP/iBGP over TCP 179 to advertise prefixes with AS-PATH (loop prevention) and NEXT-HOP (links BGP to intra-AS routing).
- BGP route selection: highest local preference, shortest AS-PATH, closest NEXT-HOP (hot potato), then BGP identifier.
- Policy is applied via local preference and selective advertisement; providers carry only traffic to or from customers, and stubs never offer transit. Inter-AS routing puts policy and scale ahead of performance.
- IP anycast uses BGP to reach the nearest replica of a shared address; DNS root servers use it, CDNs mostly do not.
- SDN controllers have southbound (OpenFlow, TCP 6653), state-management, and northbound layers. Know the OpenFlow messages, especially Modify-State, Packet-in, and Port-status.
- ICMP (IP protocol 1) carries the offending header plus 8 bytes; ping uses types 8 and 0, and traceroute uses type 11 code 0 and type 3 code 3.
- SNMP (UDP) is mainly for monitoring via MIB get/set and traps; NETCONF (XML RPC over TLS/TCP) with YANG targets configuration, with locks, rollback, and atomic multi-device changes.
