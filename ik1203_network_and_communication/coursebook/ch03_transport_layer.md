# Chapter 3: Transport Layer

## Overview

The transport layer sits between the application and network layers and provides logical communication between processes on different hosts. The chapter alternates between general principles and their realization in the Internet's two transport protocols, UDP and TCP. It shows how host-to-host delivery (IP) is extended to process-to-process delivery via multiplexing, then builds a reliable data transfer protocol step by step over an increasingly hostile channel and maps those ideas onto TCP. The second half covers congestion control in general and in TCP (slow start, congestion avoidance, fast recovery, AIMD, CUBIC, ECN, delay-based schemes), fairness, and QUIC. Reliable transfer and congestion control are two of the most fundamental problems in networking, so this chapter is central to the course.

## 3.1 Introduction and Transport-Layer Services

- A transport protocol provides **logical communication**: to the application, the two hosts appear directly connected.
- Transport protocols run **only in end systems**. Routers act on network-layer fields and never inspect the segment.
- Sender: application messages are split into chunks, a header is added to form a **segment**, and the segment is encapsulated in a network-layer **datagram**. Receiver: the reverse.
- The book uses "segment" for both TCP and UDP packets and reserves "datagram" for the network layer.

### 3.1.1 Relationship Between Transport and Network Layers

- Network layer: logical communication between **hosts**. Transport layer: between **processes**.
- Household analogy: houses = hosts, kids = processes, letters = messages, the kids handling mail at home = transport protocol, postal service = network protocol.
- Transport services are constrained by the network layer: without delay or bandwidth guarantees from IP, the transport layer cannot offer them.
- Some services can still be added on top: **reliable data transfer** over a lossy network, and **encryption**.

### 3.1.2 Overview of the Transport Layer in the Internet

- IP is **best-effort**: no guarantee of delivery, ordering, or integrity, so it is unreliable.
- Minimal services offered by both UDP and TCP: **process-to-process delivery** (multiplexing/demultiplexing) and **error checking**. UDP offers nothing more.
- TCP adds **reliable data transfer** (flow control, sequence numbers, ACKs, timers) and **congestion control**, which is a service to the Internet as a whole: it keeps any one connection from swamping links and aims for equal bandwidth shares. UDP traffic is unregulated.

## 3.2 Multiplexing and Demultiplexing

- **Demultiplexing**: delivering data in an arriving segment to the correct **socket**.
- **Multiplexing**: gathering data from sockets, adding headers, and passing segments down.
- Needed whenever one protocol serves several entities above it.
- Each segment carries **source port** and **destination port** fields (16 bits, 0 to 65535). Ports 0 to 1023 are **well-known ports** (HTTP 80, FTP 21), assigned by IANA.

### Connectionless Multiplexing and Demultiplexing

- A UDP socket gets an OS-assigned unused port (1024 to 65535) unless `bind()` sets one. Servers usually bind to a known port; clients let the OS choose.
- A UDP socket is identified by a **two-tuple**: (destination IP, destination port). Segments from different sources with the same destination IP and port reach the **same socket**.
- The source port serves as the return address; the server copies it into the destination port of its reply.

### Connection-Oriented Multiplexing and Demultiplexing

- A TCP socket is identified by a **four-tuple**: (source IP, source port, destination IP, destination port). Segments differing in source IP or port go to **different sockets** (except the initial SYN, which goes to the welcoming socket).
- The server listens on a **welcoming socket**. When a connection request (SYN) arrives, `accept()` creates a new **connection socket** bound to that four-tuple.
- Two clients may use the same source port to the same server port; their source IPs keep them apart.

### Web Servers and TCP

- All requests to a Web server use destination port 80; clients are distinguished by source IP and port.
- Servers often use one process with a thread and connection socket per client. Non-persistent HTTP creates and closes a socket per request, which can burden a busy server.
- Port scanners (nmap) find which ports accept connections, useful to administrators and attackers alike.

## 3.3 Connectionless Transport: UDP

- UDP (RFC 768) adds only multiplexing/demultiplexing and a checksum to IP. It is **connectionless**: no handshake.
- DNS is a typical UDP application: send a query, and on no reply retry, try another server, or give up.

### Why choose UDP

- **Finer application control over timing**: data is sent immediately, with no congestion throttling or persistent retransmission. Real-time apps want a minimum rate and tolerate some loss.
- **No connection establishment**: no handshake delay (the main reason DNS uses UDP; QUIC uses UDP for the same reason).
- **No connection state**: no buffers or congestion variables, so a server can handle more clients.
- **Small header**: 8 bytes versus TCP's 20.

| | UDP | TCP |
|---|---|---|
| Connection setup | None | 3-way handshake |
| Reliability, ordering | No | Yes |
| Flow / congestion control | No / No | Yes / Yes |
| Connection state | None | Buffers, seq/ACK numbers, cwnd, rwnd |
| Header size | 8 bytes | 20 bytes (typical) |
| Socket identity | 2-tuple | 4-tuple |
| Typical uses | DNS, SNMP, real-time media, QUIC/HTTP/3 | Web (HTTP/1.1, HTTP/2), e-mail, SSH, file transfer |

- SNMP uses UDP because management must work when the network is stressed.
- Without congestion control, high-rate UDP senders can cause heavy loss and crowd out TCP flows. Reliability can still be built into the application over UDP, as QUIC does.

### 3.3.1 UDP Segment Structure

```
 0                16               31
+-----------------+-----------------+
|  Source port #  |   Dest. port #  |
+-----------------+-----------------+
|     Length      |    Checksum     |
+-----------------+-----------------+
|      Application data (message)   |
+-----------------------------------+
```

- **Length**: bytes in the segment (header plus data). **Checksum**: error detection, also covering some IP header fields.

### 3.3.2 UDP Checksum

- The sender adds all 16-bit words using 1s complement arithmetic (any carry out of the top bit wraps around to the bottom). The checksum is the bitwise inversion of this sum.
- The receiver adds all words plus the checksum. If there are no errors the result is all ones:

$$\left(\sum_i w_i\right)_{\text{wrap}} + \text{checksum} = 1111\,1111\,1111\,1111_2$$

  where $w_i$ are the 16-bit words. Any 0 bit means an error was detected.
- Example: 0110011001100000 + 0101010101010101 + 1000111100001100 = 0100101011000010 (after wraparound), so the checksum is 1011010100111101.
- The checksum is needed even though some links check errors, because not all links do and routers can corrupt bits in memory. This follows the **end-to-end principle**: functions required end-to-end may be of little value at lower layers.
- UDP detects errors but does not recover; damaged segments are dropped or passed up with a warning.

## 3.4 Principles of Reliable Data Transfer

- Goal: give the upper layer a **reliable channel** (no corruption, no loss, in order) built on an **unreliable channel**.
- Interfaces: `rdt_send()` (from above at the sender), `udt_send()` (into the unreliable channel), `rdt_rcv()` (packet arrives at the receiver), and `deliver_data()` (up to the application).
- Assumptions: unidirectional data (control packets still flow back) and **no reordering**. Protocols are specified as **FSMs**, with transitions labeled event/action ($\Lambda$ = none).

### 3.4.1 Building a Reliable Data Transfer Protocol

**rdt1.0 (perfect channel).** The sender packetizes and sends, and the receiver extracts and delivers. No feedback is needed.

**rdt2.0 (bit errors).** Uses **ARQ (Automatic Repeat reQuest)**, which needs three things:
- **Error detection** (checksum).
- **Receiver feedback**: **ACK** (positive) and **NAK** (negative).
- **Retransmission** on NAK.

The sender cannot accept new data while waiting for feedback, which makes it a **stop-and-wait** protocol. The fatal flaw is that ACK/NAKs can themselves be corrupted. Simply retransmitting on a garbled ACK/NAK creates **duplicates** that the receiver cannot tell apart from new data.

**rdt2.1 (sequence numbers).** Data packets carry a **sequence number**. For stop-and-wait, 1 bit (0/1) is enough: the same number means a retransmission, an alternating one means new data. The receiver re-ACKs duplicates without delivering them, and the FSMs double in size.

**rdt2.2 (NAK-free).** The receiver instead sends an **ACK for the last correctly received packet**, carrying its sequence number. A **duplicate ACK** acts as an implicit NAK, which is the idea behind TCP's duplicate ACKs.

**rdt3.0 (errors and loss).** Packets or ACKs may be **lost**. The sender starts a **countdown timer** on every send and retransmits on timeout. It cannot tell loss from delay, so it always retransmits. Premature timeouts cause duplicates, which the sequence numbers already handle. This is the **alternating-bit protocol**.

| Version | Channel | Problem addressed | Mechanism added |
|---|---|---|---|
| rdt1.0 | Perfect | None | Plain send/deliver |
| rdt2.0 | Bit errors | Corrupted data | Checksum, ACK/NAK, retransmit |
| rdt2.1 | Bit errors in data and feedback | Duplicates from garbled ACK/NAK | 1-bit sequence numbers |
| rdt2.2 | Bit errors | Eliminate NAKs | Numbered ACKs, duplicate ACK as NAK |
| rdt3.0 | Bit errors and loss | Lost data or ACK | Timer plus retransmission |

### 3.4.2 Pipelined Reliable Data Transfer Protocols

- rdt3.0 is correct but slow. Example: $RTT = 30$ ms, $R = 1$ Gbps, $L = 8000$ bits, so $d_{\text{trans}} = L/R = 8\ \mu$s.
- **Sender utilization** (fraction of time spent transmitting):

$$U_{\text{sender}} = \frac{L/R}{RTT + L/R} = \frac{0.008}{30.008} \approx 0.00027$$

  where $L$ is the packet size in bits, $R$ the link rate in bits/s, and $RTT$ the round-trip time. Effective throughput is about 267 kbps on a 1 Gbps link.
- **Pipelining** allows $N$ unACKed packets in flight, giving $U \approx \frac{N \cdot L/R}{RTT + L/R}$.
- Consequences: a larger sequence number range, sender buffering of unACKed packets (and possibly receiver buffering), and a choice between **Go-Back-N** and **Selective Repeat**.

### 3.4.3 Go-Back-N (GBN)

- At most $N$ unACKed packets. `base` is the oldest unACKed packet and `nextseqnum` the next to send. The sequence space divides into ACKed $[0,\text{base}-1]$, in flight $[\text{base},\text{nextseqnum}-1]$, usable $[\text{nextseqnum},\text{base}+N-1]$, and not usable beyond that.
- The window slides forward as ACKs arrive (**sliding-window protocol**). With a $k$-bit field, sequence numbers live in $[0, 2^k-1]$ modulo $2^k$.
- **Sender** has three events:
  - Data from above: send if the window is not full, otherwise refuse or buffer it.
  - **Cumulative ACK** $n$: everything up to $n$ has been received, so `base` becomes $n+1$.
  - **Timeout**: a single timer (for the oldest unACKed packet) expires, and the sender **resends all** unACKed packets.
- **Receiver**: delivers and ACKs only the expected in-order packet. It **discards** out-of-order packets and re-ACKs the last in-order one.
  - The receiver keeps only `expectedseqnum` and needs no buffer.
  - The cost is that discarded packets must be resent.
- GBN already contains most TCP ingredients: sequence numbers, cumulative ACKs, checksums, and timeout/retransmit.

### 3.4.4 Selective Repeat (SR)

- GBN problem: with large windows and a large bandwidth-delay product, a single error triggers many needless retransmissions.
- SR resends **only suspected lost packets**, so every packet must be **individually ACKed**.
- **Sender**:
  - Each packet has its **own logical timer**, and a timeout resends only that packet.
  - An ACK marks its packet. If the ACKed packet is `send_base`, the window advances to the smallest unACKed packet and newly eligible packets are sent.
- **Receiver**:
  - Packet in $[\text{rcv\_base}, \text{rcv\_base}+N-1]$: ACK it and buffer it. If it is `rcv_base`, deliver it together with the consecutive buffered packets and advance the window.
  - Packet in $[\text{rcv\_base}-N, \text{rcv\_base}-1]$: **re-ACK it**. The sender may have lost the original ACK and would otherwise never advance.
  - Anything else is ignored.
- Sender and receiver windows are **not always aligned**, which causes trouble with a finite sequence space. Example: sequence numbers {0,1,2,3}, window 3. If all ACKs for 0 to 2 are lost, the retransmitted "0" looks the same to the receiver as a new packet 0 sent after 3. To avoid this ambiguity:

$$N \leq \frac{2^k}{2}$$

  where $N$ is the window size and $2^k$ the number of sequence numbers. GBN only needs $N \leq 2^k - 1$.

| Aspect | Go-Back-N | Selective Repeat |
|---|---|---|
| ACKs | Cumulative | Individual |
| Out-of-order packets at receiver | Discarded | Buffered |
| Receiver state | `expectedseqnum` only | Buffer of up to $N$ packets |
| Timers | One (oldest unACKed) | One per packet |
| On loss | Resend all unACKed | Resend only the lost packet |
| Max window ($k$-bit seq. numbers) | $2^k - 1$ | $2^{k-1}$ |

- **Reordering** in real networks can resurrect old packets with reused sequence numbers. In practice a number is not reused until old packets have surely expired, assuming a **maximum packet lifetime** (about 3 minutes in TCP high-speed extensions).
- Summary of mechanisms: **checksum** (bit errors), **timer** (loss, may cause duplicates), **sequence number** (gaps and duplicates), **ACK** (individual or cumulative), **NAK**, and **window/pipelining** (utilization, sized by receiver buffer and/or congestion).

## 3.5 Connection-Oriented Transport: TCP

### 3.5.1 The TCP Connection

- **Connection-oriented**: the two sides handshake to initialize state. The connection is **logical**, with state only in the end systems; routers see only datagrams.
- **Full-duplex** and **point-to-point** (no multicast).
- Setup is a **three-way handshake**: the first two segments carry no data, the third may.
- The application writes into the socket and TCP buffers the data in a **send buffer**, sending "at its own convenience." The receiver places data in a **receive buffer** for the application to read.
- **MSS** is the maximum **application data** per segment, excluding headers. It is derived from the **MTU** (largest link-layer frame) so that segment plus 40 bytes of TCP/IP headers fit in one frame. Ethernet's 1500-byte MTU gives MSS = 1460 bytes.

### 3.5.2 TCP Segment Structure

```
 0                               16                              31
+-------------------------------+-------------------------------+
|        Source port #          |         Dest port #           |
+-------------------------------+-------------------------------+
|                        Sequence number                        |
+---------------------------------------------------------------+
|                     Acknowledgment number                     |
+-------+-------+-+-+-+-+-+-+-+-+-------------------------------+
|Hdr len|Unused |C|E|U|A|P|R|S|F|        Receive window         |
|       |       |W|C|R|C|S|S|Y|I|                               |
|       |       |R|E|G|K|H|T|N|N|                               |
+-------+-------+-+-+-+-+-+-+-+-+-------------------------------+
|       Internet checksum       |      Urgent data pointer      |
+-------------------------------+-------------------------------+
|                     Options (variable length)                 |
+---------------------------------------------------------------+
|                             Data                              |
+---------------------------------------------------------------+
```

- **Ports** (16 bits each) are used for multiplexing. **Sequence** and **acknowledgment numbers** (32 bits each) are used for reliable transfer.
- **Header length** (4 bits, in 32-bit words): the header is usually 20 bytes when there are no options.
- **Flags**:
  - **ACK**: the ACK field is valid.
  - **SYN/FIN/RST**: connection setup, teardown, and reset.
  - **ECE/CWR**: ECN.
  - **PSH/URG**: push and urgent data. These and the urgent pointer are rarely used.
- **Receive window** (16 bits): flow control. **Checksum**: as in UDP. **Options**: MSS negotiation, window scaling, and timestamps.

#### Sequence and acknowledgment numbers

- TCP views data as an ordered **byte stream**. The **sequence number** of a segment is the stream number of its **first byte**. For example, a 500,000-byte file with MSS 1000 produces segments numbered 0, 1000, 2000, and so on.
- The **acknowledgment number** is the sequence number of the **next byte expected**. Having received bytes 0 to 535, a host sends ACK 536.
- ACKs are **cumulative**: if bytes 0 to 535 and 900 to 1000 have arrived, the ACK is still 536. The RFCs leave handling of out-of-order data open; in practice receivers buffer it.
- **Initial sequence numbers** are chosen randomly, so stale segments from old connections are not mistaken for valid ones.
- Telnet example (ISNs 42 and 79):
  - The client sends Seq=42, ACK=79, data 'C'.
  - The server echoes with Seq=79, ACK=43, data 'C'. The ACK is **piggybacked** on data.
  - The client replies Seq=43, ACK=80, with no data.

### 3.5.3 Round-Trip Time Estimation and Timeout

- The timeout must be larger than the RTT, but not so large that loss recovery becomes slow.
- **SampleRTT** is measured for one unACKed segment at a time and **never for retransmitted segments** (Karn), because the ACK would be ambiguous.
- Smoothing uses an **EWMA** (exponentially weighted moving average), which weights recent samples more:

$$\text{EstimatedRTT} = (1-\alpha)\,\text{EstimatedRTT} + \alpha\,\text{SampleRTT}, \quad \alpha = 0.125$$

- Variability:

$$\text{DevRTT} = (1-\beta)\,\text{DevRTT} + \beta\,\left|\text{SampleRTT} - \text{EstimatedRTT}\right|, \quad \beta = 0.25$$

- Timeout, with a margin that grows when RTT fluctuates:

$$\text{TimeoutInterval} = \text{EstimatedRTT} + 4\cdot\text{DevRTT}$$

- The initial timeout is **1 s**. Each timeout **doubles** the interval. Once new ACKs arrive and the estimates update, the formula is used again.

### 3.5.4 Reliable Data Transfer

- TCP delivers a byte stream that is uncorrupted, gap-free, duplicate-free, and in order. It uses a **single retransmission timer** (RFC 6298), tied to the oldest unACKed segment.

```
event: data from application
    create segment seq = NextSeqNum; start timer if not running
    pass to IP; NextSeqNum += length(data)
event: timeout
    retransmit unACKed segment with smallest seq; restart timer
event: ACK with value y
    if y > SendBase:
        SendBase = y                       # cumulative
        restart timer if unACKed segments remain
    else:                                  # duplicate ACK
        dupcount[y]++
        if dupcount[y] == 3: resend segment with seq y   # fast retransmit
```

- Scenarios:
  - A lost ACK leads to a timeout and resend; the receiver discards the duplicate.
  - A premature timeout resends only the oldest segment.
  - If ACK 100 is lost but ACK 120 arrives before the timeout, nothing is resent.
- **Timeout doubling** is exponential backoff (e.g., 0.75, 1.5, 3.0 s). It is a limited form of congestion control, since timeouts usually indicate congestion.

#### Fast retransmit

Receiver ACK generation (RFC 5681):

| Receiver event | Action |
|---|---|
| In-order segment, all prior data ACKed | Delayed ACK: wait up to 500 ms for another segment |
| In-order segment, another in-order segment awaiting ACK | Immediately send one cumulative ACK |
| Out-of-order segment (gap detected) | Immediately send **duplicate ACK** for next expected byte |
| Segment filling the gap (partly or fully) | Immediately ACK if it starts at the lower end of the gap |

- TCP has no NAKs, so a gap produces a run of duplicate ACKs. After **three duplicate ACKs**, the sender resends the missing segment before its timer expires (**fast retransmit**).

#### GBN or SR?

- TCP is GBN-like in its cumulative ACKs and in keeping only `SendBase` and `NextSeqNum`.
- It is SR-like because receivers buffer out-of-order segments and the sender resends at most the one missing segment. With **SACK** (RFC 2018) it resembles SR even more. TCP is best seen as a **hybrid**.

### 3.5.5 Flow Control

- **Flow control** is speed matching that prevents overflow of the **receiver's buffer**. It is distinct from **congestion control**, which protects the **network**.
- The receiver (assuming it discards out-of-order data) must satisfy $\text{LastByteRcvd} - \text{LastByteRead} \leq \text{RcvBuffer}$ and advertises the spare room:

$$\text{rwnd} = \text{RcvBuffer} - (\text{LastByteRcvd} - \text{LastByteRead})$$

  where `RcvBuffer` is the buffer size, `LastByteRcvd` the last byte placed in the buffer, and `LastByteRead` the last byte the application read.
- The sender keeps $\text{LastByteSent} - \text{LastByteAcked} \leq \text{rwnd}$.
- **Zero window**: if rwnd = 0 and the receiver has nothing to send, the sender would never learn that space opened up. The sender therefore keeps sending **1-byte probe segments**, whose ACKs eventually carry a nonzero rwnd.
- UDP has no flow control, so a slow reader's socket buffer overflows and segments are lost.

### 3.5.6 TCP Connection Management

**Three-way handshake:**
1. **SYN**: SYN=1, seq = random `client_isn`, no data.
2. **SYNACK**: the server allocates buffers and variables and sends SYN=1, seq = `server_isn`, ack = `client_isn + 1`.
3. **ACK**: the client allocates its state and sends SYN=0, seq = `client_isn + 1`, ack = `server_isn + 1`. This segment may carry data.

**Teardown:** the closing side sends **FIN**, and the peer ACKs it. Later the peer sends its own FIN, which is ACKed. The client then waits in **TIME_WAIT** (typically 30 s to 2 min) so it can resend the final ACK if it was lost.

| Client states | Server states |
|---|---|
| CLOSED, send SYN, enter SYN_SENT | CLOSED, create listen socket, enter LISTEN |
| Receive SYNACK, send ACK, enter ESTABLISHED | Receive SYN, send SYNACK, enter SYN_RCVD |
| Send FIN, enter FIN_WAIT_1 | Receive ACK, enter ESTABLISHED |
| Receive ACK, enter FIN_WAIT_2 | Receive FIN, send ACK, enter CLOSE_WAIT |
| Receive FIN, send ACK, enter TIME_WAIT | Send FIN, enter LAST_ACK |
| Wait, then CLOSED | Receive ACK, enter CLOSED |

- A SYN to a port with no listener gets an **RST** segment. For UDP, an ICMP message is sent instead.
- nmap SYN scan outcomes:
  - SYNACK means the port is **open**.
  - RST means it is **closed**, but not firewalled.
  - No reply means the probe was probably blocked by a firewall.
- **SYN flood**: the attacker sends many SYNs and never completes the handshake, exhausting the resources held for half-open connections. The defense is **SYN cookies**:
  - The server sets its ISN to a hash of the IPs, ports, and a secret, and stores no state.
  - A valid ACK carries cookie + 1, which the server can verify by recomputing the hash.

## 3.6 Principles of Congestion Control

- Loss usually comes from router buffer overflow. Retransmission treats the symptom; **congestion control** treats the cause, which is senders sending too fast.

### 3.6.1 The Causes and the Costs of Congestion

Notation: $\lambda_{in}$ is the original data rate, $\lambda'_{in}$ the **offered load** (original plus retransmissions), $\lambda_{out}$ the delivered throughput, and $R$ the link capacity.

| Scenario | Setup | Behavior | Cost of congestion |
|---|---|---|---|
| 1 | 2 senders, 1 router, infinite buffers, no retransmission | Throughput caps at $R/2$ per connection; delay grows without bound as $\lambda_{in} \to R/2$ | Large queuing delay near capacity |
| 2 | 2 senders, finite buffers, retransmission | Perfect knowledge: $\lambda_{out}=\lambda_{in}$. Retransmit only on known loss: at $\lambda'_{in}=R/2$, goodput is about $R/3$. Premature timeouts (each packet sent twice): goodput tends to $R/4$ | Retransmissions needed for lost packets; unneeded duplicates waste bandwidth |
| 3 | 4 senders, multihop paths, finite buffers | As offered load grows very large, the A to C throughput goes to **zero** because downstream routers fill with competing traffic | Upstream capacity used by packets dropped later is wasted (**congestion collapse**) |

### 3.6.2 Approaches to Congestion Control

| Approach | Congestion signal | Examples |
|---|---|---|
| **End-to-end** | Inferred by hosts from loss and delay; no network help | Classic TCP (timeout, 3 duplicate ACKs); delay-based TCP |
| **Network-assisted** | Explicit router feedback (a bit or an explicit rate) | DECnet, IBM SNA, ATM ABR; ECN in IP/TCP |

- Feedback can be a **choke packet** sent directly by a router, or a **mark** in a forward packet that the receiver relays back to the sender (taking a full RTT).

## 3.7 TCP Congestion Control

### 3.7.1 Classic TCP Congestion Control

- The sender limits its unACKed data with a **congestion window**:

$$\text{LastByteSent} - \text{LastByteAcked} \leq \min\{\text{cwnd},\ \text{rwnd}\}$$

  The send rate is therefore roughly $\text{cwnd}/RTT$ bytes/s.
- A **loss event** (timeout or three duplicate ACKs) signals congestion. ACKs signal that all is well and drive window growth, so TCP is **self-clocking**.
- Guiding principles:
  - A lost segment means the rate should decrease.
  - An ACK means the rate can increase.
  - **Bandwidth probing**: increase until loss, back off, and repeat. Each sender works only from local information.

#### Slow start

- cwnd starts at 1 MSS (rate about MSS/RTT) and grows by **1 MSS per new ACK**, so it **doubles every RTT**.
- Slow start ends in one of three ways:
  - **Timeout**: `ssthresh = cwnd/2`, `cwnd = 1 MSS`, restart slow start.
  - **cwnd reaches ssthresh**: switch to congestion avoidance.
  - **3 duplicate ACKs**: fast retransmit and enter fast recovery.

#### Congestion avoidance

- cwnd grows by **1 MSS per RTT** (linear), usually as $\text{cwnd} \mathrel{+}= \text{MSS}\cdot\text{MSS}/\text{cwnd}$ per ACK.
- **Timeout**: `ssthresh = cwnd/2`, `cwnd = 1 MSS`, back to slow start.
- **3 duplicate ACKs** call for a milder reaction, since segments are still getting through: `ssthresh = cwnd/2`, `cwnd = ssthresh + 3 MSS`, retransmit, and enter fast recovery.

#### Fast recovery

- cwnd grows by 1 MSS for each further duplicate ACK.
- When the **new ACK** for the missing segment arrives, `cwnd = ssthresh` and TCP moves to congestion avoidance. A **timeout** sends it back to slow start.

#### State transitions (initial: cwnd = 1 MSS, ssthresh = 64 KB)

| State | Event | Action | Next state |
|---|---|---|---|
| Slow start | New ACK | cwnd += MSS | Slow start |
| Slow start | cwnd >= ssthresh | None | Congestion avoidance |
| Slow start or CA | 3rd duplicate ACK | ssthresh = cwnd/2; cwnd = ssthresh + 3 MSS; retransmit | Fast recovery |
| Congestion avoidance | New ACK | cwnd += MSS*(MSS/cwnd) | Congestion avoidance |
| Fast recovery | Duplicate ACK | cwnd += MSS | Fast recovery |
| Fast recovery | New ACK | cwnd = ssthresh | Congestion avoidance |
| Any | Timeout | ssthresh = cwnd/2; cwnd = 1 MSS; retransmit | Slow start |

#### Tahoe versus Reno

| | TCP Tahoe | TCP Reno |
|---|---|---|
| Timeout | cwnd = 1 MSS, slow start | cwnd = 1 MSS, slow start |
| 3 duplicate ACKs | cwnd = 1 MSS, slow start | cwnd = ssthresh + 3 MSS, fast recovery |
| Fast recovery | No | Yes |

- Book example: ssthresh = 8 MSS. A triple duplicate ACK occurs at cwnd = 12 MSS, so the new ssthresh is 6 MSS. Reno continues linearly from 9 MSS; Tahoe drops to 1 MSS and slow-starts back up to 6 MSS.

#### AIMD

- Ignoring slow start, TCP does **additive increase** (+1 MSS per RTT) and **multiplicative decrease** (halving on loss). The result is a **sawtooth** cwnd.
- AIMD was later shown to work as a distributed, asynchronous optimization of network performance.

#### TCP CUBIC

- Motivation: if the bottleneck has not changed, halving the rate and then growing slowly is too cautious.
- CUBIC (RFC 8312) changes **only congestion avoidance**. $W_{max}$ is the cwnd at the last loss, and $K$ is the time when the window would return to $W_{max}$. Growth follows a cubic in $(t-K)$, roughly $W(t) = C\,(t-K)^3 + W_{max}$.
- Growth is fast when far below $W_{max}$, cautious near it, and accelerates past $K$ to find a new operating point. CUBIC achieves higher throughput than Reno, is the Linux default, and was used by about half of popular Web servers in 2014.

#### Average Reno throughput

- With $W$ the window at loss and RTT roughly constant, the rate oscillates linearly between $W/(2\,RTT)$ and $W/RTT$:

$$\text{average throughput} \approx 0.75\cdot\frac{W}{RTT}$$

- Front-end **TCP splitting** reduces slow-start delay for distant data centers from about $4\cdot RTT$ toward about $1\cdot RTT$.

### 3.7.2 Network-Assisted ECN and Delay-Based Congestion Control

**Explicit Congestion Notification (RFC 3168):**
- Two ECN bits in the IP header's Type of Service field are used.
  - One setting marks that a router is congested, ideally before loss occurs.
  - Another tells routers that the endpoints are ECN-capable.
- The receiver echoes the mark by setting **ECE** in its TCP ACK. The sender **halves cwnd** (as for a fast-retransmit loss) and sets **CWR** in its next segment.
- ECN is also used by DCCP, DCTCP, and DCQCN.

**Delay-based control:**
- **TCP Vegas** tracks $RTT_{min}$ (the uncongested path RTT). If the measured throughput is close to $\text{cwnd}/RTT_{min}$, it increases the rate; if it is much lower, the path is congested and it decreases. The principle is "keep the pipe just full, but no fuller."
- **BBR** builds on Vegas and competes fairly with other TCPs. Google uses it in its B4 network and on public servers. Others include TIMELY, Compound TCP, and FAST.

### 3.7.3 Fairness

- **Fair** means $K$ connections sharing a bottleneck of rate $R$ each get about $R/K$.
- Chiu-Jain argument (two flows, same MSS and RTT):
  - Additive increase moves the operating point along a 45-degree line.
  - Multiplicative decrease moves it halfway toward the origin, which halves the gap between the flows.
  - Repeating this converges to oscillation around the intersection of the **equal-share line** and the **full-utilization line**.
- Fairness breaks down in practice:
  - Flows with **smaller RTT** grab bandwidth faster.
  - **UDP** flows do not back off and can crowd out TCP.
  - **Parallel TCP connections** win a larger share. With 9 single-connection apps, a new app with 1 connection gets about $R/10$; with 11 connections it gets more than $R/2$.

## 3.8 Evolution of Transport-Layer Functionality

- Many TCP variants are now deployed: CUBIC, DCTCP, CTCP, BBR, and versions for wireless, long fat pipes, reordering, data centers, and multipath. Their main common ground is the segment format and the expectation that they compete fairly.
- When neither UDP nor TCP fits, designers can build transport functions at the application layer over UDP.

### QUIC: Quick UDP Internet Connections

- QUIC is an **application-layer protocol over UDP** for secure HTTP, widely deployed by Google and carrying over 7% of Internet traffic at the time. HTTP/3 runs on QUIC. The stack changes from HTTP/2 / TLS / TCP / IP to HTTP/3 / QUIC / UDP / IP.
- **Connection-oriented and secure**: endpoints keep connection state, including connection IDs. All packets are encrypted. The connection handshake and the TLS-style handshakes are **combined**, saving the RTTs needed by TCP followed by TLS.
- **Streams**: many reliable, in-order, bidirectional streams are multiplexed over one connection, each with a stream ID. In HTTP/3, each Web object can get its own stream. SCTP introduced this idea earlier.
- **Per-stream reliability with TCP-friendly congestion control**: a lost UDP segment stalls only the streams it carried. This avoids TCP's **head-of-line blocking**, where one loss blocks every request sharing the byte stream. ACKs are TCP-like, and congestion control is based on **TCP NewReno**.
- Because QUIC lives in user space, it evolves at "application-update timescales," much faster than kernel TCP.

## 3.9 Summary

- Transport services range from UDP's bare multiplexing plus checksum to TCP's reliable, flow- and congestion-controlled byte stream. They are bounded by what the network layer offers, though reliability and security can be layered on top.
- Reliable transfer combines ACKs, timers, retransmissions, and sequence numbers, and can be implemented at any of the upper four layers.
- TCP's complexity (connection management, RTT estimation, flow control, reliability) is hidden behind the socket API.
- Congestion control is essential to avoid gridlock. Classic TCP's end-to-end AIMD also approximates fair sharing, and newer variants (CUBIC, ECN, delay-based) and QUIC continue to evolve the layer.

## Key Terms

| Term | Definition |
|---|---|
| Segment | Transport-layer packet, carried inside an IP datagram |
| Best-effort service | IP's model: no guarantees of delivery, order, or integrity |
| Multiplexing / demultiplexing | Combining socket data into segments / delivering segments to the right socket |
| Port number | 16-bit socket identifier; 0 to 1023 are well-known ports |
| Two-tuple / four-tuple | UDP socket ID (dest IP, port) / TCP socket ID (src IP, src port, dest IP, dest port) |
| Internet checksum | 1s complement of the wrapped 1s complement sum of 16-bit words |
| End-to-end principle | Functions needed end-to-end belong at the endpoints rather than lower layers |
| ARQ | Automatic Repeat reQuest: error detection, feedback, retransmission |
| ACK / NAK | Positive / negative acknowledgment |
| Stop-and-wait | Sender waits for an ACK before sending the next packet |
| Alternating-bit protocol | rdt3.0, with 1-bit sequence numbers and a timer |
| Sender utilization | Fraction of time the sender spends transmitting |
| Pipelining | Multiple unACKed packets in flight |
| Sliding window | Range of N sequence numbers allowed in flight, advancing with ACKs |
| Go-Back-N | Cumulative ACKs, one timer, resend all unACKed packets on timeout |
| Selective Repeat | Individual ACKs, receiver buffering, per-packet retransmission |
| Cumulative ACK | Acknowledges all data up to a given point |
| MSS / MTU | Max application data per TCP segment / max link-layer frame size |
| TCP sequence number | Byte-stream number of the first data byte in a segment |
| TCP acknowledgment number | Next byte the receiver expects |
| Piggybacking | ACK carried in a segment that also carries data |
| EstimatedRTT / DevRTT | EWMA of RTT samples / EWMA of their deviation |
| TimeoutInterval | EstimatedRTT + 4 DevRTT |
| Duplicate ACK | Re-ACK of already acknowledged data, indicating a gap |
| Fast retransmit | Resending after three duplicate ACKs, before timeout |
| Flow control / rwnd | Protecting the receiver buffer / advertised spare buffer space |
| Three-way handshake | SYN, SYNACK, ACK connection setup |
| SYN flood / SYN cookie | DoS via half-open connections / stateless defense encoding state in the ISN |
| TIME_WAIT | Final client state that allows resending the last ACK |
| Congestion window (cwnd) | Sender limit on unACKed data based on perceived congestion |
| ssthresh | Threshold between slow start and congestion avoidance |
| Slow start | cwnd doubles each RTT |
| Congestion avoidance | cwnd grows by about 1 MSS per RTT |
| Fast recovery | Reno phase after a triple duplicate ACK, avoiding a reset to 1 MSS |
| AIMD | Additive increase, multiplicative decrease |
| Self-clocking | Window growth paced by ACK arrivals |
| TCP CUBIC | Congestion avoidance using cubic growth around W_max |
| ECN (ECE/CWR) | Router congestion marks echoed by the receiver; sender confirms window reduction |
| TCP Vegas / BBR | Delay-based congestion control |
| Fairness | Each of K flows on a bottleneck of rate R gets about R/K |
| QUIC | Encrypted, multi-stream, reliable transport over UDP, used by HTTP/3 |
| Head-of-line blocking | One loss delays all later data in an ordered stream |

## Key Takeaways

- The transport layer provides process-to-process delivery in end systems only. Its guarantees are bounded by IP's best-effort service, though reliability and security can be added on top.
- UDP demultiplexes on (dest IP, dest port); TCP demultiplexes on the full four-tuple, giving each connection its own socket.
- UDP has no handshake, state, or congestion control, and an 8-byte header. Its checksum is the 1s complement of the wrapped sum of 16-bit words.
- The rdt progression: 2.0 adds checksum and ACK/NAK, 2.1 adds sequence numbers for duplicates caused by garbled feedback, 2.2 is NAK-free with duplicate ACKs, and 3.0 adds a timer for loss.
- Stop-and-wait utilization $U = \frac{L/R}{RTT + L/R}$ is tiny on long, fast paths. Pipelining raises it by about the window size.
- GBN uses cumulative ACKs and one timer and resends everything after a loss. SR uses individual ACKs and per-packet timers. SR requires $N \leq 2^{k-1}$ to avoid ambiguity.
- TCP sequence numbers count bytes; the ACK number is the next expected byte, and ACKs are cumulative. TCP is a GBN/SR hybrid with fast retransmit after 3 duplicate ACKs.
- $\text{EstimatedRTT} = 0.875\,\text{EstimatedRTT} + 0.125\,\text{SampleRTT}$, $\text{DevRTT} = 0.75\,\text{DevRTT} + 0.25\,|\text{SampleRTT} - \text{EstimatedRTT}|$, and $\text{TimeoutInterval} = \text{EstimatedRTT} + 4\,\text{DevRTT}$. No samples come from retransmissions, and the timeout doubles after each expiry.
- Flow control uses rwnd (receiver buffer); congestion control uses cwnd (network). Unacknowledged data must stay within $\min(\text{cwnd}, \text{rwnd})$.
- Handshake: SYN (client_isn), SYNACK (server_isn, ack = client_isn+1), ACK (ack = server_isn+1). Teardown is FIN/ACK in each direction followed by TIME_WAIT. SYN cookies defend against SYN floods.
- Congestion costs include queuing delay, retransmissions, wasted duplicates, and wasted upstream work, which can lead to collapse.
- Slow start doubles cwnd per RTT up to ssthresh; congestion avoidance adds 1 MSS per RTT. A timeout resets cwnd to 1 MSS. A triple duplicate ACK in Reno sets cwnd = ssthresh + 3 MSS (Tahoe resets to 1 MSS). The resulting AIMD gives an average throughput of about $0.75\,W/RTT$.
- CUBIC changes only congestion avoidance. ECN signals congestion through router marks echoed via ECE/CWR. Vegas and BBR use delay. AIMD converges to fair shares, but small-RTT flows, UDP, and parallel connections undermine fairness.
- QUIC runs over UDP at the application layer, combines connection and security handshakes, and provides per-stream reliability that avoids TCP's head-of-line blocking, with NewReno-style congestion control.
