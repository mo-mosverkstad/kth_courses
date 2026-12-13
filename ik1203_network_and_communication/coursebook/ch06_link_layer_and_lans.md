# Chapter 6: The Link Layer and LANs

## Overview

This chapter asks how a datagram is carried across each individual link on its end-to-end path. It covers link-layer services, error detection (parity, checksums, CRC), and the multiple access problem on shared broadcast channels with the three families of MAC protocols that solve it. It then studies switched LANs: MAC addresses, ARP, the Ethernet frame, self-learning switches and VLANs. It closes with link virtualization (MPLS), data center networks, and a "day in the life" walkthrough tying together every protocol from Chapters 1 to 6. This explains why hosts need two kinds of addresses, how LANs scale without configuration, and what actually happens on the wire when a web page is fetched.

## 6.1 Introduction to the Link Layer

- A node is any device running a link-layer (layer 2) protocol: hosts, routers, switches, WiFi access points. A link is a channel between adjacent nodes.
- On each link the sender encapsulates the datagram in a frame. Different links on one path may use different link-layer protocols (analogy: limousine, plane, train; the tourist is the datagram, the travel agent is the routing protocol).
- Two channel types: broadcast channels (WiFi, satellite, cable HFC), which need a medium access protocol, and point-to-point links (PPP, HDLC), which are simpler.

### 6.1.1 Services Provided by the Link Layer

- Framing: wrap the datagram in a frame with header fields.
- Link access: a medium access control (MAC) protocol decides when a node may transmit. Trivial on point-to-point links, essential on shared links.
- Reliable delivery: link-level ACKs and retransmissions. Useful on error-prone wireless links to fix errors locally; usually omitted on low-error wired links.
- Error detection and correction: detect (or locate and fix) bit flips caused by attenuation and noise. Done in hardware and stronger than the Internet checksum.

### 6.1.2 Where Is the Link Layer Implemented?

- Mainly in the network adapter (network interface controller, NIC), which does framing, link access and error detection in hardware.
- Part runs as software on the host CPU: assembling addressing information, activating the controller, handling interrupts and passing datagrams up.
- The link layer is where software meets hardware.

## 6.2 Error-Detection and -Correction Techniques

Data $D$ (datagram plus header fields) is protected by error-detection and -correction bits $EDC$; the receiver gets $D'$ and $EDC'$. The receiver can only say an error was detected, never that none occurred. Stronger schemes cost more bits and computation.

### 6.2.1 Parity Checks

Single-bit parity:

- Even parity: choose one extra bit so the total number of 1s in $d+1$ bits is even (odd parity: odd).
- Detects any odd number of bit errors; misses every even number.
- Errors often come in bursts, so the undetected-error probability can approach 50 percent.

Two-dimensional parity:

- Arrange $d$ bits in $i$ rows and $j$ columns and add a parity bit per row, per column, and one overall: $i + j + 1$ bits.
- A single flipped bit fails exactly one row and one column check, so the receiver can locate and correct it (also if the flipped bit is a parity bit).
- Any two-bit error is detected but not corrected.

Forward error correction (FEC) means the receiver both detects and corrects. It reduces retransmissions and avoids waiting a round trip for a NAK, which matters for real-time traffic and long-delay links.

### 6.2.2 Checksumming Methods

- Internet checksum: sum the data as 16-bit integers in 1s complement arithmetic and send the 1s complement of the sum. The receiver takes the 1s complement of the sum of everything received (including the checksum); any 1 bit in the result signals an error (RFC 1071).
- TCP/UDP cover header and data; IP covers only the header.
- Cheap (16 bits) but weak compared with CRC. Transport layers use checksums because they run in software and need speed; link layers use CRC because adapters compute it fast in hardware.

### 6.2.3 Cyclic Redundancy Check (CRC)

- Sender and receiver agree on an $(r+1)$-bit generator $G$ with leading bit 1.
- The sender appends $r$ bits $R$ to the $d$ data bits so the $(d+r)$-bit result is divisible by $G$ in modulo-2 arithmetic. The receiver divides by $G$; a nonzero remainder means an error.
- Modulo-2 arithmetic has no carries or borrows: addition and subtraction are both XOR (e.g. $1011 \oplus 0101 = 1110$).

Deriving $R$:

$$D \cdot 2^r \oplus R = nG \;\Longrightarrow\; D \cdot 2^r = nG \oplus R \;\Longrightarrow\; R = \text{remainder}\left(\frac{D \cdot 2^r}{G}\right)$$

Worked example: $D = 101110$, $G = 1001$ ($r = 3$). Append three 0s and divide with XOR:

```
            101011        quotient
1001 ) 101110000
       1001
        0101   -> leading 0, XOR 0000
         1010
         1001
          0110 -> leading 0, XOR 0000
           1100
           1001
            1010
            1001
             011          remainder R
```

$R = 011$, so $101110\,011$ is sent. Dividing $101110011$ by $1001$ gives remainder 0.

Strength:

- Standard 8, 12, 16 and 32-bit generators exist; CRC-32 is used by IEEE link protocols such as Ethernet.
- An $r$-bit CRC detects all bursts of $r$ or fewer bits, detects longer bursts with probability $1 - 0.5^r$, and detects any odd number of bit errors.

## 6.3 Multiple Access Links and Protocols

On a broadcast link every frame reaches all nodes. Simultaneous transmissions collide, corrupting all frames and wasting the channel. A multiple access protocol coordinates who sends when.

Ideal properties for a channel of rate $R$:

1. One active node gets throughput $R$.
2. $M$ active nodes each get an average of $R/M$.
3. Decentralized (no single point of failure).
4. Simple and cheap.

| Family | Idea | Examples | Pros | Cons |
|---|---|---|---|---|
| Channel partitioning | Fixed shares of time, frequency or code | TDMA, FDMA, CDMA | No collisions, fair | Node capped at $R/N$ even when alone |
| Random access | Send at full rate; after collision wait a random delay | Slotted ALOHA, ALOHA, CSMA, CSMA/CD | Lone node gets $R$; decentralized; simple | Collisions and idle time under load |
| Taking turns | Take turns via master or token | Polling, token passing | No collisions, near $R/M$ each | Polling/token overhead; single point of failure |

### 6.3.1 Channel Partitioning Protocols

- TDM: time is split into frames of $N$ slots, one per node. Collision-free and fair at $R/N$, but a lone node is still capped at $R/N$ and must wait for its slot.
- FDM: $N$ frequency bands of rate $R/N$. Same pros and cons.
- CDMA: each node encodes bits with a unique code; with well-chosen codes, simultaneous transmissions can be separated by receivers that know the sender's code. Common in cellular (details in Chapter 7).

### 6.3.2 Random Access Protocols

#### Slotted ALOHA

Assumptions: equal-size frames of $L$ bits, slots of $L/R$ seconds, synchronized nodes transmitting only at slot starts, collisions detected within the slot.

- New frame: send in the next slot. On collision, retransmit in each following slot with probability $p$ until success.
- Efficiency is the long-run fraction of successful slots with many always-busy nodes. With $N$ nodes:

$$P(\text{success}) = Np(1-p)^{N-1}$$

- Maximized at $p^* = 1/N$; as $N \to \infty$ this tends to $1/e \approx 0.37$. About 37 percent of slots are empty and 26 percent collide, so a 100 Mbps channel delivers under 37 Mbps.

#### Pure ALOHA

- Transmit immediately; after a collision retransmit immediately with probability $p$, else wait a frame time.
- No other node may start in $[t_0 - 1, t_0 + 1]$, a vulnerable window of two frame times:

$$P(\text{success for one node}) = p(1-p)^{2(N-1)}, \qquad \text{max efficiency} = \frac{1}{2e} \approx 0.18$$

- Half of slotted ALOHA: the price of no synchronization.

#### CSMA and CSMA/CD

- Carrier sensing: listen before speaking; wait while the channel is busy.
- Collision detection: listen while speaking; abort if interference is detected.
- Collisions still happen because of propagation delay: a node may sense the channel idle before another node's bits have reached it. Longer end-to-end propagation delay means more collisions.

CSMA/CD adapter operation:

1. Build the frame from the network-layer datagram.
2. If the channel is idle, transmit; if busy, wait until idle, then transmit.
3. Monitor for other signal energy while transmitting.
4. If the frame finishes cleanly, done; otherwise abort.
5. Wait a random time and return to step 2.

Binary exponential backoff:

- After the $n$th collision, pick $K$ uniformly from $\{0, 1, \ldots, 2^n - 1\}$ (with $n$ capped at 10) and wait $K \cdot 512$ bit times in Ethernet.
- So the interval grows with congestion: $\{0,1\}$, then $\{0,\ldots,3\}$, $\{0,\ldots,7\}$, up to $\{0,\ldots,1023\}$.
- A new frame starts fresh, so it may sneak in while others back off. Also used in DOCSIS.

CSMA/CD efficiency, with $d_{prop}$ the maximum propagation delay between adapters and $d_{trans}$ the transmission time of a maximum-size frame:

$$\text{Efficiency} = \frac{1}{1 + 5\, d_{prop}/d_{trans}}$$

Efficiency tends to 1 as $d_{prop} \to 0$ (collisions aborted instantly) or $d_{trans} \to \infty$ (a frame holds the channel for a long productive time).

### 6.3.3 Taking-Turns Protocols

Random access meets property 1 but not property 2; taking-turns protocols target both.

- Polling: a master invites each node in round-robin order to send up to a maximum number of frames. No collisions or empty slots, but adds polling delay (a lone node gets less than $R$) and the master is a single point of failure. Bluetooth uses polling.
- Token passing: a special token frame circulates in fixed order; only the holder may send (up to a limit). Decentralized and efficient, but a node failure or lost token disrupts the channel and needs recovery. Examples: FDDI, IEEE 802.5 token ring.

### 6.3.4 DOCSIS: The Link-Layer Protocol for Cable Internet Access

Cable modems share a network to the cable modem termination system (CMTS). DOCSIS uses all three MAC families:

- FDM splits downstream and upstream into frequency channels (downstream 24 to 192 MHz wide, up to about 1.6 Gbps; upstream 6.4 to 96 MHz, up to about 1 Gbps).
- Downstream has a single sender (the CMTS), so there is no multiple access problem.
- Upstream is divided in time into mini-slots. The CMTS sends a MAP message assigning mini-slots to specific modems, so data never collides.
- Modems request slots by sending mini-slot-request frames in contention slots using random access. They cannot sense or detect collisions; a missing grant in the next MAP implies a collision, followed by binary exponential backoff.

## 6.4 Switched Local Area Networks

Link-layer switches forward frames using MAC addresses; they do not look at IP addresses or run routing algorithms.

### 6.4.1 Link-Layer Addressing and ARP

#### MAC Addresses

- Addresses belong to adapters (interfaces); a router with several interfaces has several MAC and IP addresses. Switch ports facing hosts have no MAC addresses because switches are transparent.
- 6 bytes ($2^{48}$ addresses), written in hex such as `1A-23-F9-CD-06-9B`. The IEEE sells manufacturers blocks of $2^{24}$ by fixing the first 24 bits, ensuring uniqueness.
- Flat and portable (like a national ID number), whereas IP addresses are hierarchical and change when a host moves (like a postal address).
- Adapters accept frames addressed to their own MAC or the broadcast address `FF-FF-FF-FF-FF-FF`, and discard the rest without interrupting the host.
- Why both address types: LANs must support any network-layer protocol, adapters should not be reconfigured on every move, and hosts should not be interrupted by every frame. Each layer keeps its own addressing (names, IP, MAC).

#### Address Resolution Protocol (ARP)

ARP (RFC 826) maps an IP address on the same subnet to a MAC address. Unlike DNS, which resolves names anywhere, ARP works only within a subnet.

- Each node keeps an ARP table of (IP, MAC, TTL) entries, typically expiring after about 20 minutes.
- On a miss, the sender broadcasts an ARP query (to `FF-FF-FF-FF-FF-FF`) containing the target IP. Every node on the subnet processes it; the owner of that IP sends a unicast ARP response with its MAC. The sender caches the mapping and sends its frame.
- The query is broadcast because the sender does not know whom to ask; the reply is unicast because the responder learned the querier's MAC.
- ARP is plug-and-play and sits between the link and network layers: carried in an Ethernet frame (type 0x0806) but containing both IP and MAC addresses.

#### Sending a Datagram off the Subnet

Host 111.111.111.111 sends to 222.222.222.222 on another subnet via a router with an interface (IP, MAC, ARP module) on each subnet:

1. The host addresses the frame to the MAC of its first-hop router interface (111.111.111.110), found with ARP. Using the final host's MAC would fail, since no adapter on subnet 1 would accept it.
2. The router passes the datagram up, consults its forwarding table, and picks the outgoing interface 222.222.222.220.
3. That interface uses ARP to find the destination's MAC and sends a new frame on subnet 2.

IP source and destination stay fixed end to end; MAC addresses are rewritten on every link.

### 6.4.2 Ethernet

Ethernet won the wired LAN market because it was first, simpler and cheaper than token ring, FDDI and ATM, kept up with their speeds, and became commodity hardware.

Topology evolution: coaxial bus (broadcast, CSMA/CD), then hub-based star (a hub is a physical-layer bit repeater, still one collision domain), then switch-based star (collision-free store-and-forward up to layer 2).

#### Ethernet Frame Structure

```
| Preamble | Dest MAC | Src MAC | Type | Data             | CRC |
| 8 bytes  | 6 bytes  | 6 bytes | 2 B  | 46 to 1500 bytes | 4 B |
```

- Preamble: seven bytes `10101010` then `10101011`; wakes receivers and syncs their clocks to the sender's slightly drifting clock. The final `11` signals the start of real content.
- Destination address: frames not addressed to the adapter (or broadcast) are discarded.
- Source address: MAC of the sending adapter.
- Type: identifies the upper protocol for demultiplexing (IP, ARP = 0x0806, others), like the IP protocol field or port numbers.
- Data: MTU 1,500 bytes (larger datagrams are fragmented); minimum 46 bytes (shorter payloads are padded and IP's length field removes the padding).
- CRC: CRC-32 for error detection.

Service: connectionless (no handshake) and unreliable (no ACK or NAK; bad frames are silently dropped). UDP applications see gaps; TCP retransmits the missing data, which Ethernet carries without knowing it is a repeat.

#### Ethernet Technologies

- IEEE 802.3 names like 10BASE-T, 100BASE-TX, 1000BASE-LX, 10GBASE-T encode speed, BASE (baseband: medium carries only Ethernet), and medium (T = twisted pair).
- Ethernet defines both link and physical layers. Early coax segments (10BASE-2/5) were limited to 500 m and extended with repeaters.
- Fast Ethernet (100 Mbps) kept the MAC protocol and frame format with new physical layers (100 m on copper, km on fiber).
- Gigabit Ethernet (802.3z) and beyond keep the frame format, support switched point-to-point links and shared hub channels (with CSMA/CD and tight distance limits), allow full duplex, and run over copper and fiber.
- In switched full-duplex Ethernet there are no collisions, so no MAC protocol is needed. The one constant is the frame format.

### 6.4.3 Link-Layer Switches

The switch is transparent to hosts and buffers frames at output interfaces.

#### Forwarding and Filtering

The switch table holds (MAC address, interface, time). For a frame to address DD-DD-DD-DD-DD-DD arriving on interface $x$:

| Lookup result | Action |
|---|---|
| No entry | Flood: copy to all interfaces except $x$ |
| Entry points to $x$ | Filter: discard (destination is on the arrival segment) |
| Entry points to $y \neq x$ | Forward: queue the frame for interface $y$ |

#### Self-Learning

1. The table starts empty.
2. For every incoming frame, record its source MAC, arrival interface and current time.
3. Remove entries not refreshed within the aging time.

No configuration is needed, so switches are plug-and-play; they are also full-duplex.

#### Properties of Link-Layer Switching

- No collisions: at most one frame at a time per segment; aggregate throughput up to the sum of interface rates.
- Heterogeneous links: ports can differ in speed and medium.
- Management: can isolate a jabbering adapter, a cable cut affects only one host, and switches collect traffic statistics.
- Security: harder to sniff than hubs or WiFi, but flooded and broadcast frames are still visible. Switch poisoning fills the table with bogus source MACs so the switch floods most traffic.

#### Switches Versus Routers

| Aspect | Switch (layer 2) | Router (layer 3) |
|---|---|---|
| Forwards on | MAC address | IP address |
| Configuration | Plug-and-play | Needs IP configuration |
| Processing | Up to layer 2, fast | Up to layer 3, slower per packet |
| Topology | Restricted to a spanning tree | Rich, redundant topologies; best paths |
| Broadcast storms | Floods them network-wide | Blocks them |
| Large scale | Big ARP tables, heavy ARP traffic | Better traffic isolation |

| Feature | Hubs | Routers | Switches |
|---|---|---|---|
| Traffic isolation | No | Yes | Yes |
| Plug and play | Yes | No | Yes |
| Optimal routing | No | Yes | No |

| Aspect | Hub | Switch |
|---|---|---|
| Layer | 1 (bits) | 2 (frames) |
| Forwarding | Repeats every bit to all ports | Sends frame only toward destination (floods if unknown) |
| Collisions | One shared collision domain | None on full-duplex links |
| Mixed link speeds | No | Yes |

Small networks (a few hundred hosts) can use switches alone; larger networks add routers for isolation, broadcast control and better routes.

### 6.4.4 Virtual Local Area Networks (VLANs)

A physical per-department switch hierarchy has three problems: broadcast traffic (ARP, DHCP, unknown destinations) is not isolated, many small switches are wasted, and moving users means recabling.

- A VLAN-capable switch defines several virtual LANs over one physical infrastructure. In a port-based VLAN, the administrator assigns ports to groups, each a separate broadcast domain. Moving a user is a software change.
- Traffic between VLANs needs a router (a port belonging to both VLANs connected to a router, or a combined switch-router device).
- VLANs can also be MAC-based, protocol-based, or extended across IP routers.

VLAN trunking:

- One cable per VLAN between switches does not scale. A trunk port on each switch belongs to all VLANs and carries all their frames over one link.
- IEEE 802.1Q adds a 4-byte tag after the source address:

```
| Preamble | Dest | Src | TPID 0x8100 (2 B) | TCI (2 B) | Type | Data | CRC' |
TCI: 3-bit priority + 12-bit VLAN ID
```

- The sending switch inserts the tag and the receiving switch removes it; the CRC is recomputed. The priority field resembles IP's TOS.

## 6.5 Link Virtualization: A Network as a Link Layer

The idea of a "link" has broadened from a wire, to a shared channel, to a switched LAN or VLAN. IP even treats the telephone network (dial-up) as a link. MPLS is a packet-switched virtual-circuit network that IP likewise sees as a link-layer technology between IP devices.

### 6.5.1 Multiprotocol Label Switching (MPLS)

MPLS (RFC 3031/3032) speeds up and augments IP forwarding with fixed-length labels from virtual-circuit networks, while still relying on IP addressing and routing.

```
| PPP/Ethernet header | MPLS header: Label | Exp (3) | S (1) | TTL | IP header | ... |
```

- S marks the bottom of a stack of MPLS headers; Exp is experimental.
- Label-switched routers forward by looking up the incoming label (in-label, out-label, out-interface) without touching the IP header or doing longest-prefix matching. Both ends of a link must be MPLS capable.
- Routers advertise labels to neighbors (signaling via RSVP-TE); OSPF is extended to flood MPLS link information; path computation is vendor specific.
- The main benefit is traffic engineering: a router can hold several labeled paths to one destination, and operators can split traffic in ways least-cost IP routing cannot.
- Other uses: fast restoration over precomputed backup paths, and VPNs that isolate customers' traffic and addressing in an ISP network. SDN now offers many of the same capabilities.

## 6.6 Data Center Networking

Data centers with tens to hundreds of thousands of hosts deliver content, run massively parallel computation, and provide cloud computing.

### 6.6.1 Data Center Architectures

- Cost breakdown (2009): about 45 percent hosts, 25 percent infrastructure, 15 percent power, 15 percent networking. Networking is key to reducing total cost.
- Hosts (blades) sit in racks of 20 to 40 with a Top of Rack (TOR) switch; host links are typically 40 or 100 Gbps. Each host has an internal IP address.
- Border routers connect to the Internet; the network carries both client-to-host and host-to-host traffic.

#### Load Balancing

- Each application has a public IP. A load balancer spreads requests across hosts by current load. It is a "layer-4 switch" because it uses the destination port as well as IP.
- It also performs NAT-like translation between public and internal addresses, hiding internal structure from clients.

#### Hierarchical Architecture

- Border router, access routers, then tier-1 switches, tier-2 switches and TOR switches; load balancers attach to tier-1. Redundant switches and links provide availability.
- Hosts under one access router form a subnet split into VLANs of a few hundred hosts to limit ARP broadcasts.
- Weakness: limited inter-rack capacity. If 40 flows between racks share a 100 Gbps tier link, each gets $100/40 = 2.5$ Gbps, far below a 10 Gbps NIC.
- Fixes: faster switches (expensive), co-locating related services (limits placement flexibility), or richer connectivity between tiers (each TOR to several tier-2 switches, each tier-2 to several tier-1 switches), which adds capacity and reliability through disjoint paths.
- Rich connectivity makes multipath routing standard. ECMP (Equal Cost Multi Path) randomly picks among equal-cost next hops per flow; finer schemes split at sub-flow or packet level.

### 6.6.2 Trends in Data Center Networking

- Clos networks: multistage fabrics of many small commodity switches acting like one huge crossbar, but with many paths for capacity and fault tolerance (fat-tree style). Google Jupiter and Facebook's fabric are examples; large operators build switches from merchant silicon.
- Centralized SDN control: a single operator makes logically centralized control and automated management natural.
- Virtualization: to migrate VMs between racks without breaking connections, the data center is treated as one flat layer-2 network, with broadcast ARP replaced by a DNS-style directory mapping VM IPs to their current switch.
- Physical constraints: very high rates and microsecond delays mean small buffers; standard TCP scales poorly, so data-center TCP variants, RDMA over Ethernet and new scheduling approaches are used.
- Modularity and customization: shipping-container data centers that degrade gracefully and are replaced as a unit; providers build custom hardware and protocols; availability zones replicate data centers a few km apart.

## 6.7 Retrospective: A Day in the Life of a Web Page Request

Bob plugs his laptop (MAC `00:16:D3:23:68:8A`) into the school switch. The school router (`00:22:6B:45:1F:1B`, 68.85.2.1) runs DHCP and connects to Comcast, whose DNS server is 68.87.71.226. Bob fetches www.google.com (64.233.169.105).

### 6.7.1 Getting Started: DHCP, UDP, IP, and Ethernet

1. The OS builds a DHCP request in UDP (dst port 67, src port 68), inside IP from 0.0.0.0 to 255.255.255.255.
2. It is framed with destination MAC `FF:FF:FF:FF:FF:FF` and Bob's source MAC.
3. The switch floods the broadcast frame, reaching the router.
4. The router passes the broadcast datagram up through UDP to its DHCP server.
5. The server assigns 68.85.2.101 and returns a DHCP ACK with the IP, DNS server, default gateway (68.85.2.1) and mask (68.85.2.0/24), framed to Bob's MAC.
6. The switch has self-learned Bob's port from step 3, so it forwards the unicast ACK only there.
7. Bob's laptop records its address and DNS server and installs the default gateway in its forwarding table.

### 6.7.2 Still Getting Started: DNS and ARP

8. The browser needs Google's IP to open a TCP socket. The OS builds a DNS query in UDP (port 53) inside IP to 68.87.71.226.
9. The frame must go to the gateway, whose MAC is unknown.
10. Bob broadcasts an ARP query for 68.85.2.1.
11. The router recognizes its own IP and unicasts an ARP reply with `00:22:6B:45:1F:1B`.
12. Bob extracts the gateway's MAC.
13. Bob sends the DNS query: IP destination is the DNS server, MAC destination is the gateway.

### 6.7.3 Still Getting Started: Intra-Domain Routing to the DNS Server

14. The gateway looks up 68.87.71.226 and forwards the datagram in a new frame to the first Comcast router.
15. Comcast routers forward using tables built by intra-domain routing (RIP, OSPF or IS-IS) and BGP.
16. The DNS server finds (cached) 64.233.169.105 and returns a DNS reply to 68.85.2.101.
17. Bob's laptop extracts Google's IP address.

### 6.7.4 Web Client-Server Interaction: TCP and HTTP

18. Bob's TCP sends a SYN to port 80 at 64.233.169.105, framed to the gateway's MAC.
19. School, Comcast and Google routers forward it; inter-domain entries come from BGP.
20. Google demultiplexes the SYN to the welcome socket on port 80, creates a connection socket, and sends a SYNACK.
21. The SYNACK reaches Bob's socket, which becomes connected.
22. The browser sends an HTTP GET as the TCP payload.
23. Google's server replies with an HTTP response containing the page.
24. The response reaches Bob's browser, which renders the HTML.

| Steps | Protocols | Purpose |
|---|---|---|
| 1 to 7 | DHCP, UDP, IP, Ethernet broadcast, switch learning | Obtain IP, gateway, DNS server, mask |
| 8 to 13 | DNS, ARP | Prepare query, learn gateway MAC |
| 14 to 17 | IP forwarding, OSPF/RIP/IS-IS, BGP, DNS | Resolve Google's IP |
| 18 to 21 | TCP handshake | Open connection |
| 22 to 24 | HTTP over TCP | Fetch the page |

Omitted: NAT, wireless access, security, network management, caching and the DNS hierarchy.

## 6.8 Summary

- The link layer moves a datagram between adjacent nodes inside a frame; services beyond framing vary with the link type.
- Multiple access links need a MAC protocol; with MPLS, a "link" between IP-adjacent routers can itself be a network.
- Core topics: error detection (parity, checksum, CRC), MAC families (partitioning, random access, taking turns, all visible in DOCSIS), MAC addressing and ARP, Ethernet, switched LANs and VLANs, and data center networks. Most current link-layer focus is on switched networks.

## Key Terms

| Term | Definition |
|---|---|
| Node | Device running a link-layer protocol (host, router, switch, access point). |
| Frame | Link-layer packet encapsulating a datagram. |
| NIC (network adapter) | Hardware implementing most link-layer functions. |
| Parity bit | Extra bit making the count of 1s even or odd; detects odd numbers of errors. |
| Two-dimensional parity | Row and column parity that can correct any single-bit error. |
| FEC | Forward error correction: receiver corrects errors without retransmission. |
| Internet checksum | 1s complement of the 1s complement sum of 16-bit words. |
| CRC | Code where $r$ appended bits make the frame divisible by generator $G$ (modulo 2). |
| Generator $G$ | Agreed $(r+1)$-bit pattern with leading 1 used for CRC. |
| Collision | Overlapping transmissions on a shared channel that destroy the frames. |
| TDMA / FDMA | Partitioning a channel by time slots / frequency bands. |
| CDMA | Partitioning by unique codes, allowing simultaneous transmission. |
| Slotted ALOHA | Slotted random access retransmitting with probability $p$; max efficiency $1/e$. |
| Pure ALOHA | Unslotted ALOHA; max efficiency $1/(2e)$. |
| CSMA | Listen before transmitting. |
| CSMA/CD | CSMA plus aborting on detected collision. |
| Binary exponential backoff | After $n$ collisions wait $K$ units, $K$ uniform in $\{0,\ldots,2^n-1\}$. |
| Polling | Master invites each node to transmit in turn. |
| Token passing | Circulating token grants the right to transmit. |
| CMTS / MAP message | Cable headend system / its downstream message assigning upstream mini-slots. |
| MAC address | 6-byte flat, adapter-specific address; broadcast is FF-FF-FF-FF-FF-FF. |
| ARP | Resolves an on-subnet IP address to a MAC address (broadcast query, unicast reply). |
| Ethernet | Dominant wired LAN (IEEE 802.3); connectionless and unreliable. |
| MTU | Largest payload a link carries; 1,500 bytes for Ethernet. |
| Hub | Layer-1 repeater sending every bit to all ports. |
| Switch | Layer-2 store-and-forward device filtering and forwarding by MAC. |
| Self-learning | Switch fills its table from source MACs of incoming frames, with aging. |
| Broadcast storm | Endless broadcast frames flooded through a switched network. |
| VLAN | Logical LAN forming its own broadcast domain on shared switches. |
| 802.1Q trunking | Single link carrying many VLANs, frames tagged with a 12-bit VLAN ID. |
| MPLS | Label-based forwarding between IP routers enabling traffic engineering and VPNs. |
| TOR switch | Top of Rack switch connecting a rack's hosts to the fabric. |
| Load balancer | Layer-4 device spreading requests across hosts with NAT-like translation. |
| Clos network | Multistage, richly interconnected switch fabric with many parallel paths. |
| ECMP | Random choice among equal-cost next hops for multipath routing. |

## Key Takeaways

- Ethernet offers connectionless, unreliable service: frames failing the CRC are silently dropped and recovery is left to TCP.
- Single parity detects only odd numbers of errors; 2-D parity corrects any single error and detects any double error. CRC uses $R = \text{remainder}(D \cdot 2^r / G)$ with XOR division and detects all bursts of up to $r$ bits.
- Channel partitioning is fair but caps a lone node at $R/N$; random access gives a lone node $R$ but wastes capacity under load; taking turns is efficient but has overhead and failure risks.
- Efficiencies: slotted ALOHA $1/e \approx 0.37$, pure ALOHA $1/(2e) \approx 0.18$, CSMA/CD $1/(1 + 5\,d_{prop}/d_{trans})$.
- CSMA collisions are caused by propagation delay. Binary exponential backoff chooses $K \in \{0,\ldots,2^n-1\}$ (cap $n=10$) and waits $K \cdot 512$ bit times.
- MAC addresses are flat and portable; IP addresses are hierarchical. ARP queries are broadcast, replies unicast, and ARP works only within a subnet.
- Off-subnet traffic is framed to the first-hop router's MAC; IP addresses stay the same end to end while MAC addresses change every hop.
- Ethernet frame: preamble 8, destination 6, source 6, type 2, data 46 to 1,500, CRC 4 bytes.
- A switch floods unknown destinations, filters same-port destinations, forwards otherwise, and learns from source addresses. Switches are plug-and-play but tied to spanning trees and vulnerable to broadcast storms; routers need configuration but isolate traffic and route optimally.
- VLANs create separate broadcast domains on shared switches; trunks carry many VLANs using 802.1Q tags; inter-VLAN traffic requires a router.
- MPLS forwards on labels between the layer-2 and IP headers; its key value is traffic engineering, fast reroute and VPNs.
- Data centers use TORs, tiered switches, load balancers and border routers; Clos fabrics with ECMP fix the inter-rack bottleneck of plain hierarchies.
- Fetching a page chains DHCP, ARP, DNS, intra- and inter-domain routing, the TCP handshake and HTTP.
