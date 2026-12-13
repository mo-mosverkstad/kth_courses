# Chapter 2: Application Layer

## Overview

This chapter covers the top layer of the Internet protocol stack, where network applications live and where developers write their code. It starts with general principles: application architectures (client-server vs. P2P), processes and sockets, addressing, and the transport services that applications can ask for. It then studies several real applications and their protocols in depth: the Web (HTTP), e-mail (SMTP, IMAP), the DNS directory service, P2P file distribution (BitTorrent), and video streaming with DASH and CDNs. It ends with hands-on socket programming over UDP and TCP in Python. The application layer is a natural starting point because the applications are familiar, and the design issues met here (message formats, state, caching, reliability, scalability) recur at every lower layer.

## 2.1 Principles of Network Applications

- A network application is a set of programs running on **end systems** that talk to each other over the network (e.g., browser and Web server).
- Application software runs only on end systems, never on routers or link-layer switches, which operate at the network layer and below. Keeping applications at the edge is what allowed rapid deployment of new applications.

### 2.1.1 Network Application Architectures

The **application architecture** is chosen by the developer and is distinct from the fixed five-layer network architecture.

- **Client-server architecture**
  - An always-on **server** with a fixed, well-known IP address serves requests from many **clients**.
  - Clients do not talk directly to each other.
  - Examples: Web, FTP, Telnet, e-mail.
  - A single host cannot keep up with a popular service, so providers use **data centers** with many servers acting as one virtual server. That costs money for power, maintenance, and bandwidth.
- **Peer-to-peer (P2P) architecture**
  - Little or no reliance on dedicated servers. Intermittently connected user hosts (**peers**) talk directly to each other.
  - Example: BitTorrent.
  - **Self-scalability**: each peer adds workload but also adds service capacity by uploading to others.
  - Cheap (no big server infrastructure), but harder to secure, and performance and reliability suffer from decentralization.

### 2.1.2 Processes Communicating

- What communicates is really a **process** (a running program). Processes on different hosts communicate by exchanging **messages** across the network.
- **Client vs. server process**: in a given communication session, the process that *initiates* contact is the client. The one that *waits* to be contacted is the server. In P2P a process can be a client in one session and a server in another.
- **Socket**: the software interface through which a process sends and receives messages. It is the API between the application layer and the transport layer.
  - Analogy: the process is a house, the socket is its door.
  - The developer controls everything on the application side. On the transport side they can only pick the transport protocol and maybe tune a few parameters (e.g., buffer and segment sizes).
- **Addressing processes** needs two identifiers:
  - The host's **IP address** (32-bit for IPv4).
  - A **port number** that identifies the receiving socket on that host. Well-known examples: HTTP = 80, SMTP = 25 (assigned by IANA).

### 2.1.3 Transport Services Available to Applications

A transport protocol could, in principle, offer services along four dimensions:

| Service | Meaning | Who needs it |
|---|---|---|
| Reliable data transfer | Data arrives complete and error-free | File transfer, e-mail, Web, finance. Loss-tolerant apps (conversational audio/video) can skip it |
| Throughput | Guaranteed rate of at least $r$ bits/s | **Bandwidth-sensitive** apps (e.g., voice at a fixed codec rate). **Elastic** apps (e-mail, Web, file transfer) use whatever is available |
| Timing | Bound on end-to-end delay (e.g., under 100 ms) | Interactive real-time apps: telephony, games, teleconferencing |
| Security | Confidentiality, integrity, end-point authentication | Most modern apps |

Requirements of selected applications:

| Application | Data loss | Throughput | Time-sensitive |
|---|---|---|---|
| File transfer/download | No loss | Elastic | No |
| E-mail | No loss | Elastic | No |
| Web documents | No loss | Elastic (few kbps) | No |
| Internet telephony / video conferencing | Loss-tolerant | Audio: few kbps to 1 Mbps; video: 10 kbps to 5 Mbps | Yes, 100s of ms |
| Streaming stored audio/video | Loss-tolerant | Same as above | Yes, few seconds |
| Interactive games | Loss-tolerant | Few kbps to 10 kbps | Yes, 100s of ms |
| Smartphone messaging | No loss | Elastic | Yes and no |

### 2.1.4 Transport Services Provided by the Internet

The Internet offers two transport protocols, **TCP** and **UDP**.

- **TCP**
  - **Connection-oriented**: a handshake exchanges control info before application data flows. The resulting connection is **full-duplex** and must be torn down afterwards.
  - **Reliable data transfer**: delivers the byte stream with no errors, losses, or duplicates, and in order.
  - **Congestion control**: throttles the sender when the network is congested, aiming at a fair share per connection. This serves the Internet as a whole rather than the individual application.
- **UDP**
  - Lightweight and **connectionless** (no handshake).
  - **Unreliable**: no delivery guarantee, and packets may arrive out of order.
  - No congestion control, so the sender can push data at any rate it likes (actual throughput is still limited by the path).
- **Security via TLS**: neither TCP nor UDP encrypts data. **Transport Layer Security (TLS)** is an *enhancement of TCP implemented in the application layer* (a library with its own socket-like API), not a third transport protocol. It adds encryption, data integrity, and end-point authentication.
- **Not provided**: neither TCP nor UDP gives throughput or timing guarantees. Time-sensitive apps still work because they are designed to cope with their absence.

| Application | Application-layer protocol | Transport |
|---|---|---|
| E-mail | SMTP (RFC 5321) | TCP |
| Remote terminal access | Telnet (RFC 854) | TCP |
| Web | HTTP 1.1 (RFC 7230) | TCP |
| File transfer | FTP (RFC 959) | TCP |
| Streaming multimedia | HTTP (e.g., YouTube), DASH | TCP |
| Internet telephony | SIP, RTP, or proprietary (e.g., Skype) | UDP or TCP |

Telephony apps prefer UDP to avoid TCP's congestion control and overhead. Firewalls often block UDP, so they fall back to TCP.

### 2.1.5 Application-Layer Protocols

An application-layer protocol defines:
- The **types** of messages (e.g., request, response).
- The **syntax**: which fields exist and how they are delimited.
- The **semantics**: what the fields mean.
- The **rules** for when and how processes send and respond to messages.

Protocols may be **open** (published in RFCs, e.g., HTTP) or **proprietary** (e.g., Skype). A protocol is only one part of an application. The Web, for instance, also includes HTML, browsers, and servers.

### 2.1.6 Network Applications Covered

The chapter focuses on five applications: the Web, e-mail, DNS, P2P file distribution, and video streaming with CDNs.

## 2.2 The Web and HTTP

### 2.2.1 Overview of HTTP

- **HTTP (HyperText Transfer Protocol)** is the Web's application-layer protocol (RFC 1945, 7230, 7540). It is implemented by a client program (browser) and a server program (Web server, e.g., Apache).
- A **Web page** consists of **objects**: files such as a base HTML file, images, scripts, and style sheets, each addressable by a **URL**.
- A URL has a **hostname** and a **path name**, e.g., `http://www.example.edu/dept/pic.gif` has host `www.example.edu` and path `/dept/pic.gif`.
- HTTP runs over **TCP**. The client opens a TCP connection, then both sides exchange messages through their sockets. HTTP does not need to handle loss or reordering, because TCP does.
- HTTP is **stateless**: the server keeps no information about past client requests. If asked twice for the same object, it sends it twice.
- Versions: HTTP/1.0 (early 1990s), HTTP/1.1 (most traffic as of 2020), HTTP/2 (2015), HTTP/3 (over QUIC).

### 2.2.2 Non-Persistent and Persistent Connections

- **Non-persistent**: each TCP connection carries exactly one request/response pair and is then closed (HTTP/1.0 style). A page with a base HTML file plus 10 images needs 11 TCP connections. These may be serial or parallel; browsers can open parallel connections to cut response time.
- **Round-trip time (RTT)**: the time for a small packet to go from client to server and back, including propagation, queuing, and processing delays.
- **Response time for one object (non-persistent)**:
  - The TCP three-way handshake costs 1 RTT (the third segment carries the HTTP request).
  - The request/response costs 1 RTT plus the file transmission time.

$$T_{\text{object}} \approx 2\,\text{RTT} + \frac{L}{R}$$

where $L$ is the object size in bits and $R$ is the transmission rate. For a base file plus $M$ referenced objects fetched serially, the total is roughly $2(M+1)\,\text{RTT}$ plus the transmission times.

- Drawbacks of non-persistent connections:
  - Every object needs a new connection, with TCP buffers and variables on both ends, which burdens busy servers.
  - Every object pays 2 RTTs.
- **Persistent (HTTP/1.1 default)**: the server keeps the connection open after responding, so a whole page (or several pages from the same server) can use one connection. The server closes it after an idle timeout.
  - **Pipelining**: requests can be sent back-to-back without waiting for responses. The server answers back-to-back.
  - Rough cost: 1 RTT for connection setup, then about 1 RTT per object without pipelining. With pipelining, all referenced objects can come in about 1 RTT.

| Mode | Approx. RTTs for base + $M$ objects (ignoring transmission) |
|---|---|
| Non-persistent, serial | $2(M+1)$ |
| Persistent, no pipelining | $2 + M$ |
| Persistent, with pipelining | $2 + 1 = 3$ |

### 2.2.3 HTTP Message Format

Messages are human-readable ASCII. Every line ends with CR LF, and an extra blank line (CR LF) ends the headers.

**Request message**: a request line (`method URL version`), then header lines, a blank line, and an optional entity body.

```
GET /courses/index.html HTTP/1.1
Host: www.example.edu
Connection: close
User-agent: Mozilla/5.0
Accept-language: sv
```

- `Host:` names the server. It is needed by proxy caches.
- `Connection: close` asks the server to close the connection after this response (non-persistent).
- `User-agent:` gives the browser type. The server may send different versions of an object to different agents.
- `Accept-language:` is a content-negotiation header (here, prefer Swedish).

Methods:
- **GET**: fetch the object named in the URL. Empty body. Form data can also be carried in the URL, e.g., `/search?term1&term2`.
- **POST**: the body carries form input, and the response depends on it.
- **HEAD**: like GET, but the response has no object (useful for debugging).
- **PUT**: upload an object to a given path on the server.
- **DELETE**: delete an object on the server.

**Response message**: a status line (`version status-code phrase`), then header lines, a blank line, and the entity body (the object).

```
HTTP/1.1 200 OK
Connection: close
Date: Mon, 02 Mar 2020 10:00:00 GMT
Server: Apache/2.4
Last-Modified: Fri, 28 Feb 2020 08:30:00 GMT
Content-Length: 5120
Content-Type: text/html

(object data ...)
```

- `Date:` is when the response was generated, not when the object was modified.
- `Last-Modified:` is when the object was created or last changed. It is key for caching.
- `Content-Length:` is the object size in bytes.
- `Content-Type:` is the media type. This header, not the file extension, defines the type.

Common status codes:

| Code | Meaning |
|---|---|
| 200 OK | Success, object in body |
| 301 Moved Permanently | New URL given in `Location:`. The client re-fetches automatically |
| 304 Not Modified | Reply to a conditional GET. The cached copy is still valid |
| 400 Bad Request | Server could not understand the request |
| 404 Not Found | Object does not exist on the server |
| 505 HTTP Version Not Supported | Server does not support the requested version |

You can try HTTP by hand with `telnet host 80` and typing a request line plus a `Host:` header, followed by two carriage returns.

### 2.2.4 User-Server Interaction: Cookies

Cookies (RFC 6265) let sites keep track of users on top of stateless HTTP. They have four components:

1. A `Set-cookie:` header in the HTTP **response**.
2. A `Cookie:` header in later HTTP **requests**.
3. A **cookie file** on the user's host, managed by the browser (host to ID entries).
4. A **back-end database** at the Web site, indexed by the ID.

How it works:
- On the first visit, the server creates a unique ID and a database entry, then replies with `Set-cookie: 4711`.
- The browser stores the ID. Every later request to that site carries `Cookie: 4711`, even days later.
- This lets the site build a **session layer** on top of stateless HTTP: shopping carts, logins, recommendations, and "one-click" purchases once the ID is linked to account details.
- Cookies are a **privacy concern**: combined with user-provided info, a site can learn a lot about a user and possibly share it with third parties.

### 2.2.5 Web Caching

A **Web cache** (or **proxy server**) answers HTTP requests on behalf of an origin server and stores recently requested objects (RFC 7234).

- The browser is configured to send all requests to the cache.
  - On a **hit**, the cache returns its copy.
  - On a **miss**, the cache requests the object from the origin server, stores a copy, and forwards it to the client.
- The cache is both a **server** (to browsers) and a **client** (to origin servers).
- Caches are usually installed by ISPs or institutions.
- Benefits:
  - Lower response time, especially when the client-cache path is much faster than the client-origin bottleneck.
  - Less traffic on the institution's access link (cheaper than upgrading it).
  - Less Web traffic in the Internet overall.

**Caching example.** Setup:
- An institution with a 100 Mbps LAN and a 15 Mbps access link.
- Average object size 1 Mbit, request rate 15 requests/s.
- "Internet delay" (from the access router to the response) of 2 s.

Traffic intensity on a link is $I = \dfrac{a \cdot L}{R}$, where $a$ is the request rate, $L$ the object size, and $R$ the link rate:

$$I_{\text{LAN}} = \frac{15 \cdot 1\text{ Mb}}{100\text{ Mbps}} = 0.15, \qquad I_{\text{access}} = \frac{15 \cdot 1\text{ Mb}}{15\text{ Mbps}} = 1$$

With $I_{\text{access}} = 1$, queuing delay grows without bound, so response times reach minutes.

- **Option 1: upgrade the access link to 100 Mbps.** $I_{\text{access}}$ drops to 0.15, and response time is about 2 s. This is expensive.
- **Option 2: install a cache with hit rate $h = 0.4$.** Only 60% of requests cross the access link, so $I_{\text{access}} = 0.6$. Delay on the link is then tens of ms, which is negligible. The average response time is

$$T_{\text{avg}} = h \cdot T_{\text{cache}} + (1-h)\cdot T_{\text{origin}} = 0.4(0.01) + 0.6(2.01) \approx 1.2\text{ s}$$

The cache is both faster and cheaper than the upgrade. Real hit rates are typically 0.2 to 0.7.

**CDNs** extend this idea with many geographically distributed caches (shared CDNs such as Akamai, dedicated ones such as Google or Netflix). See 2.6.

**Conditional GET** (RFC 7232) solves the problem of **stale** cached copies.

- A request is a conditional GET if it uses GET and includes an `If-Modified-Since:` header.
- The cache stores the `Last-Modified:` value along with the object. Later it revalidates:

```
GET /img/logo.png HTTP/1.1
Host: www.example.com
If-modified-since: Wed, 9 Sep 2015 09:23:24
```

- If the object is unchanged, the server replies `HTTP/1.1 304 Not Modified` with an **empty body**. That saves bandwidth, and the cache serves its copy.
- If the object has changed, the server replies `200 OK` with the new object.

### 2.2.6 HTTP/2

HTTP/2 (RFC 7540, 2015) keeps the same methods, status codes, URLs, and headers. It changes how data is **formatted and transported**. Its goals:
- Reduce latency by **multiplexing** requests and responses over a single TCP connection.
- Add **request prioritization** and **server push**.
- Compress headers efficiently.

**Head-of-line (HOL) blocking** in HTTP/1.1:
- With one persistent connection, a large object (e.g., a video clip) at the front delays all the small objects queued behind it.
- HTTP/1.1 browsers work around this by opening parallel TCP connections (often up to 6).
- Parallel connections also let a browser "cheat" TCP congestion control. With $n$ connections sharing a bottleneck, each gets about $1/n$, so more connections means a bigger share.

HTTP/2's fixes:
- **Framing**: each message is split into small frames, and frames of different responses are **interleaved** on one TCP connection.
  - Example: a 1000-frame video plus 8 small objects of 2 frames each.
  - With interleaving, all small objects finish after 18 frames.
  - Without it, they finish only after 1016 frames.
  - The framing sub-layer also **binary-encodes** frames, which makes them cheaper to parse, slightly smaller, and less error-prone. Headers go in one frame, and the body goes in one or more frames.
- **Prioritization**: the client gives each request a weight from 1 to 256 (higher means more important) and can declare dependencies on other messages by ID.
- **Server push**: the server can send objects the client will need (found by parsing the base HTML) before the client asks for them, which removes request latency.

**HTTP/3** runs over **QUIC**, a transport protocol implemented in the application layer on top of UDP. QUIC provides stream multiplexing, per-stream flow control, and low-latency connection setup. Many HTTP/2 features move into QUIC, so HTTP/3 is simpler. It was still in draft as of 2020.

| Feature | HTTP/1.1 | HTTP/2 | HTTP/3 |
|---|---|---|---|
| Transport | TCP | TCP | QUIC over UDP |
| Message encoding | ASCII text | Binary frames | Binary frames (via QUIC streams) |
| Multiplexing | No (pipelining, but in-order responses) | Yes, frame interleaving on one TCP connection | Yes, native QUIC streams |
| HOL blocking | Yes; workaround is parallel connections | Removed at HTTP level (TCP-level loss can still block) | Avoided; streams are independent |
| Prioritization | No | Weights 1 to 256 plus dependencies | Yes |
| Server push | No | Yes | Yes |
| Header compression | No | Yes | Yes |
| Typical connections per page | Up to ~6 parallel | 1 | 1 |

## 2.3 Electronic Mail in the Internet

E-mail is **asynchronous** communication. It has three major components:
- **User agents**: Outlook, Apple Mail, Gmail web/app. Used to compose, read, reply to, and forward messages.
- **Mail servers**: each user has a **mailbox** on one. Each server also keeps an **outgoing message queue**.
- **SMTP (Simple Mail Transfer Protocol)**: moves mail between mail servers over TCP.

How delivery works:
- The sender's server queues the message and tries the recipient's server. On failure it retries (e.g., every 30 min). After several days it gives up and notifies the sender.
- Every mail server runs both sides of SMTP: the client side when sending and the server side when receiving.

### 2.3.1 SMTP

- Defined in RFC 5321, from 1982, so it is a legacy protocol. It restricts message bodies (not just headers) to **7-bit ASCII**, so binary attachments must be encoded to ASCII and decoded after transfer. HTTP has no such restriction.
- Sequence of a send:
  1. The user agent sends the message to the sender's mail server, which queues it.
  2. The SMTP client on the sender's server opens a TCP connection to **port 25** on the recipient's server.
  3. After application-level handshaking, the message is transferred.
  4. The recipient's server stores it in the mailbox.
  5. The recipient reads it later via a user agent.
- SMTP normally makes a **direct** connection between sender and recipient servers, with no intermediate mail servers. If the recipient's server is down, the message waits at the sender's server.
- Example dialogue (C = client, S = server):

```
S: 220 mail.recv.org
C: HELO send.net
S: 250 Hello send.net, pleased to meet you
C: MAIL FROM: <anna@send.net>
S: 250 anna@send.net ... Sender ok
C: RCPT TO: <erik@recv.org>
S: 250 erik@recv.org ... Recipient ok
C: DATA
S: 354 Enter mail, end with "." on a line by itself
C: Meeting moved to 14:00.
C: .
S: 250 Message accepted for delivery
C: QUIT
S: 221 mail.recv.org closing connection
```

- Commands: `HELO`, `MAIL FROM`, `RCPT TO`, `DATA`, `QUIT`. Each server reply has a numeric code plus optional text.
- The end of a message is marked by `CRLF.CRLF` (a line containing only a period).
- SMTP uses **persistent connections**: several messages to the same server go over one TCP connection, each starting with a new `MAIL FROM`. `QUIT` comes only after the last one.
- Contrast with HTTP:
  - HTTP is mainly a **pull** protocol, while SMTP is a **push** protocol.
  - Both use ASCII command/response lines and status codes.
  - SMTP requires 7-bit ASCII.

### 2.3.2 Mail Message Formats

The message itself (RFC 5322) has header lines, a blank line (CRLF), and then the ASCII body. `From:` and `To:` are required; `Subject:` and others are optional.

```
From: anna@send.net
To: erik@recv.org
Subject: Lab report
```

These headers are part of the **message**. They are different from the SMTP handshake commands (`MAIL FROM`, `RCPT TO`), even though the words look similar.

### 2.3.3 Mail Access Protocols

- Users do not run their own mail servers, because a server must be always on to receive mail. Instead they access a mailbox on a shared, always-on server.
- **Why two-step sending?** The user agent sends to its own mail server (via SMTP or HTTP), which relays to the recipient's server (via SMTP). The user agent alone has no recourse if the destination is unreachable, but the sender's server can keep retrying.
- **Retrieving mail** is a pull operation, so SMTP (push) cannot be used. The options are:
  - **HTTP**: for Web mail and smartphone apps like Gmail. The mail server then needs both an HTTP and an SMTP interface.
  - **IMAP (Internet Mail Access Protocol)**, RFC 3501: used by clients like Outlook.
  - Both support server-side folders, moving, deleting, and flagging messages.

## 2.4 DNS: The Internet's Directory Service

Hosts have two kinds of identifiers:
- **Hostnames**: mnemonic and variable-length, which humans like.
- **IP addresses**: fixed-length (4 bytes, dotted decimal, e.g., `121.7.106.83`) and hierarchical, which routers need.

DNS bridges the two.

### 2.4.1 Services Provided by DNS

The **Domain Name System (DNS)** is two things:
1. A **distributed database** implemented in a hierarchy of DNS servers (often running BIND).
2. An **application-layer protocol** for querying that database. It runs over **UDP, port 53**.

Other protocols (HTTP, SMTP) use DNS to resolve names. For example, a browser extracts the hostname from the URL, passes it to the local DNS client, gets an IP address back, and then opens TCP to port 80. DNS adds delay, which caching reduces.

Services:
- **Hostname to IP address translation.**
- **Host aliasing**: map an alias (e.g., `www.company.com`) to the **canonical hostname** (e.g., `relay1.west.company.com`).
- **Mail server aliasing**: a simple mail domain (e.g., `company.com`) maps to the real mail server. The MX record lets the Web server and mail server share the same alias.
- **Load distribution**: a replicated service has a *set* of IP addresses for one name. The DNS server returns all of them but **rotates** their order. Clients usually use the first, so load spreads across replicas. CDNs use DNS in more elaborate ways.

DNS is also an example of core network functionality (name translation) implemented at the **application layer**, at the network edge.

### 2.4.2 Overview of How DNS Works

From the application's view, DNS is a black box (e.g., `gethostbyname()`). Queries and replies are carried in UDP datagrams to port 53.

**Why not centralize?** A single server would mean:
- A single point of failure.
- Huge traffic volume.
- Long distance (and delay) for far-away clients.
- Heavy maintenance of a giant, frequently updated database.

It does not scale, so DNS is **distributed and hierarchical**:

- **Root DNS servers**: over 1000 instances worldwide, which are copies of **13** logical root servers run by 12 organizations and coordinated by IANA. They return addresses of TLD servers.
- **Top-level domain (TLD) servers**: one server or cluster per TLD (`com`, `org`, `edu`, `gov`, and country codes like `se`, `uk`, `jp`). For example, Verisign runs `com` and Educause runs `edu`. They return addresses of authoritative servers.
- **Authoritative DNS servers**: hold the official records for an organization's public hosts. They are run by the organization itself (usually a primary and a secondary) or by a provider.
- **Local DNS server** (default name server): not strictly part of the hierarchy, but central. Every ISP provides one, and hosts learn its address via DHCP. It sits close to the host and acts as a **proxy**, forwarding queries into the hierarchy.

Example: `cse.nyu.edu` resolving `gaia.cs.umass.edu`.
1. The host sends a query to its local DNS server.
2. The local server asks a root server, which returns the `edu` TLD servers.
3. The local server asks an `edu` TLD server, which returns the authoritative server `dns.umass.edu`.
4. The local server asks `dns.umass.edu`, which returns the IP address.
5. The answer goes back to the host.

That is 8 messages (4 queries and 4 replies). If there is an extra intermediate level (e.g., a departmental server `dns.cs.umass.edu`), it takes 10 messages.

**Recursive vs. iterative queries**:

| | Recursive query | Iterative query |
|---|---|---|
| Meaning | "Get the answer for me." The queried server takes over the resolution | The queried server replies with the next server to ask (a referral) or the answer |
| Load | Puts burden on the queried server | Burden stays with the querier |
| Typical use | Host to local DNS server | Local DNS server to root, TLD, and authoritative servers |
| DNS flag | Recursion-desired bit set | Recursion-desired bit not used |

In theory any query can be either. In practice the host-to-local query is recursive and the rest are iterative.

**DNS caching**:
- Any server that receives a reply caches the mappings in it and can answer later queries for the same name even if it is not authoritative.
- Entries expire after their TTL (often around two days).
- Local servers also cache TLD server addresses, so **root servers are bypassed** for almost all queries.

### 2.4.3 DNS Records and Messages

A **resource record (RR)** is a four-tuple:

```
(Name, Value, Type, TTL)
```

**TTL** says how long the record may be cached. The meaning of Name and Value depends on Type:

| Type | Name | Value | Example |
|---|---|---|---|
| A | Hostname | IPv4 address | `(relay1.bar.foo.com, 145.37.93.126, A)` |
| NS | Domain | Hostname of an authoritative DNS server for that domain | `(foo.com, dns.foo.com, NS)` |
| CNAME | Alias hostname | Canonical hostname | `(foo.com, relay1.bar.foo.com, CNAME)` |
| MX | Alias (mail domain) | Canonical name of the mail server | `(foo.com, mail.bar.foo.com, MX)` |

- An authoritative server for a hostname holds its **A** record.
- A non-authoritative server (e.g., a TLD server) holds an **NS** record for the enclosing domain plus a **glue A record** giving that name server's IP address. For example:

```
(umass.edu, dns.umass.edu, NS)
(dns.umass.edu, 128.119.40.111, A)
```

- To find a mail server, query **MX**. To find the canonical name of another server under the same alias, query **CNAME**.

**DNS message format**: queries and replies share the same format.

```
+---------------------------+---------------------------+
| Identification (16 bits)  | Flags                     |   12-byte
| # Questions               | # Answer RRs              |   header
| # Authority RRs           | # Additional RRs          |
+---------------------------+---------------------------+
| Questions      (name, type for the query)             |
| Answers        (RRs answering the query)              |
| Authority      (RRs for authoritative servers)        |
| Additional     (extra helpful RRs)                    |
+-------------------------------------------------------+
```

- **Identification**: a 16-bit ID copied into the reply, so the client can match replies to queries.
- **Flags**:
  - query/reply (0/1)
  - authoritative answer
  - recursion desired
  - recursion available
- **Four count fields**: the number of entries in each section that follows.
- **Question section**: the queried name and type (A, MX, ...).
- **Answer section**: RRs for the queried name. There may be several, e.g., for replicated servers.
- **Authority section**: records of other authoritative servers.
- **Additional section**: helpful extras, e.g., the A record of the mail server named in an MX answer.
- Tools: `nslookup` (and `dig`) let you send queries to any DNS server directly.

**Inserting records into DNS**:
- Register the domain (e.g., `networkutopia.com`) with a **registrar** accredited by **ICANN**. The registrar checks uniqueness and charges a fee.
- Give the registrar the names and IP addresses of your primary and secondary authoritative servers. The registrar inserts an NS record and an A record for each into the `com` TLD servers:

```
(networkutopia.com, dns1.networkutopia.com, NS)
(dns1.networkutopia.com, 212.212.212.1, A)
```

- Put the A record for `www.networkutopia.com` and the MX record for the mail server into your own authoritative servers.
- Records used to be configured statically. DNS **UPDATE** (RFC 2136, 3007) now allows dynamic changes.
- Resolution then follows: local DNS server, then the `com` TLD (which returns the NS and A records), then your authoritative server, which returns the Web server's A record.

**Security notes**: DDoS floods against root servers are blunted by filtering and TLD caching, but query floods against TLD servers or DNS providers (e.g., Dyn, 2016) are harder to stop. Man-in-the-middle and cache-poisoning attacks inject bogus replies. **DNSSEC** (RFC 4033) counters these.

## 2.5 Peer-to-Peer File Distribution

The task is to distribute a large file from one server to many peers. In client-server distribution the server sends every copy. In P2P, peers redistribute the parts they already have.

### Scalability of P2P Architectures

Notation:
- $F$: file size (bits)
- $N$: number of peers that want the file
- $u_s$: server upload rate
- $u_i$: upload rate of peer $i$
- $d_i$: download rate of peer $i$
- $d_{\min} = \min\{d_1, \dots, d_N\}$

Assumptions: the Internet core has abundant bandwidth (bottlenecks are only in access links), and all bandwidth is devoted to this file.

**Client-server distribution time** $D_{cs}$:
- The server must upload $NF$ bits, which takes at least $NF/u_s$.
- The slowest peer needs at least $F/d_{\min}$.

$$D_{cs} = \max\left\{ \frac{NF}{u_s},\ \frac{F}{d_{\min}} \right\}$$

For large $N$ this is $NF/u_s$, which grows **linearly in $N$**. A thousand times more peers means a thousand times longer.

**P2P distribution time** $D_{P2P}$:
- The server must send each bit at least once, which takes at least $F/u_s$.
- The slowest peer needs at least $F/d_{\min}$.
- A total of $NF$ bits must be uploaded using the total capacity $u_s + \sum_i u_i$.

$$D_{P2P} = \max\left\{ \frac{F}{u_s},\ \frac{F}{d_{\min}},\ \frac{NF}{u_s + \sum_{i=1}^{N} u_i} \right\}$$

This lower bound is achievable if peers forward bits as soon as they receive them, and it is a good approximation with chunks.

**Interpretation**:
- With equal peer upload rates $u$, $F/u = 1$ hour, $u_s = 10u$, and large $d_{\min}$:
  - $D_{cs}$ grows without bound as $N$ grows.
  - $D_{P2P}$ is always smaller and stays **under 1 hour for any $N$**.
- The reason is that $\frac{NF}{u_s + Nu} < \frac{F}{u}$, since capacity grows with demand. This is **self-scalability**.

### BitTorrent

- **Torrent**: the set of all peers distributing a given file. Peers exchange equal-size **chunks**, typically 256 KB.
- A new peer starts with no chunks and uploads while downloading. After finishing, it may leave (selfishly) or stay and seed (altruistically). Peers can leave and rejoin at any time.
- **Tracker**: an infrastructure node where peers register and send periodic keep-alives.
  - A joining peer (Alice) receives a random subset of peer IP addresses (e.g., 50).
  - Alice opens TCP connections to them. Those that succeed are her **neighboring peers**, and the set changes over time.
- Alice periodically asks neighbors for their chunk lists, then requests the chunks she is missing.
- **Which chunks to request: rarest first.** She requests the chunks with the fewest copies among her neighbors, so rare chunks spread quickly and copy counts even out.
- **Whom to upload to: tit-for-tat.**
  - Alice measures the download rate from each neighbor and uploads to the **top 4** fastest suppliers. These are **unchoked**, and the set is recomputed every **10 s**.
  - Every **30 s** she also picks one random neighbor to **optimistically unchoke**. This lets her find better trading partners and gives newcomers chunks to trade.
  - All other neighbors are **choked** (they get nothing).
  - The effect: peers with compatible upload rates find each other, and free-riding is discouraged. It can be circumvented, but the incentive is a key reason BitTorrent works.
- Other mechanisms not covered: pieces (mini-chunks), pipelining, random first selection, endgame mode, and anti-snubbing.
- **Distributed Hash Table (DHT)**: a database whose records are spread over the peers of a P2P system. It is used, for example, in BitTorrent.

## 2.6 Video Streaming and Content Distribution Networks

Streaming video (Netflix, YouTube, Amazon Prime) made up about 80% of Internet traffic in 2020.

### 2.6.1 Internet Video

- **Streaming stored video**: prerecorded content kept on servers and viewed on demand.
- A video is a sequence of images shown at a constant rate (e.g., 24 or 30 per second). Each image is an array of pixels.
- Video can be **compressed** to almost any bit rate, trading quality against rate.
- Video has a **high bit rate**:
  - Roughly 100 kbps for low quality.
  - Over 4 Mbps for HD.
  - Over 10 Mbps for 4K.
  - For example, 67 minutes at 2 Mbps is about 1 GB.
- The key performance metric is **average end-to-end throughput**. For continuous playout it must be at least the video's bit rate.
- Compression can produce **multiple versions** of a video at different rates (e.g., 300 kbps, 1 Mbps, 3 Mbps).

### 2.6.2 HTTP Streaming and DASH

**Plain HTTP streaming**:
- The video is an ordinary file at a URL. The client sends an HTTP GET over TCP and buffers the bytes.
- Playback starts once the buffer passes a threshold, and frames are then decoded and displayed while later parts keep arriving.
- **Drawback**: every client gets the same encoding, whatever its bandwidth.

**DASH (Dynamic Adaptive Streaming over HTTP)**:
- The video is encoded in several versions (bit rates and quality levels), each at its own URL.
- A **manifest file** lists each version's URL and bit rate. The client fetches the manifest first.
- The client then requests **chunks** of a few seconds each, one HTTP GET per chunk with a URL and a **byte range**.
- It measures received bandwidth and runs a **rate-determination algorithm**. With high bandwidth and a full buffer it picks a high rate; with low bandwidth and a near-empty buffer it picks a low rate.
- DASH adapts across clients (3G vs. fiber) and over time for the same client, which matters for mobile users.

### 2.6.3 Content Distribution Networks

A single massive data center has three problems:
1. Distant clients cross many links and ISPs. Any bottleneck below the video rate causes freezes.
2. Popular videos are sent repeatedly over the same links, wasting bandwidth and money.
3. It is a single point of failure.

A **CDN** runs servers in many locations, stores copies of content, and directs each request to the location that gives the best experience.
- **Private CDNs** are owned by the content provider (e.g., Google for YouTube).
- **Third-party CDNs** serve many providers (e.g., Akamai, Limelight, Level-3).

Server placement philosophies:

| | Enter Deep (e.g., Akamai) | Bring Home (e.g., Limelight) |
|---|---|---|
| Where | Clusters inside access ISPs, in thousands of locations | Large clusters at tens of sites, usually at IXPs |
| Pro | Close to users, so lower delay and higher throughput | Lower maintenance and management overhead |
| Con | Hard to maintain and manage | Possibly higher delay and lower throughput |

- **Content replication**: many CDNs use **pull** caching. On a miss, a cluster fetches the video from a central repository or another cluster, stores it, and streams it at the same time. Rarely requested videos are evicted when storage fills.

**CDN operation via DNS redirection**. Example: content provider NetCinema uses KingCDN.
1. The user visits NetCinema's page and clicks `http://video.netcinema.com/6Y7B23V`.
2. The host sends a DNS query for `video.netcinema.com` to its local DNS server (LDNS).
3. The LDNS asks NetCinema's authoritative server. Seeing "video" in the name, that server returns a hostname in KingCDN's domain (e.g., `a1105.kingcdn.com`) instead of an IP address.
4. The LDNS queries KingCDN's DNS system, which picks a content server and returns its IP address.
5. The LDNS passes the IP address to the host.
6. The client opens TCP to the CDN server and sends an HTTP GET. With DASH, it gets the manifest first and then requests chunks.

**Cluster selection strategies** (usually proprietary):
- **Geographically closest** to the LDNS, using geo-location databases. This often works, but:
  - The closest point by distance may not be closest by network path.
  - Some clients use remote LDNSs, so the LDNS location misleads.
  - It ignores changes in delay and bandwidth over time.
- **Real-time measurements**: clusters periodically probe LDNSs (pings, DNS queries) to measure delay and loss. The drawback is that many LDNSs do not answer probes.

### 2.6.4 Case Studies: Netflix and YouTube

| | Netflix | YouTube (Google) |
|---|---|---|
| Control/web functions | Amazon cloud: registration, billing, catalogue, recommendations, content ingestion and processing into many formats and rates | Google data centers, including processing of uploaded videos into multiple rates |
| CDN | Own private CDN (Open Connect): racks in 200+ IXPs and hundreds of ISPs | Own private CDN: clusters in hundreds of IXP and ISP locations plus data centers |
| Populating CDN | **Push** during off-peak hours (whole library at IXPs, popular titles at smaller sites) | **Pull** caching |
| Server selection | Netflix software tells the client which server to use directly (no DNS redirect) | **DNS redirect**, usually to the lowest-RTT cluster, sometimes farther away for load balancing |
| Streaming | Proprietary DASH, with chunks of about 4 s requested via byte-range GETs | HTTP streaming with a few versions selected **manually** (no adaptive streaming). Byte-range requests limit prefetching |
| Upload | Studio masters ingested into the cloud | Users upload over HTTP |

## 2.7 Socket Programming: Creating Network Applications

- An application consists of a client program and a server program that communicate by reading from and writing to sockets.
- **Open** applications implement a published protocol (e.g., HTTP per its RFC), so independently written clients and servers interoperate. They should use the well-known port.
- **Proprietary** applications use an unpublished protocol, and one team writes both sides. They should *avoid* well-known port numbers.
- The first design decision is whether to use TCP or UDP.
- The running example: the client sends a line of text, the server converts it to uppercase and returns it, and the client prints it.

### 2.7.1 Socket Programming with UDP

- No connection. The sender must attach the **destination address** (server IP plus port) to every packet.
- The OS automatically attaches the **source address** (IP plus port).
- The server learns the client's address from each received packet and uses it as the "return address".
- Socket type: `SOCK_DGRAM`. `AF_INET` means IPv4.
- The client does not bind a port; the OS picks one. The server calls `bind()` to a known port.
- If a hostname is given instead of an IP address, a DNS lookup happens automatically.

### 2.7.2 Socket Programming with TCP

- Connection-oriented. The client must **connect** first, which triggers the three-way handshake inside the transport layer, invisible to the application.
- After that, each side just writes bytes into the connection with no per-packet addressing.
- The server has two kinds of sockets:
  - A **welcoming socket** (`serverSocket`), the common "door" that all clients knock on.
  - A new **connection socket** per client, created by `accept()` and dedicated to that client.
- TCP provides a reliable, in-order **byte stream** (a "pipe") in both directions.
- Socket type: `SOCK_STREAM`. `listen(n)` sets the maximum queue of pending connections.
- Closing the client socket closes the TCP connection. The server closes the connection socket but keeps the welcoming socket open for new clients.

### Python skeletons (key calls only)

```python
from socket import socket, AF_INET, SOCK_DGRAM, SOCK_STREAM

PORT = 12000

# ---------- UDP server ----------
def udp_server():
    s = socket(AF_INET, SOCK_DGRAM)          # UDP socket
    s.bind(("", PORT))                         # claim well-known port
    while True:
        data, client_addr = s.recvfrom(2048)   # data + (ip, port) of sender
        s.sendto(data.upper(), client_addr)    # reply to sender's address

# ---------- UDP client ----------
def udp_client(host, text):
    s = socket(AF_INET, SOCK_DGRAM)            # OS picks client port
    s.sendto(text.encode(), (host, PORT))      # dest address on every packet
    reply, _ = s.recvfrom(2048)
    s.close()
    return reply.decode()

# ---------- TCP server ----------
def tcp_server():
    welcome = socket(AF_INET, SOCK_STREAM)     # welcoming socket
    welcome.bind(("", PORT))
    welcome.listen(1)                          # wait for connection requests
    while True:
        conn, addr = welcome.accept()          # new socket per client
        data = conn.recv(1024)
        conn.send(data.upper())                # no address needed
        conn.close()                           # welcoming socket stays open

# ---------- TCP client ----------
def tcp_client(host, text):
    s = socket(AF_INET, SOCK_STREAM)
    s.connect((host, PORT))                    # three-way handshake here
    s.send(text.encode())
    reply = s.recv(1024)
    s.close()                                  # tears down the connection
    return reply.decode()
```

| Aspect | UDP sockets | TCP sockets |
|---|---|---|
| Socket type | `SOCK_DGRAM` | `SOCK_STREAM` |
| Connection setup | None | `connect()` (client), `listen()` + `accept()` (server) |
| Addressing | Destination on every `sendto()` | Fixed at connect; plain `send()` |
| Receive | `recvfrom()` returns data and sender address | `recv()` on the connection socket |
| Server sockets | One socket for all clients | Welcoming socket plus one connection socket per client |
| Delivery | Independent datagrams, may be lost or reordered | Reliable, ordered byte stream |

## 2.8 Summary

The chapter covered client-server (HTTP, SMTP, DNS) and P2P architectures, video distribution with DASH and CDNs, and the socket API over TCP and UDP. Studying real protocols gives substance to the Chapter 1 definition of a protocol: message formats, message order, and the actions taken on events. Chapter 3 explains *how* TCP and UDP implement the services used here.

## Key Terms

| Term | Definition |
|---|---|
| Client-server architecture | Always-on server with a fixed address serves requests from clients that do not talk to each other |
| P2P architecture | Intermittently connected peers communicate directly with minimal reliance on servers |
| Self-scalability | In P2P, each new peer adds upload capacity as well as demand |
| Client / server process | The initiator of a session / the one waiting to be contacted |
| Socket | API between an application process and the transport layer |
| Port number | Identifies the receiving socket (process) on a host, e.g., 80 for HTTP |
| Elastic application | Uses whatever throughput is available (e-mail, Web, file transfer) |
| Bandwidth-sensitive application | Needs a minimum throughput to work (e.g., fixed-rate voice) |
| TLS | Application-layer enhancement of TCP providing encryption, integrity, and authentication |
| HTTP | Stateless, request/response Web protocol running over TCP |
| RTT | Time for a small packet to travel client to server and back |
| Non-persistent connection | One TCP connection per request/response pair |
| Persistent connection | One TCP connection reused for multiple requests/responses (HTTP/1.1 default) |
| Pipelining | Sending multiple requests without waiting for each response |
| Cookie | ID set by the server and returned by the browser to track user state over stateless HTTP |
| Web cache / proxy server | Intermediary that stores copies of objects and serves requests for origin servers |
| Conditional GET | GET with `If-Modified-Since:`. The server returns 304 if the object is unchanged |
| HOL blocking | A large object at the front of a connection delays small objects behind it |
| HTTP/2 framing | Splitting messages into binary frames and interleaving them on one TCP connection |
| QUIC / HTTP/3 | Application-layer transport over UDP with multiplexed streams. HTTP/3 runs on it |
| SMTP | Push protocol transferring mail between mail servers over TCP port 25 |
| IMAP | Protocol for a user agent to access and manage a mailbox on a mail server |
| DNS | Distributed hierarchical database plus a UDP port 53 query protocol for name resolution |
| Root / TLD / authoritative server | The three levels of the DNS hierarchy |
| Local DNS server | ISP-provided resolver that acts as a proxy into the DNS hierarchy |
| Recursive vs. iterative query | Server resolves on the client's behalf vs. server returns a referral to the next server |
| Resource record (RR) | DNS entry (Name, Value, Type, TTL). Types include A, NS, CNAME, MX |
| Registrar | ICANN-accredited entity that registers domain names and inserts records into TLD servers |
| Torrent / tracker | Set of peers sharing a file / node that tracks the participating peers |
| Rarest first | BitTorrent policy of requesting the least replicated chunks first |
| Tit-for-tat / unchoking | Upload to the top 4 suppliers, plus one optimistically unchoked random peer |
| DASH | Adaptive HTTP streaming where the client picks chunk bit rates using a manifest |
| CDN | Geographically distributed servers holding content copies near users |
| Enter deep / bring home | CDN placement inside access ISPs / at a few large IXP sites |

## Key Takeaways

- The socket is the boundary between the application and the transport layer. A process is addressed by **IP address plus port number**.
- TCP gives connection-oriented, reliable, in-order delivery with congestion control. UDP gives none of these. Neither guarantees throughput, timing, or security (security comes from TLS over TCP).
- HTTP is stateless and runs over TCP. Non-persistent HTTP costs about $2\,\text{RTT} + L/R$ per object. Persistent connections (with pipelining) save the per-object setup RTT.
- Know HTTP request/response structure, the main methods (GET, POST, HEAD, PUT, DELETE), the headers, and the status codes 200, 301, 304, 400, 404, and 505.
- Cookies add state on top of stateless HTTP. Web caches cut response time and access-link load, as the traffic-intensity calculation shows ($I = aL/R$, and $T_{avg} = h\,T_{cache} + (1-h)\,T_{origin}$). Conditional GET with 304 keeps caches fresh.
- HTTP/2 fixes HOL blocking over one TCP connection with binary framing and interleaving, and adds prioritization and server push. HTTP/3 moves this onto QUIC over UDP.
- SMTP is a push protocol between mail servers (port 25, 7-bit ASCII, persistent, `HELO/MAIL FROM/RCPT TO/DATA/QUIT`). Mailbox retrieval uses IMAP or HTTP.
- DNS is a distributed hierarchy (root, TLD, authoritative, plus local) over UDP port 53. Host to local queries are typically recursive, and the rest are iterative. Caching with TTLs means root servers are rarely contacted. Know the RR types A, NS, CNAME, and MX, and the NS plus glue A pair stored in TLD servers.
- Distribution time: $D_{cs} = \max\{NF/u_s,\ F/d_{\min}\}$ grows linearly with $N$. $D_{P2P} = \max\{F/u_s,\ F/d_{\min},\ NF/(u_s+\sum u_i)\}$ stays bounded, so P2P is self-scaling.
- BitTorrent uses rarest-first chunk selection and tit-for-tat trading (top 4 unchoked every 10 s, plus one optimistic unchoke every 30 s).
- Video streaming uses DASH (manifest, chunks, client-side rate adaptation) and CDNs (enter deep vs. bring home, pull vs. push, DNS-based redirection, and cluster selection by geography or measurement).
- Sockets: UDP uses `sendto/recvfrom` with explicit addresses and one server socket. TCP uses `connect` on the client and `listen/accept` on the server, which creates a new connection socket per client alongside the welcoming socket.
