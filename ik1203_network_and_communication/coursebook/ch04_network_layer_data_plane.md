# Chapter 4: The Network Layer: Data Plane

## Overview

The network layer provides host-to-host delivery and, unlike the transport and application layers, runs in every host and every router. Kurose and Ross split it into two parts: the data plane, which is the per-router job of moving a datagram from an input link to an output link, and the control plane, which coordinates those local decisions into end-to-end paths (Chapter 5). This chapter covers the data plane: what is physically inside a router, where queues form and how packets are scheduled, the IPv4 and IPv6 protocols and addressing (CIDR, DHCP, NAT), generalized "match-plus-action" forwarding as used in SDN and OpenFlow, and middleboxes. These topics explain where packet loss and delay actually happen, how an address leads to a forwarding decision, and how modern networks have become programmable.

## 4.1 Overview of Network Layer

- The sending host's network layer wraps transport-layer segments in datagrams and hands them to its first-hop router. The receiving host's network layer takes the segments out and passes them up.
- Routers have a truncated protocol stack (physical, link, network). They do not run transport or application protocols.

### 4.1.1 Forwarding and Routing: The Data and Control Planes

- **Forwarding** (data plane): the router-local action of moving a packet from an input link interface to the right output link interface. It happens on nanosecond timescales and is done in hardware. In the general case a packet may also be blocked or duplicated.
- **Routing** (control plane): the network-wide process that works out the end-to-end paths packets take. It happens on timescales of seconds and is usually done in software, using **routing algorithms**.
- Analogy: forwarding is getting through one highway interchange, and routing is planning the whole trip.
- **Forwarding table**: the router reads one or more header fields of an arriving packet, uses them to index the table, and the matching entry gives the output interface. Example: header value 0110 maps to interface 2.
- The control plane fills in the forwarding tables. In principle a human could configure every table by hand, but that would be slow and error-prone. This shows that forwarding and routing really are separate functions.

**Traditional control plane:** every router runs its own routing algorithm, and the routers exchange routing protocol messages with each other. Forwarding and routing are bundled together in each router.

**SDN control plane:** a physically separate remote controller (possibly in a data center, run by the ISP or a third party) computes the forwarding tables and installs them in the routers. The routers only forward. The data plane is the same in both approaches. The network is "software-defined" because the controller is software, and often open source.

### 4.1.2 Network Service Model

The service model defines what end-to-end delivery the network layer promises. Possible services include:

- Guaranteed delivery
- Guaranteed delivery with bounded delay
- In-order delivery
- Guaranteed minimal bandwidth
- Security (encrypting datagrams)

The Internet offers only **best-effort service**: no guarantee of delivery, order, delay, or bandwidth. Other architectures offered more. ATM guaranteed order, bounded delay, and minimum bandwidth, and Intserv proposed delay guarantees. Even so, best effort combined with adequate provisioning and adaptive applications such as DASH has proven good enough for streaming and real-time conferencing.

**Terminology:**
- Forwarding and switching are used as synonyms.
- A **packet switch** is the general term for any device that forwards based on header fields.
- A **link-layer switch** (layer 2) forwards on link-layer frame fields.
- A **router** (layer 3) forwards on network-layer datagram fields.

## 4.2 What's Inside a Router?

A router has four main components:

| Component | Role | Implementation |
|---|---|---|
| Input ports | Terminate the physical link, do link-layer processing, and look up the output port in the forwarding table. Control packets are sent to the routing processor. | Hardware |
| Switching fabric | Connects input ports to output ports, like a network inside the router | Hardware |
| Output ports | Buffer packets coming from the fabric and transmit them on the outgoing link (link and physical layers). Usually paired with an input port on the same line card. | Hardware |
| Routing processor | Control plane: runs routing protocols or talks to the SDN controller, computes or installs the forwarding table, handles management | Software on a CPU |

- **Why hardware?** At 100 Gbps, a 64-byte datagram arrives every 5.12 ns: $\frac{64 \times 8 \text{ bits}}{100 \times 10^9 \text{ bps}} = 5.12\ \text{ns}$. That is far too fast for software, and even more so when N ports share a line card.
- Control functions run on millisecond-to-second timescales, so software is fine for them.
- **Destination-based forwarding** uses only the destination IP address. **Generalized forwarding** may use many header fields (Section 4.4).

### 4.2.1 Input Port Processing and Destination-Based Forwarding

- The routing processor computes the forwarding table (or receives it from an SDN controller) and copies it to each line card over a separate bus. Each input port then holds a **shadow copy** and can make forwarding decisions locally, which avoids a central bottleneck.
- One table entry per 32-bit address (over 4 billion entries) is impossible. Tables instead store **prefixes**.

**Longest prefix matching example** (four links, 0 to 3):

| Prefix | Link interface |
|---|---|
| 11001000 00010111 00010 | 0 |
| 11001000 00010111 00011000 | 1 |
| 11001000 00010111 00011 | 2 |
| Otherwise | 3 |

- Destination 11001000 00010111 00010110 10100001 matches only the first 21-bit prefix, so it goes to **link 0**.
- Destination 11001000 00010111 00011000 10101010 matches entry 2 (24 bits) and entry 3 (21 bits). Under the **longest prefix matching rule** the most specific match wins, so it goes to **link 1**.
- Destination 11001000 00010111 00011001 ... matches only entry 3, so it goes to **link 2**.
- Anything else goes to the default, **link 3**.

**Fast lookup:**
- Lookup must finish in nanoseconds, so it needs hardware and smarter algorithms than a linear search, along with careful memory design (on-chip DRAM, SRAM used as a cache).
- **TCAMs (Ternary Content Addressable Memories)** return the matching entry in essentially constant time. Some routers hold over a million TCAM entries.

**Other input-port tasks:**
- Physical- and link-layer processing
- Checking the IP version, checksum, and TTL, and rewriting the checksum and TTL
- Updating management counters
- Queueing a packet if the fabric is busy

Lookup followed by sending to an output port is a special case of the general **match plus action** abstraction. The same idea appears in link-layer switches, firewalls (match and drop), and NAT (match and rewrite the port).

### 4.2.2 Switching

| Fabric type | How it works | Limitation | Example |
|---|---|---|---|
| Via memory | Early routers: the input port interrupts the CPU, which copies the packet into memory, looks it up, and copies it to the output buffer. Modern versions do the lookup on line cards and write into shared memory. | If memory can read or write B packets/s, throughput is below $B/2$ (each packet is written once and read once). Only one memory access at a time, so no parallel forwarding. | Cisco Catalyst 8500 |
| Via a bus | The input port adds an internal label naming the output port and puts the packet on a shared bus. All outputs see it, and only the labeled port keeps it (and strips the label). | One packet on the bus at a time, so switching speed is limited to the bus bandwidth. Adequate for LAN and enterprise routers. | Cisco 6500 (32 Gbps backplane) |
| Via interconnection network (crossbar) | 2N buses connect N inputs to N outputs. The fabric controller opens and closes crosspoints. A to Y and B to X can be transferred in parallel. | Non-blocking only if the output ports differ. Two packets headed for the same output means one waits at its input. | Cisco 12000 |

- **Multistage fabrics** (e.g., the three-stage non-blocking Cisco CRS) let packets from different inputs head toward the same output at the same time.
- **Parallel fabrics**: the input port splits a packet into K chunks, "sprays" them across K of N parallel fabrics, and the output port reassembles them.

### 4.2.3 Output Port Processing

The output port selects (schedules) and dequeues packets from its memory, then performs link-layer encapsulation and physical-layer transmission.

### 4.2.4 Where Does Queuing Occur?

Queues can form at both input and output ports, depending on traffic load, fabric speed, and line speed. When buffer memory runs out, packets are dropped. This is where packet loss in the network actually happens.

Model: N input ports and N output ports, all with line rate $R_{line}$, fixed-size packets, and a fabric transfer rate $R_{switch}$.

- If $R_{switch} \geq N \cdot R_{line}$, input queuing is negligible. Even when all N inputs send to the same output, the fabric clears each batch before the next one arrives.

**Input queueing and HOL blocking:**
- If the fabric is slower than this, packets wait at the inputs.
- In a crossbar with FCFS input queues, two head-of-queue packets may want the same output. One of them waits, and so does every packet behind it, even packets headed for an output that is idle. This is **head-of-the-line (HOL) blocking**.
- Under certain assumptions, HOL blocking makes input queues grow without bound once input load reaches only about **58%** of link capacity (Karol 1987).

**Output queueing:**
- Even with $R_{switch} = N \cdot R_{line}$, if all N inputs send to the same output, N packets arrive in the time it takes to transmit one. The output queue grows and can exhaust memory.
- Drop policies:
  - **Drop-tail**: drop the arriving packet.
  - Remove packets that are already queued.
  - Drop or mark packets early, before the buffer fills (for example with ECN bits), to signal congestion to senders. These proactive policies are **Active Queue Management (AQM)**. Examples are **RED** (Random Early Detection), **PIE**, and **CoDel**.
- Output queuing means a **packet scheduler** has to choose which queued packet to send next.

**How much buffering is enough?**

The classic rule of thumb (RFC 3439):

$$B = RTT \cdot C$$

Example: $C = 10$ Gbps and $RTT = 250$ ms give $B = 2.5$ Gbit of buffering.

With a large number N of independent TCP flows sharing the link (Appenzeller 2004):

$$B = \frac{RTT \cdot C}{\sqrt{N}}$$

In the core, N is large, so the required buffer is much smaller.

- Buffering cuts both ways. Larger buffers absorb bursts and reduce loss, but they increase queueing delay and make TCP slower to react to congestion. Ten times more buffer can mean ten times more per-hop delay.
- **Bufferbloat** is common at the network edge, where few flows share the link. Example: a home router takes 20 ms to transmit each packet, the RTT is 200 ms, and a burst of 25 packets arrives. ACK clocking then releases one new packet each time one leaves, so the queue stays at about 5 packets indefinitely. The link is fully used, but there is constant extra delay. DOCSIS 3.1 added an AQM mechanism (PIE) to fight bufferbloat.

### 4.2.5 Packet Scheduling

The scheduler decides the order in which queued packets are sent on the outgoing link.

| Discipline | Mechanism | Properties |
|---|---|---|
| FIFO / FCFS | Packets are sent in arrival order from a single queue | Simple. The link goes idle when the queue is empty. The drop policy handles overflow. |
| Priority queuing | Packets are classified into priority classes, each with its own queue. The scheduler always serves the highest-priority non-empty queue, FIFO within a class. | Example: network management or VoIP ahead of e-mail. **Non-preemptive**: a packet already being sent is not interrupted. Low-priority traffic can starve. |
| Round robin | Packets are classified, and the scheduler takes turns among classes (class 1, class 2, class 1, ...) | **Work-conserving**: if a class is empty, it moves straight to the next one, so the link is never idle while packets are waiting. |
| Weighted Fair Queuing (WFQ) | Generalized round robin. Class $i$ has weight $w_i$. | Class $i$ is guaranteed a share $\frac{w_i}{\sum_j w_j}$ of the link, where the sum is over classes with queued packets. Worst case (all classes active): throughput is at least $R \cdot \frac{w_i}{\sum_j w_j}$. Work-conserving. |

- The analysis above is idealized. In reality packets are discrete and a transmission is not interrupted once it starts.
- Because scheduling can favor some traffic classes, what ISPs are allowed to do is a policy question (net neutrality: no blocking, throttling, or paid prioritization in the 2015 FCC order, rolled back in 2017).

## 4.3 The Internet Protocol (IP): IPv4, Addressing, IPv6, and More

### 4.3.1 IPv4 Datagram Format

```
 0       4       8              16      19                     31
+-------+-------+---------------+-------------------------------+
|Version| HdrLen| Type of svc   |  Datagram length (bytes)      |
+-------+-------+---------------+-------+-----------------------+
|     16-bit Identifier         | Flags | 13-bit Fragment offset|
+---------------+---------------+-------+-----------------------+
| Time-to-live  | Upper-layer   |       Header checksum         |
|               | protocol      |                               |
+---------------+---------------+-------------------------------+
|                 32-bit Source IP address                      |
+---------------------------------------------------------------+
|               32-bit Destination IP address                   |
+---------------------------------------------------------------+
|                    Options (if any)                           |
+---------------------------------------------------------------+
|                    Data (payload)                             |
+---------------------------------------------------------------+
```

- **Version (4 bits):** tells the router how to interpret the rest of the header.
- **Header length (4 bits):** needed because options make the header variable-length. It is usually 20 bytes, since options are rare.
- **Type of service (8 bits):** separates traffic classes (e.g., real-time vs. FTP). Two of these bits are used for ECN.
- **Datagram length (16 bits):** header plus data, in bytes. The theoretical maximum is 65,535 bytes, but datagrams are usually 1,500 bytes or less so they fit in an Ethernet frame.
- **Identifier, flags, fragmentation offset:** used for **IP fragmentation**, where a large datagram is split into smaller ones that are reassembled at the destination. The 8th edition only names these fields and moved the detailed treatment to online "retired" material. IPv6 does not allow fragmentation at routers.
- **Time-to-live (TTL):** decremented by one at each router, and the datagram is dropped when it reaches 0. This stops datagrams from looping forever.
- **Protocol:** used at the destination to choose the transport protocol (6 = TCP, 17 = UDP). It binds the network layer to the transport layer, much as port numbers bind the transport layer to applications.
- **Header checksum:** the Internet checksum (1s complement sum of 16-bit words) computed over the header only. It must be recomputed at every router because TTL changes. Errors at both IP and TCP/UDP are checked because IP covers only the header while TCP/UDP covers the whole segment, and because the two layers do not always run together.
- **Source and destination IP addresses:** the destination is often found through DNS.
- **Options:** rarely used. They make the header variable-length and processing time unpredictable, so IPv6 dropped them from the base header.
- **Data:** usually a TCP or UDP segment, but it can also be something else, such as ICMP.
- Total overhead with TCP is 40 bytes: 20 bytes of IP header plus 20 bytes of TCP header.

### 4.3.2 IPv4 Addressing

**Interfaces and addresses:**
- An **interface** is the boundary between a host or router and a physical link. A host usually has one interface, while a router has one per link.
- IP addresses belong to **interfaces**, not to hosts or routers as a whole.
- An address is 32 bits, so there are $2^{32} \approx 4$ billion possible addresses.
- Addresses are written in **dotted-decimal** notation, e.g., 193.32.216.9 = 11000001 00100000 11011000 00001001.
- Addresses must be globally unique, except behind NATs, and part of each address is set by the subnet the interface is attached to.

**Subnets:**
- A **subnet** is a group of interfaces that can reach each other without going through a router. For example, three hosts and one router interface sharing 223.1.1.0/24.
- The **/24 notation (subnet mask)** says that the leftmost 24 bits are the subnet address.
- **Recipe:** detach every interface from its host or router. Each resulting isolated "island" of network is a subnet.
- Point-to-point links between routers are subnets too. Three routers linked in a triangle, each also serving a host LAN, give 6 subnets.

**CIDR (Classless Interdomain Routing):**
- An address is written a.b.c.d/x. The x high-order bits are the **network prefix**, and the remaining 32 - x bits identify devices within the organization. Those bits may be subnetted further.
- Routers outside the organization look only at the prefix, so a single table entry covers the whole organization.
- **Classful addressing** (before CIDR) allowed only /8, /16, and /24 (classes A, B, and C):
  - A class C network holds $2^8 - 2 = 254$ hosts, which is too few for many organizations.
  - A class B network holds 65,534 hosts, which is too many. An organization with 2,000 hosts that got a class B wasted over 63,000 addresses.
- **Address aggregation (route summarization):** an ISP advertises one prefix that covers all of its customers.
  - Fly-By-Night-ISP holds 200.23.16.0/20 and gives eight /23 blocks to Organizations 0 through 7.
  - If Organization 1 (200.23.18.0/23) moves to ISPs-R-Us, then ISPs-R-Us advertises 199.31.0.0/16 plus the more specific 200.23.18.0/23.
  - Longest prefix matching sends traffic for Organization 1 to ISPs-R-Us, while the /20 still attracts traffic for everyone else.
- **Broadcast address** 255.255.255.255 delivers a datagram to all hosts on the same subnet. Routers usually do not forward it further.

**Worked CIDR example (ISP block split into eight /23s):**

```
ISP block:      200.23.16.0/20   11001000 00010111 0001|0000 00000000
Organization 0: 200.23.16.0/23   11001000 00010111 0001000|0 00000000
Organization 1: 200.23.18.0/23   11001000 00010111 0001001|0 00000000
Organization 2: 200.23.20.0/23   11001000 00010111 0001010|0 00000000
...
Organization 7: 200.23.30.0/23   11001000 00010111 0001111|0 00000000
```

- A /20 contains $2^{32-20} = 4096$ addresses.
- Using 3 more bits (/20 to /23) gives $2^3 = 8$ blocks of $2^{9} = 512$ addresses each.
- Block $k$ starts at third octet $16 + 2k$.
- Additional check: the address 200.23.19.77 has third octet 19 = 00010011. Its first 23 bits match 200.23.18.0/23, so it belongs to Organization 1. The usable host range in that /23 is 200.23.18.1 to 200.23.19.254 (510 hosts).

**Obtaining a block of addresses:**
- An organization gets addresses from its ISP's larger block.
- ISPs get blocks from **regional Internet registries** (ARIN, RIPE, APNIC, LACNIC), which receive them from **ICANN**. ICANN also manages the DNS root servers and domain names.

**Obtaining a host address: DHCP**
- Router addresses are usually configured manually. Hosts usually get theirs from **DHCP (Dynamic Host Configuration Protocol)**, which can hand out the same address every time or a temporary one.
- Besides the IP address, DHCP provides the **subnet mask**, the **first-hop router (default gateway)**, and the **local DNS server**.
- DHCP is described as "plug-and-play" or "zeroconf". It suits mobile users who join and leave networks often.
- DHCP is client-server. If a subnet has no DHCP server, a **relay agent** (usually the router) forwards requests to one.
- Lease renewal lets a client keep its address past the original lease.
- Drawback: moving to a new subnet means a new IP address, so ongoing TCP connections cannot survive the move (mobility is covered in Chapter 7).

The four-message exchange runs over UDP (server port 67, client port 68):

| Step | Message | Source to destination | Content |
|---|---|---|---|
| 1 | **DHCP discover** | 0.0.0.0:68 to 255.255.255.255:67 (broadcast) | Client looks for a server, with a transaction ID |
| 2 | **DHCP offer** | server:67 to 255.255.255.255:68 (broadcast) | Proposed IP (yiaddr), network mask, lease time, server ID, transaction ID. Several servers may send offers. |
| 3 | **DHCP request** | 0.0.0.0:68 to 255.255.255.255:67 | Client picks one offer and echoes its parameters |
| 4 | **DHCP ACK** | server:67 to 255.255.255.255:68 | Server confirms. The client can now use the address for the lease period. |

The offer is broadcast because the client has no IP address yet.

### 4.3.3 Network Address Translation (NAT)

**Why NAT:** without it, every home or small-office device would need an ISP-allocated address, and the block would have to grow with the network. NAT avoids this and hides the internal address management.

**Private address space:**
- The home network uses **private address space** (RFC 1918), e.g., 10.0.0.0/8. Private addresses only have meaning inside their own realm, and many networks reuse the same ranges.
- The NAT router looks to the outside world like **a single device with a single public IP address**, e.g., 138.76.29.7.
- The router typically gets its public address from the ISP's DHCP server and runs its own DHCP server for the LAN.

**NAT translation table:** each entry maps a (WAN IP, WAN port) pair to a (LAN IP, LAN port) pair. Example:

1. Host 10.0.0.1, port 3345, sends a request to web server 128.119.40.186, port 80.
2. The NAT picks an unused port, 5001. It rewrites the source to 138.76.29.7:5001 and adds the entry (138.76.29.7:5001 â†” 10.0.0.1:3345).
3. The server replies to 138.76.29.7:5001.
4. The NAT looks up the destination IP and port, rewrites the destination to 10.0.0.1:3345, and forwards the packet into the LAN.

- The 16-bit port field allows more than 60,000 simultaneous connections per public address.

**Criticisms:**
- Port numbers are meant to address processes, not hosts.
- Servers and P2P peers behind a NAT cannot easily accept incoming connections. **NAT traversal** techniques address this.
- Architectural purists object that routers should only process up to layer 3 and should not modify addresses or ports.

**Firewalls and IDS (security sidebar):** firewalls filter on header fields and can track TCP connection state. An IDS does deep packet inspection against attack signatures and raises alerts, and an IPS also blocks the matching packets. Neither stops attacks with unknown signatures.

### 4.3.4 IPv6

**Motivation:**
- The 32-bit address space was running out. IANA handed its last unallocated IPv4 pool to a regional registry in February 2011.
- The redesign was also a chance to improve the header based on experience with IPv4.

**Major changes:**
- **Expanded addressing:** addresses grow from 32 to 128 bits. IPv6 adds **anycast** addresses (delivery to any one member of a group) alongside unicast and multicast.
- **Streamlined 40-byte fixed header:** allows faster processing, with a more flexible encoding for options.
- **Flow labeling:** marks packets belonging to a "flow" that needs special handling, such as audio or video. The exact meaning of a flow was left loosely defined.

**IPv6 header fields:**

```
+-------+---------------+---------------------------------------+
|Version| Traffic class |           Flow label (20 bits)        |
+-------+---------------+-------------+-------------+-----------+
|      Payload length (16 bits)       | Next header | Hop limit |
+-------------------------------------+-------------+-----------+
|                 Source address (128 bits)                     |
+---------------------------------------------------------------+
|              Destination address (128 bits)                   |
+---------------------------------------------------------------+
|                           Data                                |
+---------------------------------------------------------------+
```

- Version is 6 (writing 4 does not produce a valid IPv4 datagram). Traffic class works like IPv4 TOS, and payload length counts the bytes after the 40-byte header.
- Next header names the upper-layer protocol or an extension header, using IPv4 protocol numbers. Hop limit behaves like TTL.

**IPv4 vs IPv6 header comparison:**

| Aspect | IPv4 | IPv6 |
|---|---|---|
| Address size | 32 bits | 128 bits |
| Header length | Variable, 20 bytes or more (header length field) | Fixed 40 bytes |
| Service differentiation | Type of service | Traffic class + flow label |
| Loop prevention | TTL | Hop limit |
| Upper-layer identifier | Protocol | Next header (same values) |
| Fragmentation | At routers (identifier, flags, offset) | Only at source and destination. A router drops oversized packets and sends ICMP "Packet Too Big". |
| Header checksum | Yes, recomputed every hop | Removed (transport and link layers already check) |
| Options | In header (variable length) | Moved to extension headers chained through "next header" |
| Anycast | No | Yes |

**Why fields were removed:** fragmentation at routers and per-hop checksum recomputation are both slow. Moving or removing them speeds up forwarding.

**Transition from IPv4 to IPv6:**
- New systems can be dual-capable, but already-deployed IPv4-only systems cannot handle IPv6 datagrams.
- A **flag day** (everyone upgrades at the same moment) is infeasible with billions of devices.
- **Tunneling** (RFC 4213) is the widely adopted approach:
  - Two IPv6 nodes (B and E) are separated by IPv4 routers, which form the "tunnel".
  - B places the **entire IPv6 datagram in the payload of an IPv4 datagram** addressed to E.
  - The IPv4 routers forward it like any other datagram.
  - E sees **protocol number 41** in the IPv4 header, extracts the IPv6 datagram, and forwards it normally.
  - Logically, B and E look like directly connected IPv6 neighbors.
- **Adoption:** about 25% of Google clients use IPv6, and 3GPP specifies IPv6 for mobile multimedia.
- **Lesson:** network-layer protocols are very hard to change (like replacing a house's foundation), while new application-layer protocols spread quickly (like a new coat of paint).

## 4.4 Generalized Forwarding and SDN

**Generalized match-plus-action:**
- Destination-based forwarding is a narrow case of "match plus action". In **generalized forwarding**, the match can use many header fields across layers 2, 3, and 4.
- The action can be:
  - Forward to one or more ports
  - Load-balance across ports
  - Rewrite header fields (as NAT does)
  - Drop or block (as a firewall does)
  - Send to a server for further processing (as DPI does)
- Since matching may use link- or network-layer addresses, the devices are called **packet switches** rather than routers or switches.
- In practice, a **remote controller** computes, installs, and updates the match-plus-action tables.

**OpenFlow flow tables:**
- The chapter uses **OpenFlow 1.0**, the standard that pioneered match-plus-action and SDN controllers. Its table is called the **flow table**.
- Each entry has:
  - **Header field values** to match. Matching is done in TCAM hardware, and a packet that matches nothing is dropped or sent to the controller.
  - **Counters**, such as packets matched and time since the last update.
  - **Actions** to apply on a match.
- The flow table works as an **API** for programming the switch. Programming many switches together produces network-wide behavior.

### 4.4.1 Match

OpenFlow 1.0 can match on the ingress port plus 11 header fields, 12 values in all:

| Layer | Fields |
|---|---|
| Switch | Ingress port |
| Link (L2) | Source MAC, destination MAC, EtherType, VLAN ID, VLAN priority |
| Network (L3) | IP source, IP destination, IP protocol, IP TOS |
| Transport (L4) | TCP/UDP source port, TCP/UDP destination port |

- Matching across three layers deliberately breaks strict layering. The same device can act as a layer-2 switch or a layer-3 router.
- Later OpenFlow versions allow 41 matchable fields.
- **Wildcards:** e.g., 128.119.\*.\* matches any address whose first 16 bits are 128.119.
- **Priority:** if several entries match, the highest-priority entry's action is used.
- Not every field can be matched. TTL and datagram length cannot, for example. This is a deliberate trade-off between functionality and complexity, in line with Lampson's advice that an interface should capture only the essentials.

### 4.4.2 Action

Each entry has zero or more actions, applied in the order listed:

| Action | Description |
|---|---|
| Forward | To one physical port, broadcast to all ports except the incoming one, or multicast to a set of ports. Can also encapsulate the packet and send it to the controller, which may install new rules and send it back. |
| Drop | An entry with no action means the matched packet is dropped |
| Modify-field | Rewrite any of 10 header fields (all the L2, L3, and L4 fields above except IP protocol) before forwarding |

### 4.4.3 OpenFlow Examples of Match-plus-action in Action

Example topology:
- Switches s1, s2, and s3, each with interfaces 1 to 4, connected to an OpenFlow controller
- Hosts h1 (10.1.0.1) and h2 (10.1.0.2) on s1
- Hosts h3 (10.2.0.3) and h4 (10.2.0.4) on s2
- Hosts h5 (10.3.0.5) and h6 (10.3.0.6) on s3

**Example 1: simple forwarding.** Traffic from h5 and h6 to h3 and h4 should go s3 â†’ s1 â†’ s2, avoiding the direct s3â€“s2 link.

| Switch | Match | Action |
|---|---|---|
| s3 | IP Src = 10.3.\*.\*; IP Dst = 10.2.\*.\* | Forward(3) |
| s1 | Ingress port = 1; IP Src = 10.3.\*.\*; IP Dst = 10.2.\*.\* | Forward(4) |
| s2 | Ingress port = 2; IP Dst = 10.2.0.3 | Forward(3) |
| s2 | Ingress port = 2; IP Dst = 10.2.0.4 | Forward(4) |

**Example 2: load balancing.** At s2, traffic from h3 to 10.1.\*.\* uses the direct s2â€“s1 link, while traffic from h4 to 10.1.\*.\* goes through s3. Destination-based forwarding cannot do this, because the decision depends on the source (here, the ingress port).

| Switch | Match | Action |
|---|---|---|
| s2 | Ingress port = 3; IP Dst = 10.1.\*.\* | Forward(2) |
| s2 | Ingress port = 4; IP Dst = 10.1.\*.\* | Forward(1) |

Matching entries are also needed at s1 (deliver to h1 or h2) and at s3 (send traffic arriving on interface 4 out toward s1).

**Example 3: firewalling.** s2 should accept only traffic from hosts on s3.

| Switch | Match | Action |
|---|---|---|
| s2 | IP Src = 10.3.\*.\*; IP Dst = 10.2.0.3 | Forward(3) |
| s2 | IP Src = 10.3.\*.\*; IP Dst = 10.2.0.4 | Forward(4) |

With no other entries, any other traffic matches nothing and is not forwarded to h3 or h4.

**Further uses and P4:**
- Flow tables can also build **virtual networks**: logically separate networks sharing the same physical switches and links.
- Flow tables are a limited form of programmability. **P4** (Programming Protocol-independent Packet Processors) is a full language for line-rate packet processing, with variables, arithmetic, and conditionals.
- The controllers and the switch-controller protocol are covered in Section 5.5.

## 4.5 Middleboxes

A **middlebox** (RFC 3234) is any intermediary box on the data path between source and destination that performs functions other than standard IP forwarding. Earlier examples include Web caches, TCP connection splitters, NAT, firewalls, and IDS. Generalized forwarding lets routers do firewalling and load balancing themselves.

There are three broad categories:

| Category | Examples |
|---|---|
| NAT translation | Private addressing by rewriting IP addresses and port numbers |
| Security services | Firewalls (block on header fields, or redirect for DPI), IDS (pattern detection and filtering), application-level e-mail filters (spam, phishing) |
| Performance enhancement | Compression, content caching, load balancing of service requests across servers |

**Operations and cost:**
- Each separate box needs its own hardware, software stack, and management skills, which raises capital and operating costs.
- **Network Function Virtualization (NFV)** runs these functions as software on commodity compute, storage, and network hardware with a common software stack, similar to the SDN approach.
- Another option is to outsource middlebox functions to the cloud.

**Architectural tension:**
- The classic Internet kept a clean split: routers in the core looked only at IP headers, while transport and applications ran at the edge.
- Middleboxes break this split. NAT rewrites L3 and L4 fields, firewalls inspect L3 to L7, and e-mail gateways filter message content.
- Some consider middleboxes an "architectural abomination". Others argue they exist for permanent reasons and will become more common.

**Architectural principles (sidebar):**
- RFC 1958: the goal is connectivity, the tool is IP, and intelligence is end to end rather than hidden in the network.
- **IP hourglass:** IP is the single "narrow waist" every device must implement, which lets very different link technologies join the Internet. Middleboxes may be widening it.
- **End-to-end argument** (Saltzer et al., 1984): put a function at the endpoints if only they can implement it completely and correctly. In-network versions may still help performance. For example, reliable delivery must be end to end (TCP), since per-link error control cannot catch every loss.

## 4.6 Summary

The chapter covered the per-router functions of the network layer: router internals (input/output ports, destination-based lookup, the switching fabric, queue management), traditional destination-based IP forwarding versus generalized forwarding on many header fields, IPv4/IPv6 and addressing, and finally middleboxes and the broader Internet architecture. Chapter 5 continues with the control plane.

- The data plane is the per-router forwarding function. The network-wide routing done by the control plane is the subject of Chapter 5.
- Routers do hardware prefix lookups, move packets through a fabric, and queue and schedule them at the ports. Queues are where loss and delay happen.
- IPv4 with CIDR, DHCP, and NAT underpins today's Internet. IPv6 fixes address exhaustion and is deployed through tunneling.
- Generalized match-plus-action forwarding (OpenFlow, SDN) and middleboxes extend the data plane beyond destination-based forwarding.

## Key Terms

| Term | Definition |
|---|---|
| Data plane | Per-router functions that forward a datagram from an input link to an output link |
| Control plane | Network-wide logic (routing protocols or an SDN controller) that decides paths and fills forwarding tables |
| Forwarding | Router-local transfer of a packet from input interface to output interface (nanoseconds, hardware) |
| Routing | Network-wide computation of end-to-end paths (seconds, software) |
| Forwarding table | Table that maps header values (e.g., destination prefix) to an output interface |
| Software-defined networking (SDN) | Architecture where a remote software controller computes and installs forwarding tables in the devices |
| Best-effort service | The Internet's service model: no guarantees on delivery, order, delay, or bandwidth |
| Switching fabric | Internal interconnect that moves packets from input ports to output ports |
| Longest prefix matching | When several table entries match, use the one with the longest (most specific) prefix |
| TCAM | Ternary content-addressable memory that does prefix lookups in roughly constant time |
| Crossbar switch | Fabric of 2N buses with crosspoints that allows parallel transfers to different outputs |
| HOL blocking | A packet in an input queue waits behind a blocked head-of-queue packet even though its own output is free |
| Active queue management (AQM) | Dropping or marking packets before the buffer is full to signal congestion (RED, PIE, CoDel) |
| Bufferbloat | Persistent, excessive queueing delay caused by oversized buffers at a bottleneck |
| Work-conserving scheduler | Never leaves the link idle while any packet is queued |
| Weighted fair queuing (WFQ) | Round robin with weights. Class $i$ gets at least a fraction $w_i/\sum w_j$ of the link rate |
| Time-to-live (TTL) | IPv4 hop counter, decremented per router. The datagram is dropped at 0 |
| Interface | Boundary between a host or router and a physical link. IP addresses are assigned to interfaces |
| Subnet | Set of interfaces reachable from each other without going through a router, sharing a prefix (e.g., 223.1.1.0/24) |
| CIDR | Classless Interdomain Routing: a.b.c.d/x addressing with an arbitrary prefix length |
| Address aggregation | Advertising one prefix that covers many smaller blocks (route summarization) |
| Classful addressing | Pre-CIDR scheme with only /8, /16, /24 networks (classes A, B, C) |
| DHCP | Protocol that gives a host an IP address, mask, gateway, and DNS server (discover, offer, request, ACK) |
| NAT | Rewrites private addresses and ports to one public address using a translation table |
| Private address space | Ranges reserved by RFC 1918 (e.g., 10.0.0.0/8) that are meaningful only within a local realm |
| IPv6 | IP version with 128-bit addresses, a fixed 40-byte header, flow labels, and no router fragmentation or checksum |
| Tunneling | Carrying an entire IPv6 datagram as the payload of an IPv4 datagram (protocol 41) across IPv4 routers |
| Match-plus-action | Generalized forwarding: match header fields from several layers, then forward, drop, modify, or send to the controller |
| Flow table | OpenFlow match-plus-action table of header-match fields, counters, and actions |
| Middlebox | Any data-path box doing more than standard IP forwarding (NAT, firewall, IDS, cache, load balancer) |
| NFV | Network function virtualization: middlebox functions as software on commodity hardware |
| End-to-end argument | Put functions at the endpoints when only they can implement them completely and correctly |

## Key Takeaways

- Forwarding (local, nanoseconds, hardware, data plane) is different from routing (network-wide, seconds, software, control plane). In SDN the control plane runs on a remote controller, and the data plane stays the same.
- A router has input ports (lookup), a switching fabric, output ports (queueing and scheduling), and a routing processor. Line rates force the data plane into hardware: a 64-byte packet at 100 Gbps leaves only 5.12 ns of processing time.
- Longest prefix matching picks the most specific matching entry. It is what makes aggregation work alongside more specific routes (for example, an organization that moved to another ISP).
- Switching via memory gives throughput below $B/2$, bus switching is limited to the bus speed, and a crossbar allows parallel transfers unless two packets contend for the same output.
- Input queues suffer HOL blocking (unbounded queues at about 58% load). Output queues build up when many inputs feed one output, even with an $N\times$ faster fabric. Drops occur in these queues.
- Buffer sizing: $B = RTT \cdot C$ classically, and $B = RTT \cdot C/\sqrt{N}$ with many flows. Too much buffering causes bufferbloat, and AQM (RED, PIE, CoDel) helps.
- Scheduling: FIFO, non-preemptive priority, work-conserving round robin, and WFQ, which guarantees class $i$ at least $R \cdot w_i/\sum_j w_j$.
- IPv4 header: 20 bytes without options. TTL is decremented per hop, so the header checksum is recomputed per hop. The protocol field (6 = TCP, 17 = UDP) links IP to the transport layer.
- CIDR a.b.c.d/x: a block of size $2^{32-x}$ can be split into $2^k$ sub-blocks of prefix length $x+k$. A subnet is found by detaching interfaces and identifying the resulting islands.
- DHCP uses four broadcast messages over UDP 67/68 (discover, offer, request, ACK) and provides the address, mask, gateway, and DNS server with a lease. NAT maps (public IP, port) to (private IP, port) through a translation table.
- IPv6: 128-bit addresses, fixed 40-byte header, no router fragmentation (ICMP Packet Too Big instead), no header checksum, and options moved to extension headers. The transition uses tunneling with IPv4 protocol number 41.
- OpenFlow flow table entries hold match fields (L2 to L4, wildcards, priority), counters, and actions (forward, drop, modify-field). This enables source-based load balancing and firewalling that destination-based forwarding cannot do. Middleboxes and NFV challenge the end-to-end principle.
