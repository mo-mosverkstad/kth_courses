# Chapter 7: Wireless and Mobile Networks

## Overview

This chapter studies networks where hosts connect over radio links and may move while connected. It separates two distinct problems: **wireless** (the behavior of the radio link, mostly a link-layer issue) and **mobility** (a host changing its point of attachment, mostly a network-layer issue). The wireless part covers radio impairments, CDMA, IEEE 802.11 WiFi in depth, Bluetooth, and 4G LTE and 5G cellular networks. The mobility part covers home and visited networks, indirect and direct routing, handover in 4G/5G, and Mobile IP. It closes with the effect of wireless losses and handovers on TCP and applications, which explains much of the performance users see on WiFi and cellular access.

## 7.1 Introduction

### Elements of a wireless network

- **Wireless hosts**: end systems running applications (phones, laptops, IoT devices); not necessarily mobile.
- **Wireless links**: connect a host to a base station or another host. Technologies trade rate against range (Bluetooth: short range, a few Mbps; 802.11: tens of meters, up to Gbps; 4G/5G: kilometers).
- **Base station**: sends and receives frames for the hosts **associated** with it (host is in range and uses it to relay traffic), often coordinating their transmissions. Examples: cell towers, 802.11 access points. It acts as a link-layer relay to the wired network and has no direct wired counterpart.
- **Network infrastructure**: the larger network the host wants to reach.
- **Infrastructure mode**: network services (addressing, routing, DNS) come from the network behind the base station. **Ad hoc**: no infrastructure, so hosts provide these services themselves.
- **Handoff / handover**: a mobile host changes the base station it is associated with. This raises the questions of how to locate a mobile host, how to address it, and how to keep connections alive while it moves.

### Taxonomy

| | Infrastructure-based | Infrastructure-less |
|---|---|---|
| **Single-hop** | Base station wired to the Internet; one wireless hop. 802.11 WLANs, 4G LTE. The most common case. | No base station, though one node may coordinate. Bluetooth. |
| **Multi-hop** | Some nodes relay through other wireless nodes to reach the base station. Sensor networks, home mesh networks. | Nodes relay among themselves; connectivity changes as they move. MANETs, VANETs (vehicles). |

The chapter focuses on single-hop, mostly infrastructure-based networks.

## 7.2 Wireless Links and Network Characteristics

### Differences from wired links

- **Decreasing signal strength (path loss)**: attenuation through matter, and dispersion even in free space, grow with distance.
- **Interference from other sources**: other transmitters in the same band (2.4 GHz phones vs 802.11b) and environmental noise (motors, microwaves). One reason newer 802.11 versions use 5 GHz.
- **Multipath propagation**: reflections off objects and the ground arrive over paths of different length, blurring the signal; moving objects make it time-varying.
- Result: bit errors are much more common, so wireless link protocols use strong CRCs **plus** link-level retransmission.

### SNR, BER, and modulation

- **Signal-to-noise ratio (SNR)** compares received signal strength to background noise:

$$\text{SNR}_{\text{dB}} = 20 \log_{10}\left(\frac{A_{\text{signal}}}{A_{\text{noise}}}\right)$$

- **Bit error rate (BER)**: roughly the probability that a bit is received in error.
- Three relationships (BPSK 1 Mbps, QAM16 4 Mbps, QAM256 8 Mbps):
  1. **Same modulation, higher SNR, lower BER.** Raising transmit power raises SNR, but with diminishing returns, more battery drain, and more interference to others.
  2. **Same SNR, higher-rate modulation, higher BER.** At 10 dB, BPSK has BER below $10^{-7}$ but QAM16 about $10^{-1}$. At 20 dB, QAM16 reaches $10^{-7}$ and is preferable since it is 4x faster.
  3. **Dynamic modulation selection (rate adaptation)**: as SNR changes, choose the highest rate that keeps BER under a target. Used in 802.11 and 4G/5G.

### Hidden terminals and fading

- **Hidden terminal problem**: A and C both send to B, but an obstacle stops A and C from hearing each other, so they collide at B.
- **Fading**: A and C are too far apart to detect each other's signals, yet both are strong enough at B to interfere.
- Both produce collisions the senders cannot detect, making wireless multiple access harder than wired.

### 7.2.1 CDMA

- **Code division multiple access** is a **channel partitioning** protocol that partitions the code space rather than time or frequency.
- Each data bit $d_i \in \{+1,-1\}$ (0 written as $-1$) is multiplied by a sender-specific code $c_1,\dots,c_M \in \{+1,-1\}$ running at a faster **chipping rate** ($M$ mini-slots per bit):

$$Z_{i,m} = d_i \cdot c_m \qquad d_i = \frac{1}{M}\sum_{m=1}^{M} Z_{i,m}\, c_m$$

- With $N$ senders, signals are assumed **additive**, $Z^{*}_{i,m} = \sum_{s=1}^{N} Z^{s}_{i,m}$, and the receiver still recovers sender $s$'s bit with that sender's code:

$$d_i = \frac{1}{M}\sum_{m=1}^{M} Z^{*}_{i,m}\, c_m$$

- Requires carefully chosen (orthogonal) codes and assumes equal received signal strengths, which is hard in practice. Analogy: partygoers speaking different languages, each listener tuning into one.

## 7.3 WiFi: 802.11 Wireless LANs

All 802.11 variants share the frame format and the **CSMA/CA** MAC protocol and are backward compatible; 802.11ax adds optional AP-centralized scheduling.

| Standard | Year | Max rate | Range | Frequency |
|---|---|---|---|---|
| 802.11b | 1999 | 11 Mbps | 30 m | 2.4 GHz |
| 802.11g | 2003 | 54 Mbps | 30 m | 2.4 GHz |
| 802.11n (WiFi 4) | 2009 | 600 Mbps | 70 m | 2.4, 5 GHz |
| 802.11ac (WiFi 5) | 2013 | 3.47 Gbps | 70 m | 5 GHz |
| 802.11ax (WiFi 6) | 2020 | 14 Gbps | 70 m | 2.4, 5 GHz |
| 802.11af | 2014 | 35-560 Mbps | 1 km | TV bands (54-790 MHz) |
| 802.11ah | 2017 | 347 Mbps | 1 km | 900 MHz |

- **2.4 GHz** (2.4-2.485 GHz) is unlicensed and shared with phones and microwaves. **5 GHz** (5.1-5.8 GHz) has shorter range per unit power and more multipath.
- 802.11n/ac/ax use **MIMO** antennas; ac/ax can send to several stations at once and **beamform** toward receivers. af/ah target long-range IoT. Table rates are idealized.

### 7.3.1 The 802.11 Wireless LAN Architecture

- **Basic service set (BSS)**: wireless stations plus an **access point (AP)**. APs connect to a switch or router toward the Internet (in homes, AP and router are one box). Stations and APs have 6-byte globally unique MAC addresses.
- **Infrastructure WLAN** (APs plus wired interconnect) vs **ad hoc** (stations form a network on the fly with no AP).

#### Channels and association

- The administrator gives each AP an **SSID** (network name) and a **channel**. The 85 MHz 2.4 GHz band has **11 partially overlapping channels**; channels are non-overlapping only if at least four apart, so **{1, 6, 11}** is the only non-overlapping triple. Three co-located APs on these channels triple aggregate capacity.
- **WiFi jungle**: a spot where several APs (often in different subnets) are audible. A station must **associate** with exactly one AP, creating a virtual wire: only that AP sends it data, and it sends data only through that AP.
- APs periodically send **beacon frames** with SSID and MAC address.
- **Passive scanning**: listen on all channels for beacons, then association request and response.
- **Active scanning**: broadcast a **probe request**, APs send **probe responses**, then association request and response. The extra handshake is needed because responding APs do not know which one will be chosen (as with multiple DHCP offers).
- AP selection is left to the device, usually strongest signal, though a strong overloaded AP can be worse than a weaker idle one.
- After association, the station runs **DHCP** through the AP to get an address in the AP's subnet.
- **Authentication**: by MAC address or username/password, typically relayed by the AP to a central **authentication server** via **RADIUS** or **DIAMETER** (the model used by 802.11i).

### 7.3.2 The 802.11 MAC Protocol

802.11 uses **CSMA with collision avoidance (CSMA/CA)**. Like Ethernet it senses the carrier, but it (1) avoids rather than detects collisions and (2) uses link-layer ACK/retransmission (ARQ) due to high BER.

#### Why no collision detection

- Detecting collisions means receiving while transmitting, but the received signal is tiny next to one's own, making hardware costly.
- Even then, hidden terminals and fading would hide many collisions.
- So a station always sends a **whole frame** once started, making collisions expensive.

#### Link-layer ACKs

- A receiver whose frame passes the CRC waits a **Short Inter-frame Spacing (SIFS)** and returns an ACK.
- No ACK before timeout: retransmit via CSMA/CA; after a fixed number of retries, drop the frame.

#### CSMA/CA steps

1. Channel sensed idle: transmit after a **Distributed Inter-frame Space (DIFS)**.
2. Otherwise choose a random backoff via **binary exponential backoff**; count down after DIFS only while idle, **freezing** the counter while busy.
3. At zero (only while idle), send the entire frame and wait for the ACK.
4. ACK received: for the next frame, start at step 2. No ACK: back to step 2 with a larger backoff interval.

SIFS is shorter than DIFS, so ACKs (and CTS) take priority over new transmissions.

#### Why back off even when idle

- In CSMA/CD, two stations waiting on a third would transmit at once, collide, and abort cheaply.
- In 802.11 that collision would waste two full frames, so both back off randomly; the winner transmits, and the loser hears it, freezes, and defers.
- Collisions still happen if the stations are hidden from each other or pick backoff values so close that the first signal has not reached the second station yet.

#### RTS and CTS

- Optional reservation for hidden terminals. The sender transmits a short **Request to Send (RTS)** stating the time needed for DATA plus ACK. The AP broadcasts a **Clear to Send (CTS)**, which grants permission and tells all other stations, including those hidden from the sender, to stay silent for that duration.
- Sequence: DIFS, RTS, SIFS, CTS, SIFS, DATA, SIFS, ACK.
- Benefits: long DATA frames only go out on a reserved channel, and collisions are limited to short RTS/CTS frames.
- Costs: delay and overhead, so it is used only above an **RTS threshold**, which by default often exceeds the maximum frame size (effectively disabled).
- With directional antennas, 802.11 can also run as a cheap **point-to-point link** over tens of kilometers.

### 7.3.3 The IEEE 802.11 Frame

```
Frame (bytes):
| Frame control 2 | Duration 2 | Address 1 6 | Address 2 6 | Address 3 6 |
| Seq control 2 | Address 4 6 | Payload 0-2312 | CRC 4 |

Frame control subfields (bits):
| Protocol version 2 | Type 2 | Subtype 4 | To AP 1 | From AP 1 | More frag 1 |
| Retry 1 | Power mgt 1 | More data 1 | WEP 1 | Rsvd 1 |
```

- **Payload**: IP datagram or ARP packet, up to 2,312 bytes but usually under 1,500. **CRC**: 32 bits.
- **Address 1**: MAC of the station or AP that **receives** the frame.
- **Address 2**: MAC of the station or AP that **transmits** the frame.
- **Address 3**: MAC of the **router interface** linking the BSS's subnet to other subnets.
- **Address 4**: used when APs forward frames to each other in ad hoc mode.
- **Why Address 3**: the AP is a link-layer device and does not understand IP.
  - Router R1 to host H1: R1 ARPs for H1 and sends Ethernet (src R1, dst H1). The AP converts to 802.11 with A1 = H1, A2 = AP, A3 = R1.
  - H1 to R1: H1 sends A1 = AP, A2 = H1, A3 = R1. The AP builds an Ethernet frame with src H1 and dst R1, taken from Address 3.
- **Sequence number**: distinguishes new frames from retransmissions after lost ACKs (as in rdt2.1).
- **Duration**: reserved time for data plus ACK (also in RTS/CTS).
- **Frame control**: type/subtype identify association, RTS, CTS, ACK, and data frames; To AP/From AP determine how the address fields are interpreted; WEP flags encryption; Power mgt signals sleep.

### 7.3.4 Mobility in the Same IP Subnet

- Multiple BSSs joined by a switch form one IP subnet. As H1 moves from BSS1 to BSS2 it sees AP1 fade, scans, hears AP2 (often same SSID), disassociates from AP1, and associates with AP2, **keeping its IP address and TCP connections**.
- If a router joined the BSSs, H1 would need a new address, breaking TCP; that needs network-layer mobility (7.5, 7.6).
- The self-learning switch still points H1's MAC toward AP1. Workaround: AP2 sends a broadcast Ethernet frame with H1's source MAC so the switch relearns. 802.11f works on an inter-AP protocol. The same applies across a VLAN.

### 7.3.5 Advanced Features in 802.11

Enabled by the standard but implemented in vendor-specific ways.

- **Rate adaptation**: falling SNR as a user walks away would make a fixed high rate unusable. Typical rule: after **two consecutive missing ACKs**, drop to the next lower rate; after **10 consecutive ACKs** (or a timer since the last fallback expires), move up. This mirrors TCP's probing: increase until something bad happens, then back off.
- **Power management**:
  - A node sets the **power-management bit** to announce sleep; the AP **buffers** its frames.
  - The node wakes (about 250 microseconds) just before the next **beacon** (typically every 100 ms).
  - The beacon lists nodes with buffered frames. A node with none goes back to sleep; otherwise it **polls** the AP for them.
  - An idle node can sleep about 99% of the time.

### 7.3.6 Personal Area Networks: Bluetooth

- Short range, low power, low cost cable replacement; called **WPANs** or **piconets**.
- Runs in the unlicensed **2.4 GHz ISM band**, so it is built for interference: **TDM** with **625-microsecond slots**, hopping pseudo-randomly among **79 channels** each slot (**frequency-hopping spread spectrum, FHSS**), so interference hits only some slots. Up to 3 Mbps.
- **Ad hoc**: up to **8 active devices**, one **master** and the rest **clients**, plus up to **255 parked** (sleeping) devices that cannot talk until made active.
- The master sets the clock and slot boundaries, the hopping sequence, admission, client transmit power (100, 2.5, or 1 mW), and **polls** clients to let them transmit.
- **Neighbor discovery**: the master sends 32 inquiry messages on different channels, repeated up to 128 times. A client that hears one backs off randomly 0-0.3 s, then replies with its device ID.
- **Paging** (like association): the master sends 32 invitations addressed to a specific client on different frequencies; after the client ACKs, the master sends the hopping pattern, clock sync, and an active member address, then polls it on the hopping pattern.

## 7.4 Cellular Networks: 4G and 5G

- The coverage area is split into **cells**, each with a base station; cell size depends on transmit powers, obstructions, and antennas.
- The all-IP 4G network reuses Internet principles: layering, edge vs core, a network of networks, and separate data and control planes with logically centralized control. Standards are 3GPP **Technical Specifications**.

### 7.4.1 4G LTE Cellular Networks: Architecture and Elements

4G **Long-Term Evolution (LTE)** has a **radio access network** at the edge and an all-IP **Evolved Packet Core (EPC)**.

- **Mobile device (UE)**: full 5-layer stack, IP address obtained through NAT. Identified by a 64-bit globally unique **IMSI** on the **SIM**, which also holds service info and keys. The IMSI identifies country and home carrier, somewhat like a MAC address.
- **Base station (eNode-B)**: manages radio resources and devices in its cell, coordinates authentication and channel access. Unlike an AP, it builds **device-specific IP tunnels** to gateways, cooperates on handover, and coordinates spectrum with neighbor cells.
- **Home Subscriber Server (HSS)**: control-plane database of the network's own subscribers, used with the MME for authentication.
- **Serving Gateway (S-GW) and PDN Gateway (P-GW)**: data-plane routers, often co-located. The P-GW hands out NAT addresses, performs NAT, and is the last LTE element before the Internet; from outside it looks like an ordinary gateway, hiding mobility.
- **Mobility Management Entity (MME)**: control plane, **not on the data path**.
  - **Authentication**: middleman for mutual authentication between device and its home HSS (when roaming, the visited MME contacts the home HSS).
  - **Path setup**: creates the base station to S-GW and S-GW to P-GW tunnels. Tunnels simplify mobility because a move changes only the base-station endpoint; the other endpoints and the tunnel's QoS stay put.
  - **Cell location tracking**: base stations report device moves; for sleeping devices the MME uses **paging**.

| LTE element | Role | Similar WLAN function |
|---|---|---|
| Mobile device (UE) | User's IP-capable wireless device | Host |
| Base station (eNode-B) | Network side of the radio link | AP (but does much more) |
| MME | Authentication, tunnel setup, mobility management | AP (but does much more) |
| HSS | Home database for authentication and access rights | None |
| S-GW, P-GW | Carrier routers toward outside networks | iBGP/eBGP routers of an access ISP |
| Radio access network | Device to base station radio link | 802.11 link |

Historically, 2G was circuit-switched voice, 3G added a parallel packet data core alongside the untouched voice core (split at the base station), and 4G is all-IP with voice as one application.

### 7.4.2 LTE Protocol Stacks

The new protocols sit at the link layer of the radio hop, which has three sublayers:

- **Packet Data Convergence Protocol (PDCP)**: IP **header compression** and **encryption** with keys set up with the MME at attachment.
- **Radio Link Control (RLC)**: **fragmentation/reassembly** of large datagrams and **ACK/NAK-based ARQ** reliable transfer.
- **Medium Access Control (MAC)**: **transmission scheduling** of radio slots and error control including **forward error correction**, with redundancy adapted to the channel.

Tunnels: each has a **Tunnel Endpoint Identifier (TEID)**. The base station encapsulates the device's datagrams with the **GPRS Tunneling Protocol (GTP-U)**, carried in **UDP** to the S-GW, and decapsulates in the reverse direction.

### 7.4.3 LTE Radio Access Network

- Downstream uses **orthogonal frequency division multiplexing (OFDM)**, combining FDM and TDM; "orthogonal" means tightly spaced frequency channels barely interfere.
- Devices get one or more **0.5 ms slots** on one or more frequencies (20 slots per **10 ms frame**). More slots, higher rate. Allocation can change **every 1 ms**, and modulation can vary too.
- The scheduler is not standardized. **Opportunistic scheduling** matches modulation to channel conditions and favors receivers with good channels; priorities and service tiers can also count.
- **LTE-Advanced** aggregates channels for hundreds of Mbps.

### 7.4.4 Additional LTE Functions: Network Attachment and Power Management

**Network attachment** has three phases:

1. **Attach to a base station**: search all bands for the **primary synchronization signal** (every 5 ms), then the **secondary synchronization signal**, then learn bandwidth, configuration, and carrier. Pick a base station (preferring the home network) and open a **control-plane signaling channel**.
2. **Mutual authentication** via the local MME and the home HSS. Afterwards the MME also knows the device's base station.
3. **Data path configuration**: the MME contacts the P-GW (which assigns a NAT address), S-GW, and base station to set up the two tunnels.

**Sleep modes**:

- **Discontinuous reception** (light sleep): after a few hundred ms idle; device and base station pre-schedule wake-ups, typically a few hundred ms apart, to check for downstream data.
- **Idle** (deep sleep): after 5-10 s idle; wake-ups are rarer and the device need not report cell changes. On waking it re-associates with a possibly new base station to check for **paging** messages, which the MME has broadcast by base stations near the last known location. A paged device fully wakes and sets up a data-plane connection.

### 7.4.5 The Global Cellular Network: A Network of Networks

- Home carrier networks connect via gateways to other carriers and the Internet, either over the public Internet or an **IP Packet eXchange (IPX)**, a managed carrier interconnection network comparable to an IXP. 4G networks also peer with 3G and older networks.

### 7.4.6 5G Cellular Networks

- Targets about **10x peak bitrate, 10x lower latency, 100x capacity** over 4G, enabling AR/VR, wireless control of vehicles and robots, and fixed wireless home access.
- Mainly **5G NR (New Radio)** from 3GPP. Bands: **FR1** (450 MHz-6 GHz) and **FR2** (24-52 GHz). The physical layer is **not backward compatible** with 4G, requiring new infrastructure.
- Three co-existing standards:
  - **eMBB**: higher bandwidth, somewhat lower latency (AR/VR, 4K and 360-degree video); the focus of early deployments.
  - **URLLC**: ultra-reliable, about 1 ms latency for factory automation and autonomous driving.
  - **mMTC**: narrowband, low-power access for massive numbers of IoT sensors and meters.

#### Millimeter wave and capacity

- FR2 is **millimeter wave**: much shorter range (denser base stations, poor fit for rural areas) and sensitivity to foliage, rain, buildings. **Small cells** 10-100 m apart fill gaps.
- Capacity in bps/km$^2$:

$$\text{capacity} = \text{cell density}\,[\text{cells/km}^2] \times \text{available spectrum}\,[\text{Hz}] \times \text{spectral efficiency}\,[\text{bps/Hz/cell}]$$

  5G raises all three: more cells (short range), more spectrum (FR2 spans 28 GHz vs about 2 GHz for LTE), and higher spectral efficiency via **MIMO with beamforming** (doubling efficiency by power alone would need about 17x power), letting a base station serve 10-20 users at once in one band. The result is about 100x urban capacity and peak downloads of 1 Gbps or more.

#### 5G Core

- Same basic jobs as the 4G core (relay traffic, authenticate, manage mobility), but redesigned around cloud integration, distributed servers and caches, **network function virtualization**, and **network slicing**.
- Full **control/user-plane separation**, built only from virtualized software functions:
  - **User-Plane Function (UPF)**: packet processing, pushable to the edge.
  - **Access and Mobility Management Function (AMF)**: connection and mobility management.
  - **Session Management Function (SMF)**: session management, data-plane interaction, IP address management (DHCP role). AMF plus SMF replace the 4G MME.

| Aspect | 4G LTE | 5G |
|---|---|---|
| Radio | LTE with OFDM, about 2 GHz of spectrum | NR in FR1 and mmWave FR2 (24-52 GHz) |
| Performance | Baseline | About 10x rate, 10x lower latency, 100x capacity |
| Cells | Macro cells | Much denser, plus small cells |
| Antennas | MIMO (LTE-Advanced) | Massive MIMO with beamforming |
| Core | EPC: MME, HSS, S-GW, P-GW | Virtualized, control/user split: AMF, SMF, UPF; slicing |
| Compatibility | N/A | Radio not backward compatible |
| Service types | Mobile broadband | eMBB, URLLC, mMTC |

## 7.5 Mobility Management: Principles

### 7.5.1 Device Mobility: a Network-layer Perspective

- **(a)** Moves between networks but powered off while moving: not mobile from the network's view; it just associates serially.
- **(b)** Moves within one access network: not mobile at the network layer (nor the link layer if the AP/base station stays the same).
- **(c)** Changes access network within one provider while keeping connections: requires **handover** of forwarding responsibility between APs or base stations, orchestrated by the provider.
- **(d)** Roams across **multiple providers** while keeping connections: providers must coordinate, which is much harder.

### 7.5.2 Home Networks and Roaming on Visited Networks

- Each cellular subscriber has a **home network** whose HSS stores device ID, services, keys, and billing info. On another carrier's network the device is **roaming** on a **visited network**, which needs home/visited coordination.
- The Internet has no built-in home/visited notion; Mobile IP added one but saw little use, and efforts like **Eduroam** offer authenticated access across visited networks.
- A home network gives a **single place to look up** a device and a **coordination point** for its traffic (like a family that always knows a frequently moving child's address).

### 7.5.3 Direct and Indirect Routing to/from a Mobile Device

A **correspondent** wants to reach a mobile device with a permanent identifier (IMSI in cellular, a permanent home IP address in Mobile IP).

- **Using plain IP routing**: the visited network advertises a /32 route for the device's permanent address via BGP, and longest-prefix match does the rest. No new infrastructure, but it **does not scale** to billions of devices updated on every move.
- **Edge-based solution**: a mobility manager in the home network records the device's current visited network in the HSS, updated by a visited-to-home protocol. In the visited network the device may use its permanent address, a newly assigned local address, or a NAT address; the latter two act as a **transient (care-of) address**. Since routers do not know the device's location, something extra is needed: indirect or direct routing.

#### Indirect routing

1. The correspondent sends to the **permanent address**; mobility is fully transparent. The datagram reaches the **home network**.
2. The **home gateway** intercepts it, looks up the visited network in the HSS, **encapsulates** the untouched original datagram in a new one addressed to the **visited gateway** (tunneling).
3. The visited gateway **decapsulates**, applies NAT if used, and delivers to the device.
4. Replies go through the visited gateway and are either (4a) tunneled back via the home gateway or (4b) sent directly to the correspondent (**local breakout** in LTE).

Required: an **association protocol** (device and visited network), a **registration protocol** (visited network to home HSS), and a **tunneling protocol** (home gateway to visited gateway). Moving between visited networks only requires updating the HSS and moving the tunnel endpoint; brief gaps lose a few datagrams, which upper layers recover from like congestion losses. Used by Mobile IP and 4G LTE.

#### Direct routing

- Fixes the **triangle routing problem** of indirect routing (traffic detours through the home network even when the device sits next to the correspondent).
- The correspondent **queries the HSS** for the visited network, then **tunnels directly** to the visited gateway.
- New challenges: a **location query protocol**, and a way to **update the correspondent** when the device moves again, since it only queried at session start.

| | Indirect routing | Direct routing |
|---|---|---|
| Correspondent sends to | Permanent address | Visited network, after querying HSS |
| Path | Via home network (triangle routing) | Direct |
| Transparency | Fully transparent to correspondent | Correspondent must participate |
| Moving to a new visited network | Easy: update HSS and tunnel endpoint | Hard: correspondent must be notified |
| Extra protocols | Association, registration, tunneling | Also location query and update |
| In practice | 4G/5G, Mobile IP | Design alternative |

## 7.6 Mobility Management in Practice

### 7.6.1 Mobility Management in 4G/5G Networks

Scenario: a phone attaches to a visited network, streams video, and moves between cells.

1. **Base station association**: as in 7.4.4; the device supplies its **IMSI**, identifying itself and its home network.
2. **Control-plane configuration**: the base station contacts the visited **MME**, which gets authentication, encryption, and service info (from its cache, another MME, or the home **HSS**), runs **mutual authentication**, tells the home HSS the device is now in the visited network, and has device and base station set up data-plane radio parameters.
3. **Data-plane configuration**: the MME sets up tunnels **base station to S-GW** (visited network) and **S-GW to the home network's P-GW**. This is **symmetric indirect routing**: all traffic passes through the home network. Tunnels use **GTP**, with the **TEID** multiplexing flows. Local breakout (using a visited-network P-GW) exists but is rarely used.
4. **Handover** between base stations, identical at home or roaming.

#### Handover

- Triggers: weakening signal or an overloaded cell. The device reports measurements of nearby base stations once or twice per second; the **source** base station decides (algorithm not standardized).
- Steps:
  1. Source picks a **target** and sends a **Handover Request**.
  2. Target checks resources and QoS, **pre-allocates** radio resources (avoiding slow re-association), and replies with a **Handover Request Acknowledge** containing what the device needs.
  3. Source tells the device the target's identity and access info; from the device's view, handover is complete.
  4. Source stops sending to the device and **forwards** tunneled datagrams to the target.
  5. Target informs the **MME**, which has the S-GW and target **re-terminate the S-GW tunnel** at the target.
  6. Target confirms to the source, which **releases** its resources.
  7. Target delivers forwarded and newly tunneled datagrams and sends the device's traffic into the tunnel to the S-GW.
- Simple handovers change only local state; the P-GW never notices. In 5G, smaller cells make handover more frequent and latency-critical; an **SDN-based** control plane is expected to help.

### 7.6.2 Mobile IP

- Standardized in RFC 5944 for over 20 years but little deployed, mainly for lack of business case and because cellular already solved mobility. In practice: cellular when truly mobile, WiFi or wired when stationary.
- Mirrors cellular: a **home network** with a **permanent IP address**, **foreign networks** that assign a **care-of address**, a **home agent** (like HSS) updated by **foreign agents** (like MME), and **indirect routing** with tunnels.

| 4G/5G | Mobile IP |
|---|---|
| Home network | Home network |
| Visited network | Foreign network |
| IMSI | Permanent IP address |
| HSS | Home agent |
| MME | Foreign agent |
| Indirect routing, tunnels between and within networks | Indirect routing, tunnel between home and foreign network |
| Base station, radio access network | AP and WLAN (technology unspecified) |

Three parts: **agent discovery** (foreign agents advertise care-of addresses, registration, forwarding), **registration with the home agent** (registering and deregistering the care-of address), and **indirect routing of datagrams** (forwarding rules, error handling, tunneling per RFC 2003/2004).

## 7.7 Wireless and Mobility: Impact on Higher-Layer Protocols

- TCP and UDP work unchanged over wireless, but **TCP performance** can suffer.
- TCP cannot tell whether loss came from congestion, handover, or bit errors. It always retransmits and **shrinks its congestion window**, assuming congestion, which needlessly slows senders when wireless errors or handovers are the real cause.
- Remedies:
  - **Local recovery**: fix errors on the wireless link itself (802.11 ARQ, ARQ plus FEC in 4G/5G); TCP is unaware.
  - **Wireless-aware TCP**: endpoints distinguish wired congestive losses from wireless losses and apply congestion control only to the former.
  - **Split connection**: one transport connection from mobile to AP/base station and another from there to the remote host; the wireless part may be TCP or a custom protocol over UDP. Widely used in cellular networks, with measurable gains.
- **Applications** must treat wireless bandwidth as scarce (e.g., lighter content for phones), while mobility enables location- and context-aware services.

## 7.8 Summary

- Wireless challenges (path loss, interference, multipath, hidden terminals, fading, variable BER) are separate from mobility challenges (changing attachment point).
- Wireless technologies: CDMA, 802.11 (architecture, CSMA/CA, frame format, rate adaptation, power management), Bluetooth, 4G LTE (architecture, protocol stack, OFDM, attachment, sleep) and 5G (mmWave, new core).
- Mobility: degrees of mobility, home and visited networks, indirect vs direct routing, handover, and their realization in 4G/5G and Mobile IP.
- Higher layers: TCP misreads wireless losses as congestion; applications adapt to scarce bandwidth and exploit location.

## Key Terms

| Term | Definition |
|---|---|
| Base station | Device (AP, cell tower) relaying traffic between associated wireless hosts and the wired network |
| Infrastructure mode / ad hoc | Services provided via a base station / hosts provide services themselves |
| Handover | Transfer of a device's attachment and forwarding from one base station or AP to another |
| Path loss | Signal weakening with distance and obstacles |
| Multipath propagation | Reflected signal copies arriving over different-length paths |
| SNR | Received signal strength relative to noise, in dB |
| BER | Probability that a received bit is in error |
| Rate adaptation | Choosing modulation/rate dynamically based on channel quality |
| Hidden terminal problem | Senders that cannot hear each other collide at a shared receiver |
| CDMA | Channel partitioning by per-sender codes; receiver decodes with the sender's code |
| BSS | An AP plus its associated stations |
| SSID | Name of an 802.11 network/AP |
| Beacon frame | Periodic AP frame advertising SSID and MAC address |
| Passive / active scanning | Discovering APs by listening for beacons / sending probe requests |
| Association | Binding a station to exactly one AP |
| CSMA/CA | 802.11 random access with carrier sense, frozen random backoff, no collision detection |
| SIFS / DIFS | Short gap before ACK/CTS / longer gap before a new transmission |
| RTS / CTS | Short control frames that reserve the channel against hidden terminals |
| Address 3 | 802.11 field holding the MAC of the subnet's router interface |
| FHSS | Pseudo-random per-slot channel hopping used by Bluetooth |
| Piconet | Bluetooth network: one master, up to 7 active clients, up to 255 parked |
| IMSI | 64-bit globally unique subscriber ID on the SIM |
| eNode-B | LTE base station |
| MME | LTE control element for authentication, tunnel setup, location tracking |
| HSS | Home database of subscribers, used for authentication and location |
| S-GW / P-GW | LTE data-plane gateways; P-GW faces the Internet and does NAT |
| GTP / TEID | Tunneling protocol over UDP for user data / identifier of a tunnel endpoint |
| OFDM | Orthogonal FDM plus TDM slot allocation used by LTE |
| Paging | MME-initiated broadcast to locate and wake an idle device |
| mmWave (FR2) | 5G band 24-52 GHz: high capacity, short range |
| AMF / SMF / UPF | 5G core functions: access and mobility, session management, user-plane forwarding |
| Home / visited (foreign) network | Subscriber's own provider network / network it is roaming on |
| Care-of address | Transient address used in a visited or foreign network |
| Indirect / direct routing | Via home network / correspondent tunnels straight to visited network |
| Triangle routing | Detour through the home network inherent in indirect routing |
| Home agent / foreign agent | Mobile IP equivalents of HSS and MME |
| Split connection | Splitting TCP into wireless and wired segments at the base station |

## Key Takeaways

- Wireless links suffer path loss, interference, and multipath, giving high, variable BER; hence link-layer ARQ (and FEC in LTE) on top of CRC.
- Higher SNR lowers BER for a given modulation; faster modulations need higher SNR. Rate adaptation picks the fastest rate meeting a BER target (802.11: down after 2 missed ACKs, up after 10 successes).
- Hidden terminals and fading make collisions undetectable, so 802.11 uses CSMA/CA (backoff that freezes while busy, whole-frame transmission, ACKs after SIFS, DIFS before data) with optional RTS/CTS for long frames.
- 802.11 addresses: A1 receiver, A2 transmitter, A3 router interface (the AP bridges to Ethernet without understanding IP), A4 for ad hoc AP-to-AP forwarding.
- In 2.4 GHz WiFi, channels 1, 6, 11 are the only non-overlapping triple; association uses passive or active scanning, then DHCP.
- Moving between BSSs in one subnet keeps IP address and TCP connections; crossing a router requires network-layer mobility.
- LTE splits control plane (MME, HSS) from data plane (base station, S-GW, P-GW, joined by GTP-over-UDP tunnels), so handover only moves the base-station end of a tunnel.
- LTE radio uses OFDM with 0.5 ms slots reallocated every 1 ms; attachment is sync, mutual authentication, tunnel setup; sleep modes are discontinuous reception and idle with paging.
- 5G raises capacity through cell density, spectrum, and spectral efficiency (massive MIMO), uses FR1 and mmWave FR2, is not radio-compatible with 4G, and has a virtualized core where AMF and SMF replace the MME.
- Indirect routing (4G, Mobile IP) is transparent and handles moves easily but causes triangle routing; direct routing is efficient but needs location queries and correspondent updates.
- TCP treats all loss as congestion; fixes are local recovery, wireless-aware TCP, and split connections.
