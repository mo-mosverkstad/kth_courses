# Chapter 1: Computer Networks and the Internet

## Overview

This chapter is a broad tour of computer networking that sets up the vocabulary and mental models used in the rest of the book. It describes the Internet in two ways: as a collection of hardware and software components, and as an infrastructure that provides services to distributed applications. It then moves from the network edge (hosts, access networks, physical media) into the network core (packet switching, circuit switching, and the ISP hierarchy). The second half introduces quantitative models for delay, loss, and throughput, the layered protocol architecture and encapsulation, common security threats, and a short history of the Internet. The formulas introduced here (L/R, d/s, La/R, minimum of link rates) recur in problems throughout the course.

## 1.1 What Is the Internet?

### 1.1.1 A Nuts-and-Bolts Description

- The Internet interconnects billions of devices. Every device at the edge (PC, server, phone, TV, thermostat, car) is a **host** or **end system**.
- End systems are joined by **communication links** (coax, copper, fiber, radio) and **packet switches**. A link's speed is its **transmission rate** in bits/s.
- The sender splits data into segments and adds headers, producing **packets**, which are reassembled at the destination.
- The two main packet switches are **routers** (mostly in the core) and **link-layer switches** (mostly in access networks). The sequence of links and switches a packet crosses is its **route** or **path**.
- The book's analogy: packets are trucks, links are roads, switches are intersections, end systems are buildings.
- End systems connect through **ISPs** (residential cable/telephone, corporate, university, public WiFi, cellular). Each ISP is itself a network; lower-tier ISPs connect via national and international upper-tier ISPs. Every ISP is managed independently but runs IP and follows common naming and addressing conventions.
- **Protocols** control sending and receiving. **TCP** and **IP** are the most important; IP defines the packet format. Together the main protocols are called **TCP/IP**.
- **Standards** enable interoperability. The **IETF** publishes Internet standards as **RFCs** (nearly 9000, defining TCP, IP, HTTP, SMTP, and more). **IEEE 802** standardizes link technologies such as Ethernet and WiFi.

### 1.1.2 A Services Description

- The Internet is also an **infrastructure that provides services to distributed applications** (Web, e-mail, streaming, messaging, games), so called because they involve multiple end systems exchanging data.
- Applications run **on end systems, not in packet switches**. Switches move data without caring which application produced it.
- End systems provide a **socket interface**: the rules a program follows to ask the Internet to deliver data to a program on another end system. Like the postal service (addressed, stamped envelope in a mailbox), the Internet has an interface and offers several service options to choose from (Chapter 2).

### 1.1.3 What Is a Protocol?

- Human analogy (Figure 1.2): asking for the time involves a greeting, a reply, a question, and an answer; actions depend on the replies or on events such as no reply. Parties running different protocols cannot accomplish anything.
- Network protocols work the same way between hardware or software components: NIC protocols control bits on a wire, congestion control sets sending rates, routing protocols pick paths.
- Web example: TCP connection request, connection reply, GET message, file returned.
- Definition: a protocol defines **the format and the order of messages** exchanged between two or more communicating entities, **and the actions taken** on transmission and/or receipt of a message or other event.

## 1.2 The Network Edge

- End systems include desktops, servers, and mobile devices. They are called hosts because they run application programs.
- Hosts are informally **clients** (laptops, phones) or **servers** (powerful machines that store and distribute content). Most servers live in **data centers**, where commodity hosts ("blades") are stacked in racks and interconnected by a data center network (Chapter 6).

### 1.2.1 Access Networks

The **access network** physically connects an end system to the first router on its path, the **edge router**.

**Home access**

- **DSL**: provided by the telephone company over existing twisted-pair lines. The home DSL modem converts data to high-frequency tones; the **DSLAM** in the central office (CO) converts them back. The line is shared by frequency-division multiplexing:
  - 0 to 4 kHz: two-way telephone
  - 4 to 50 kHz: upstream data
  - 50 kHz to 1 MHz: downstream data
  - A splitter at the home separates voice and data.
  - Rates are **asymmetric** (e.g. 24 or 52 Mbps down, 3.5 or 16 Mbps up). Achievable rate drops with distance to the CO (about 5 to 10 miles maximum), wire gauge, and interference.
- **Cable**: reuses cable TV infrastructure. Fiber connects the **head end** to neighborhood nodes, coax runs to the homes (500 to 5,000 per node), hence **hybrid fiber coax (HFC)**. The **CMTS** at the head end plays the DSLAM's role. DOCSIS 3.0 allows 1.2 Gbps down and 100 Mbps up.
  - Cable is a **shared broadcast medium**: all downstream packets reach every home, and homes share the upstream channel, which needs a **multiple access protocol** to avoid collisions. Simultaneous heavy users each get much less than the aggregate rate.
- **FTTH**: fiber from the CO to the home, with potential Gbps rates. Fibers are usually shared and split near homes using an **AON** (active, essentially switched Ethernet) or a **PON** (passive). In a PON, each home's **ONT** connects to a splitter that combines up to about 100 homes onto one fiber to the **OLT** in the CO; downstream packets are replicated at the splitter.
- **5G fixed wireless**: a base station uses beam-forming to reach a home modem, avoiding cabling.

**Enterprise and home LANs**

- **Ethernet**: twisted pair to an Ethernet switch; users get 100 Mbps to tens of Gbps, servers 1 to 10 Gbps.
- **WiFi (IEEE 802.11)**: devices talk to an **access point** within tens of meters; shared rates above 100 Mbps.
- A typical home network combines broadband access with a home router, a wireless AP, and wired and wireless devices (Figure 1.9).

**Wide-area wireless**

- Cellular (3G, 4G LTE, 5G) connects through a provider's **base station** within tens of kilometers. 4G gives up to about 60 Mbps in practice.

### 1.2.2 Physical Media

- A bit crosses many **transmitter-receiver pairs**, each sending electromagnetic waves or optical pulses over a medium that may differ per hop.
- **Guided media** carry waves along a solid medium; **unguided media** let them propagate through air or space.
- Installation labor usually costs far more than the cable, so buildings often get several media types at once.

| Medium | Key characteristics |
|---|---|
| Twisted-pair copper | Cheapest and most common; twisting reduces interference. UTP LANs run 10 Mbps to 10 Gbps (Cat 6a: 10 Gbps up to 100 m). Also used by dial-up and DSL. |
| Coaxial cable | Two concentric conductors; high rates; used for cable TV/Internet; can be a shared medium. |
| Fiber optics | Light pulses; up to hundreds of Gbps; immune to EM interference; low attenuation up to 100 km; hard to tap. Dominant for long-haul and backbone. OC-n rate = n x 51.8 Mbps. Optics cost limits short-haul use. |
| Terrestrial radio | No wires, penetrates walls, supports mobility. Suffers path loss, shadow fading, multipath fading, interference. Ranges: very short (1 to 2 m), local (10 m to a few hundred m), wide area (tens of km). |
| Satellite radio | Geostationary at 36,000 km, about 280 ms propagation delay, hundreds of Mbps. LEO satellites orbit lower, move across the sky, and need many satellites for coverage. |

## 1.3 The Network Core

The **network core** is the mesh of packet switches and links interconnecting end systems.

### 1.3.1 Packet Switching

- Long application **messages** are split into **packets**, each sent over every link at the link's full rate. A packet of $L$ bits on a link of rate $R$ bits/s takes $L/R$ seconds to transmit.

**Store-and-forward transmission**

- A switch must receive the **entire packet** before it starts transmitting it onto the outgoing link.
- Figure 1.11 (one router, ignoring propagation): one packet arrives at $2L/R$; three back-to-back packets all arrive by $4L/R$ thanks to pipelining.
- One packet over $N$ links of rate $R$ ($N-1$ routers):

$$d_{\text{end-to-end}} = N \frac{L}{R}$$

- $P$ packets over $N$ links: $(N + P - 1)\frac{L}{R}$, since each extra packet arrives one $L/R$ after the previous one.

**Queuing delays and packet loss**

- Each outgoing link has an **output buffer**. A packet finding the link busy waits, incurring a variable **queuing delay** that depends on congestion.
- If the finite buffer is full, **packet loss** occurs (the arriving or a queued packet is dropped).
- Figure 1.12: A and B send on 100 Mbps links into a router with a 15 Mbps outgoing link; if their combined rate briefly exceeds 15 Mbps, packets queue.

**Forwarding tables and routing protocols**

- Each end system has a hierarchical **IP address**, carried in the packet header as the destination.
- Each router's **forwarding table** maps destination addresses (or portions of them) to outbound links. The book compares this to a driver asking for directions at successive gas stations, each looking only at part of the address.
- **Routing protocols** set forwarding tables automatically, for example by computing shortest paths (Chapter 5).

### 1.3.2 Circuit Switching

- **Circuit switching** reserves resources (buffers, link rate) along the path for the whole session; packet switching uses resources **on demand**, so packets may queue. Analogy: a restaurant requiring reservations versus one where you may have to wait.
- Telephone networks are circuit switched: the network sets up a **circuit**, switches keep **connection state**, and a constant rate is guaranteed.
- Figure 1.13: links with four circuits each; with 1 Mbps links, each connection gets 250 kbps.
- The Internet makes a **best effort** to deliver packets but gives no guarantees.

**Multiplexing**

- **FDM**: the link spectrum is split into frequency bands, one per connection (telephone bands are about 4 kHz; this width is the **bandwidth**). FM radio is another example.
- **TDM**: time is divided into fixed-length **frames** with a fixed number of **slots**; each connection gets one slot per frame. Circuit rate = frames/s x bits/slot, e.g. $8000 \times 8 = 64$ kbps.
- With FDM a circuit continuously gets part of the bandwidth; with TDM it periodically gets all of it for one slot (Figure 1.14).
- Drawbacks: reserved capacity is wasted during silent periods, and end-to-end setup needs complex signaling.

**Worked example**: 640,000 bits over TDM with 24 slots on 1.536 Mbps links, 500 ms setup.

- Circuit rate $= 1.536\text{ Mbps}/24 = 64$ kbps; transmission $= 640{,}000/64{,}000 = 10$ s; total $= 10.5$ s plus propagation. Transmission time does not depend on the number of links.

**Packet switching versus circuit switching**

- Critics note that packet switching's variable delays hurt real-time services. Proponents argue it shares capacity better and is simpler and cheaper.
- **Example 1**: 1 Mbps link, each user active 10% of the time at 100 kbps.
  - Circuit switching supports $1\text{ Mbps}/100\text{ kbps} = 10$ users.
  - Packet switching with 35 users: $P(\ge 11 \text{ active}) \approx 0.0004$, using the binomial distribution $\sum_{k=11}^{35}\binom{35}{k}0.1^k 0.9^{35-k}$. So almost always the load fits in 1 Mbps, giving near-circuit performance for over three times as many users. This is **statistical multiplexing**.
- **Example 2**: 10 users; one sends 1,000 packets of 1,000 bits. TDM (10 slots of 1,000 bits per frame) needs 10 s; packet switching uses the full link and needs 1 s.
- Core difference: circuit switching **pre-allocates** regardless of demand; packet switching **allocates on demand** among those with data. The trend is toward packet switching.

| Aspect | Circuit switching | Packet switching |
|---|---|---|
| Resource allocation | Reserved for session (FDM/TDM) | On demand, per packet |
| Setup and state | Call setup, per-connection state in switches | No setup or reservation |
| Rate guarantee | Constant, guaranteed | Best effort |
| Delay and loss | Predictable, no queuing | Variable queuing delay, possible loss |
| Bursty traffic | Inefficient, idle capacity wasted | Efficient, statistical multiplexing |
| Example | Traditional telephone network | The Internet |

### 1.3.3 A Network of Networks

Access ISPs must be interconnected, but a full mesh is far too costly. The book builds today's structure incrementally:

- **Structure 1**: one global **transit ISP** connects all access ISPs. Access ISPs are **customers** that pay the **provider**.
- **Structure 2**: several competing global transit ISPs, which must interconnect. A two-tier hierarchy.
- **Structure 3**: multi-tier. Access ISPs pay **regional ISPs**, which pay **tier-1 ISPs** (about a dozen, e.g. Level 3, AT&T, Sprint, NTT). Tier-1 ISPs pay no one. Some countries add levels (China: city, provincial, national).
- **Structure 4** adds:
  - **PoPs**: router groups in a provider network where customers connect (at every level except access).
  - **Multi-homing**: connecting to two or more providers for resilience.
  - **Peering**: nearby same-level ISPs interconnect directly, usually **settlement-free**, to cut transit costs; tier-1 ISPs also peer with each other.
  - **IXPs**: third-party facilities where many ISPs peer (over 600 exist).
- **Structure 5** (today, Figure 1.15) adds **content-provider networks** such as Google's private global network. It carries only Google traffic and bypasses upper tiers by peering with lower-tier ISPs directly or at IXPs, while still buying transit from tier-1 ISPs. This lowers costs and gives more control over service delivery.
- The structure is driven largely by economics and policy rather than performance.

## 1.4 Delay, Loss, and Throughput in Packet-Switched Networks

Real networks limit throughput, introduce delay, and lose packets. This section quantifies all three.

### 1.4.1 Overview of Delay in Packet-Switched Networks

At each node (Figure 1.16, router A forwarding to B) a packet experiences:

- **Processing delay** $d_{proc}$: header examination, output-link lookup, bit-error checks. Microseconds or less.
- **Queuing delay** $d_{queue}$: waiting for earlier packets in the output queue. Zero to milliseconds, depending on load.
- **Transmission delay** $d_{trans} = L/R$, where $L$ is packet length (bits) and $R$ the link rate (bits/s). Time to push all bits onto the link.
- **Propagation delay** $d_{prop} = d/s$, where $d$ is link length (m) and $s$ the propagation speed, about $2 \times 10^8$ to $3 \times 10^8$ m/s. Milliseconds in wide-area networks.

$$d_{nodal} = d_{proc} + d_{queue} + d_{trans} + d_{prop}$$

**Transmission versus propagation**

- Transmission delay depends on packet size and link rate, not distance. Propagation delay depends on distance and medium, not packet size or rate.
- Caravan analogy (Figure 1.17): 10 cars (bits) form a caravan (packet); tollbooths (routers) 100 km apart serve one car per 12 s; cars drive at 100 km/h. Serving the caravan takes 2 min (transmission), driving to the next booth takes 60 min (propagation), total 62 min.
- If service is slower than travel (one car per minute, 1,000 km/h: 10 min vs 6 min), early cars reach the next booth before the last ones leave. Likewise, a packet's first bits can reach the next router while later bits are still being sent.
- Magnitudes vary: $d_{prop}$ is tiny on a campus but hundreds of ms over geostationary satellite; $d_{trans}$ is negligible at 10 Mbps and above but large on dial-up; $d_{proc}$ is usually negligible but caps a router's forwarding rate.

### 1.4.2 Queuing Delay and Packet Loss

- Queuing delay varies per packet (of 10 simultaneous arrivals, the first waits zero, the last waits nine transmission times), so it is described statistically.
- With average arrival rate $a$ (packets/s), packet size $L$ (bits), and link rate $R$ (bits/s), the **traffic intensity** is

$$\frac{La}{R}$$

- If $La/R > 1$, the queue grows without bound and delay approaches infinity. Golden rule: **design so traffic intensity is no greater than 1**.
- If $La/R \le 1$, the arrival pattern matters:
  - One packet every $L/R$ s: no queuing.
  - Bursts of $N$ packets every $(L/R)N$ s: the $n$-th waits $(n-1)L/R$, average $\frac{(N-1)L}{2R}$.
  - Random arrivals: $La/R$ alone does not determine delay but gives good intuition.
- Figure 1.18: average queuing delay is near zero for low intensity and **grows steeply as $La/R$ approaches 1**; a small load increase near 1 causes a large delay increase.
- **Packet loss**: finite queues mean a packet arriving at a full buffer is **dropped**. Loss rises with traffic intensity, so node performance is measured by delay and loss probability. Lost packets may be retransmitted end to end.

### 1.4.3 End-to-End Delay

- For $N$ links ($N-1$ routers), negligible queuing, and identical nodes:

$$d_{\text{end-end}} = N\left(d_{proc} + d_{trans} + d_{prop}\right), \quad d_{trans} = \frac{L}{R}$$

  This generalizes Equation 1.1. For non-identical nodes, sum each node's delays including average queuing.

**Traceroute**

- Sends $N$ special packets marked 1 to $N$; router $n$ replies to packet $n$ with its name and address instead of forwarding it, and the destination replies to packet $N$. The source records each round-trip time. It repeats this three times ($3N$ packets, RFC 1393); an asterisk means a missing reply.
- From the book's UMass-to-Paris trace: RTTs include all four delay types; because queuing varies, a later router can show a smaller RTT than an earlier one; a jump of about 70 ms between two hops reflects a transatlantic fiber (propagation).

**Other delays**

- End systems on shared media may deliberately delay sending as part of the access protocol.
- **Packetization delay** in VoIP: time to fill a packet with encoded speech, which affects call quality.

### 1.4.4 Throughput in Computer Networks

- **Instantaneous throughput**: the receiver's current receive rate (bits/s). **Average throughput**: $F/T$ for $F$ bits received in $T$ seconds.
- Real-time apps need low delay and throughput above a threshold; file transfers want maximum throughput.
- Two links (Figure 1.19a), server rate $R_s$, client rate $R_c$, no other traffic. Treating bits as fluid in pipes:

$$\text{throughput} = \min\{R_s, R_c\}$$

  Transfer time $\approx F/\min\{R_s, R_c\}$. Example: $F = 32$ Mbit, $R_s = 2$ Mbps, $R_c = 1$ Mbps gives 32 s.
- $N$ links in series (Figure 1.19b): throughput $= \min\{R_1, \ldots, R_N\}$, the **bottleneck link** rate.
- Today's core is over-provisioned, so the **access network is usually the bottleneck** (Figure 1.20a).
- Shared core link (Figure 1.20b): 10 flows share a link of rate $R$ equally, so per-flow throughput is $\min\{R_s, R_c, R/10\}$. With $R_s = 2$, $R_c = 1$, $R = 5$ Mbps, each gets 500 kbps and the bottleneck moves into the core.
- Throughput depends on link rates **and intervening traffic**; a fast link can be the bottleneck if many flows share it.

## 1.5 Protocol Layers and Their Service Models

### 1.5.1 Layered Architecture

- Airline analogy (Figures 1.21 and 1.22): ticketing, baggage, gates, takeoff/landing, and routing form **layers**, each mirrored at departure and arrival. Each layer provides its service by (1) actions within the layer and (2) using the service of the layer below.
- Layering gives **modularity**: a layer's **implementation** can change freely as long as its **service** to the layer above stays the same.

**Protocol layering**

- Protocols are grouped into layers. A layer's **service model** is what it offers the layer above. Example: layer $n$ provides reliable delivery by adding retransmission on top of unreliable layer $n-1$.
- Implementation: application and transport in end-system software; link and physical in the **network interface card**; network layer in mixed hardware/software. A layer's protocol is distributed across many devices.
- Advantages: structured discussion, easier updates. Drawbacks: duplicated functions across layers (per-link and end-to-end error recovery), and a layer may need information held by another layer, violating separation.
- The full set of layered protocols is the **protocol stack**. The Internet's has five layers, and the book proceeds top-down.

| Layer | Role | Example protocols | PDU |
|---|---|---|---|
| Application | Network applications and their protocols, across end systems | HTTP, SMTP, FTP, DNS | Message |
| Transport | Carries messages between application endpoints | TCP, UDP | Segment |
| Network | Moves datagrams host to host through routers | IP, routing protocols | Datagram |
| Link | Moves a datagram to the next node on the route | Ethernet, WiFi, DOCSIS, PPP | Frame |
| Physical | Moves individual bits across the link and medium | Medium-specific PHYs (twisted pair, coax, fiber) | Bit |

- **Application**: DNS maps names like www.ietf.org to 32-bit addresses. New application protocols are easy to deploy.
- **Transport**: TCP is connection-oriented with guaranteed delivery, flow control (sender/receiver speed matching), segmentation, and congestion control. UDP is connectionless with no reliability, flow control, or congestion control.
- **Network**: receives a segment plus destination address, like handing a letter to the post. There is one IP that all network-layer devices run, plus many routing protocols; administrators choose routing within their own networks. Often called the **IP layer**, since IP glues the Internet together.
- **Link**: services vary by protocol; link-level reliability covers one link, unlike TCP's end-to-end reliability. A datagram may use different link protocols on different hops.
- **Physical**: depends on both the link technology and the medium.

### 1.5.2 Encapsulation

- Devices implement different layers (Figure 1.24): **hosts** all five, **routers** layers 1 to 3 (so they run IP), **link-layer switches** layers 1 and 2 (they understand Ethernet addresses but not IP). Complexity is concentrated at the edge.
- At the sender, each layer adds a header to what it receives from above:
  - message $M$
  - segment $= H_t + M$ (e.g. which application to deliver to, error-detection bits)
  - datagram $= H_n + H_t + M$ (e.g. source and destination host addresses)
  - frame $= H_l + H_n + H_t + M$
- Every packet has **header fields** and a **payload** (the upper-layer packet). The receiver strips headers in reverse.
- Analogy: a memo in an interoffice envelope placed inside a postal envelope.
- A message may be split into several segments, and a segment into several datagrams, to be reassembled at the receiver.

## 1.6 Networks Under Attack

- **Malware** can enter hosts over the Internet, delete files, or install **spyware** that steals passwords and keystrokes. Infected hosts may join a **botnet** used for spam or DDoS. **Self-replicating** malware spreads from host to host, potentially exponentially.
- **Denial of service (DoS)** makes a network, host, or service unusable for legitimate users:
  - **Vulnerability attack**: crafted messages crash a vulnerable application or OS.
  - **Bandwidth flooding**: a deluge of packets clogs the target's access link.
  - **Connection flooding**: many half-open or open TCP connections exhaust the host.
- Flooding a server with access rate $R$ needs about $R$ bps of attack traffic. One source may be too weak and is easy to block upstream; a **DDoS** uses many sources (often botnet zombies) whose aggregate is about $R$, which is much harder to detect and stop (Figure 1.25).
- **Packet sniffing**: a passive receiver copies every packet it sees. Easy on wireless, also possible on broadcast LANs, cable networks, or a compromised access router. Sniffers inject nothing, so they are hard to detect. Main defense: **cryptography**. Wireshark is a sniffer.
- **IP spoofing**: forging the source address so a receiver trusts and acts on a packet. Defense: **end-point authentication**.
- Root cause: the Internet was designed for mutually trusting users on a transparent network, so sending to anyone is the default and identities are not authenticated. Today defenses are needed against sniffing, masquerading, man-in-the-middle attacks, DDoS, and malware.

## 1.7 History of Computer Networking and the Internet

### 1.7.1 The Development of Packet Switching: 1961-1972

- Circuit switching suited constant-rate voice, but time-shared computers produced **bursty** traffic.
- Packet switching was invented independently by **Kleinrock** (MIT, queuing theory showing efficiency for bursty sources), **Baran** (RAND, secure military voice), and **Davies and Scantlebury** (NPL, UK).
- Licklider and Roberts led ARPA's computer science program; Roberts planned the **ARPAnet**, the first packet-switched computer network. First node at UCLA in 1969, four nodes by year end.
- 1972: about 15 nodes, first public demo (Kahn), host-to-host protocol **NCP**, first e-mail program (Tomlinson).

### 1.7.2 Proprietary Networks and Internetworking: 1972-1980

- Separate networks emerged: ALOHAnet, DARPA packet-radio and packet-satellite, Telenet, Cyclades, Tymnet, IBM SNA.
- **Cerf and Kahn** designed an architecture for interconnecting networks ("internetting"), realized in **TCP**.
- Early TCP combined reliable delivery with forwarding. The need for an unreliable service (e.g. for packetized voice) led to splitting out **IP** and creating **UDP**; TCP, UDP, and IP were in place by the end of the 1970s.
- Abramson's **ALOHA** was the first multiple-access protocol; Metcalfe and Boggs built **Ethernet** on it.

### 1.7.3 A Proliferation of Networks: 1980-1990

- Hosts grew from about 200 to about 100,000. University networks included BITNET, CSNET, and **NSFNET** (1986, backbone 56 kbps rising to 1.5 Mbps).
- **January 1, 1983**: ARPAnet switched from NCP to TCP/IP on a single "flag day."
- Late 1980s: TCP congestion control (Jacobson) and **DNS**.
- France's **Minitel**, an X.25-based public packet network with free home terminals, reached many homes a decade before the Internet did.

### 1.7.4 The Internet Explosion: The 1990s

- ARPAnet ended; NSFNET allowed commercial use from 1991 and was decommissioned in 1995, leaving the backbone to commercial ISPs.
- The **World Wide Web** (Berners-Lee at CERN, 1989 to 1991) introduced HTML, HTTP, a Web server, and a browser. Mosaic/Netscape popularized GUI browsing; Microsoft later won the browser war.
- Killer apps by 2000: e-mail, the Web, instant messaging, and P2P MP3 sharing (Napster). The dot-com boom and crash (1995 to 2001) left a few big winners.

### 1.7.5 The New Millennium

- Broadband home access enabled video streaming and conferencing.
- Ubiquitous wireless access; wireless devices outnumbered wired ones from 2011; smartphones enabled location-based apps.
- Online social networks became application platforms.
- Content providers (Google, Microsoft) built private networks peering directly with lower-tier ISPs.
- Applications moved to the **cloud** (EC2, Azure, Alibaba Cloud), which also gives them access to the providers' private networks.

## 1.8 Summary

- The chapter moved from the edge (end systems, access networks, media) to the core (packet vs circuit switching, the network of networks), then covered delay, loss, throughput, layering, security, and history.
- The rest of the book follows the stack top-down: application (Ch. 2), transport (Ch. 3), network data plane and control plane (Ch. 4 and 5), link layer (Ch. 6), then wireless/mobile (Ch. 7) and security (Ch. 8).

## Key Terms

| Term | Definition |
|---|---|
| Host / end system | Device at the network edge that runs applications. |
| Packet | Data chunk plus header, the unit carried by a packet-switched network. |
| Packet switch | Router or link-layer switch that forwards packets between links. |
| Route / path | Sequence of links and switches from source to destination. |
| ISP | Network that provides Internet access or transit to customers. |
| Protocol | Format and order of messages plus actions taken on sending, receiving, or other events. |
| RFC | IETF document defining an Internet standard. |
| Socket interface | Rules a program uses to ask the Internet to deliver data to another program. |
| Access network | Network linking an end system to its edge router. |
| DSL / DSLAM | Broadband over phone lines using FDM; DSLAM terminates lines at the CO. |
| HFC / CMTS | Hybrid fiber-coax cable network; CMTS at the head end terminates cable modems. |
| PON | Passive optical FTTH network sharing one fiber via a splitter (ONT to OLT). |
| Guided / unguided media | Signals along solid media versus through air or space. |
| Store-and-forward | Whole packet received before any of it is sent onward. |
| Output buffer | Per-link queue for packets waiting to be transmitted. |
| Forwarding table | Router mapping of destination addresses to outbound links. |
| Routing protocol | Protocol that computes paths and fills forwarding tables. |
| Circuit switching | End-to-end resources reserved per session with a guaranteed rate. |
| FDM / TDM | Link sharing by frequency bands or by time slots in frames. |
| Statistical multiplexing | On-demand sharing of link capacity among active users. |
| Tier-1 ISP | Top-tier ISP that pays no provider and peers with other tier-1s. |
| PoP | Provider location where customer ISPs connect. |
| Multi-homing | Connecting to two or more provider ISPs. |
| Peering / IXP | Direct, usually settlement-free ISP interconnection; IXP hosts many peers. |
| Processing delay | Time to inspect the header and choose the output link. |
| Queuing delay | Time waiting in the output queue. |
| Transmission delay | $L/R$, time to put all packet bits on the link. |
| Propagation delay | $d/s$, time for a bit to cross the link. |
| Traffic intensity | $La/R$; queuing delay explodes as it approaches 1. |
| Packet loss | Packet dropped on arrival at a full buffer. |
| Bottleneck link | Lowest-rate link on a path, which sets end-to-end throughput. |
| Traceroute | Tool that lists routers on a path with per-hop RTTs. |
| Service model | Services a layer offers the layer above. |
| Encapsulation | Each layer wraps the upper-layer packet with its own header. |
| Botnet | Attacker-controlled set of compromised hosts. |
| DoS / DDoS | Attack making a resource unusable; DDoS uses many sources. |
| Packet sniffer | Passive device or program that records passing packets. |
| IP spoofing | Sending packets with a forged source address. |

## Key Takeaways

- A protocol specifies message format, message order, and actions on events. Applications run on end systems, not in the network core.
- Store-and-forward: one packet over $N$ links takes $NL/R$; $P$ pipelined packets take $(N+P-1)L/R$.
- $d_{nodal} = d_{proc} + d_{queue} + d_{trans} + d_{prop}$, with $d_{trans} = L/R$ (size and rate) and $d_{prop} = d/s$ (distance and medium). Do not confuse the two.
- Traffic intensity $La/R$ must stay below 1; delay rises sharply as it nears 1, and finite buffers then cause loss.
- With $N$ identical uncongested hops, $d_{\text{end-end}} = N(d_{proc} + L/R + d_{prop})$. Traceroute exposes per-hop RTTs and their variability.
- Throughput is the bottleneck rate, $\min\{R_1, \ldots, R_N\}$; for shared links use the per-flow share, e.g. $\min\{R_s, R_c, R/n\}$. The access link is usually the bottleneck today.
- Circuit switching (FDM or TDM; TDM rate = frames/s x bits/slot) guarantees rate but wastes idle capacity. Packet switching's statistical multiplexing supports many more bursty users (35 vs 10 in the book's example) at the cost of variable delay.
- The Internet is a network of networks: access, regional, and tier-1 ISPs in customer-provider relationships, plus PoPs, multi-homing, settlement-free peering, IXPs, and content-provider networks.
- Five layers and PDUs: application (message), transport (segment), network (datagram), link (frame), physical (bit). Hosts implement 5 layers, routers 3, link-layer switches 2.
- Threats: malware and botnets, DoS (vulnerability, bandwidth flooding, connection flooding) and DDoS, sniffing (countered by cryptography), and IP spoofing (countered by authentication). The original design assumed mutual trust.
- Milestones: packet switching in the 1960s, ARPAnet 1969, TCP/UDP/IP by the late 1970s, TCP/IP flag day 1983, the Web in the early 1990s.
