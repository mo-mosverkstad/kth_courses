# Chapter 8: Security in Computer Networks

## Overview

This chapter explains how two parties can communicate securely when an intruder can read, alter, insert, or delete their messages. It first builds a cryptographic toolbox: symmetric and public key encryption, cryptographic hashes, message authentication codes, digital signatures, certificates, and nonce-based authentication. It then shows how these tools become real protocols at each layer: PGP for e-mail, TLS above TCP, IPsec and VPNs at the network layer, and WPA2/WPA3 and 4G/5G AKA for wireless links. Finally it covers operational security, where firewalls and intrusion detection systems protect a whole organization's network. A few ideas recur everywhere (session keys, MACs, nonces, sequence numbers, certificates), so learning them once pays off across the chapter.

## 8.1 What Is Network Security?

The cast: **Alice** (sender), **Bob** (receiver), **Trudy** (intruder). Alice and Bob may be people, routers, clients and servers, or DNS servers.

Desired properties:

- **Confidentiality**: only the sender and intended receiver understand the message. This requires encryption.
- **Message integrity**: the content is not altered in transit, maliciously or by accident.
- **End-point authentication**: each side can confirm who the other is.
- **Operational security**: protecting an organization's network from worms, mapping, DoS, and theft. This uses firewalls and IDSs.

Trudy can **eavesdrop** (sniff and record messages) and **modify, insert, or delete** messages. That enables snooping, impersonation, session hijacking, and denial of service.

## 8.2 Principles of Cryptography

- **Plaintext** $m$ is turned into **ciphertext** by an encryption algorithm. The algorithms are public, and secrecy comes from the **key**.
- $K_A(m)$ is ciphertext under key $K_A$. Bob recovers $K_B(K_A(m)) = m$.
- **Symmetric**: both sides share the same secret key. **Public key**: a public/private key pair.

### 8.2.1 Symmetric Key Cryptography

**Classical ciphers**

- **Caesar cipher**: shift each letter by $k$ positions (with $k = 3$, "bob" becomes "ere"). There are only 25 keys, so it is trivial to break.
- **Monoalphabetic cipher**: an arbitrary one-to-one letter mapping. There are $26! \approx 10^{26}$ keys, but it falls to **frequency analysis** (e is about 13 percent of letters, t about 9 percent, plus common patterns like "the" and "ing") and to guessing likely words.
- **Polyalphabetic cipher**: several monoalphabetic ciphers used in a repeating positional pattern (e.g., Caesar $k=5$ and $k=19$ in the order $C_1, C_2, C_2, C_1, C_2$). The same letter encrypts differently at different positions.

| Attack | Trudy has |
|---|---|
| Ciphertext-only | Only ciphertext; uses statistical analysis |
| Known-plaintext | Some (plaintext, ciphertext) pairs |
| Chosen-plaintext | Ciphertext for plaintext of her choice; breaks simple ciphers outright |

**Block ciphers** (used in PGP, TLS, IPsec)

- The message is split into $k$-bit blocks, and each block is mapped one-to-one to a $k$-bit ciphertext block. A mapping is a permutation of the $2^k$ inputs, so there are $(2^k)!$ possible keys (for $k=3$: $8! = 40{,}320$).
- Book example (3-bit): 000 to 110, 001 to 111, 010 to 101, 011 to 100, 100 to 011, 101 to 010, 110 to 000, 111 to 001.
- Full tables are infeasible for $k = 64$. Real ciphers use **functions that simulate random permutations**: split the block into 8-bit chunks, pass each through a small table, scramble all bits, and repeat for $n$ rounds so every input bit affects most output bits.
- **DES**: 64-bit blocks, 56-bit key. **3DES**: DES three times. **AES**: 128-bit blocks, 128/192/256-bit keys.
- Brute force needs $2^n$ tries for an $n$-bit key. NIST estimate: a machine that cracks DES in 1 s would need about 149 trillion years for 128-bit AES.

**Cipher Block Chaining (CBC)**

Encrypting blocks independently maps identical plaintext blocks (e.g., "HTTP/1.1") to identical ciphertext, which leaks structure. XORing each block with a fresh random $r(i)$ fixes this but doubles bandwidth. CBC needs only one random block:

1. Send a random **Initialization Vector (IV)** $c(0)$ in cleartext.
2. Encrypt $c(i) = K_S(m(i) \oplus c(i-1))$. Decrypt $m(i) = K_S^{-1}(c(i)) \oplus c(i-1)$.

Example (3-bit table, plaintext 010 010 010, IV 001):

- $c(1) = K_S(011) = 100$
- $c(2) = K_S(010 \oplus 100) = K_S(110) = 000$
- $c(3) = K_S(010 \oplus 000) = 101$

Without CBC the ciphertext is 101 101 101. The IV is public but useless without $K_S$, and each protocol needs a way to send it.

### 8.2.2 Public Key Encryption

- Symmetric crypto has a **key distribution problem**. **Diffie-Hellman** (1976) showed parties can communicate securely without a pre-shared secret.
- Bob publishes $K_B^+$ and keeps $K_B^-$. Alice sends $K_B^+(m)$, and Bob computes $K_B^-(K_B^+(m)) = m$. The order can also be reversed: $K_B^+(K_B^-(m)) = m$.
- Anyone can encrypt to Bob, so encryption alone does not identify the sender. That needs signatures.

**RSA key generation**

1. Choose large primes $p, q$ (product on the order of 1,024 bits).
2. Compute $n = pq$ and $z = (p-1)(q-1)$.
3. Choose $e < n$ with no common factors with $z$.
4. Choose $d$ with $ed \bmod z = 1$.
5. Public key $(n, e)$. Private key $(n, d)$.

Encryption and decryption, for $m < n$:

$$c = m^e \bmod n \qquad m = c^d \bmod n$$

**Toy example**: $p=5$, $q=7$ gives $n=35$ and $z=24$. Choose $e=5$ and $d=29$ (since $5 \cdot 29 - 1 = 144 = 6 \cdot 24$). With a = 1 ... z = 26:

| Letter | $m$ | $m^e$ | $c = m^e \bmod 35$ |
|---|---|---|---|
| l | 12 | 248832 | 17 |
| o | 15 | 759375 | 15 |
| v | 22 | 5153632 | 22 |
| e | 5 | 3125 | 10 |

Decryption: $17^{29} \bmod 35 = 12$, which is "l".

**Why RSA works**

- Using $(a \bmod n)^d \bmod n = a^d \bmod n$, decryption gives $(m^e \bmod n)^d \bmod n = m^{ed} \bmod n$.
- Number theory: for $n = pq$ with $z = (p-1)(q-1)$, $x^y \bmod n = x^{(y \bmod z)} \bmod n$. Hence $m^{ed} \bmod n = m^{1} \bmod n = m$.
- Since $m^{de} = m^{ed}$, applying the private key first also works. This is the basis of signatures.
- **Security** rests on factoring $n$ being hard. Knowing $p$ and $q$ reveals $d$. Quantum factoring is a possible future threat.

**Session keys**

RSA is slow. Alice picks a symmetric session key $K_S$, sends $(K_S)^e \bmod n$, and encrypts bulk data with $K_S$ (e.g., AES). Diffie-Hellman can likewise establish a session key, but it cannot encrypt arbitrary messages.

| | Symmetric key | Public key |
|---|---|---|
| Keys | One shared secret | Key pair per entity |
| Examples | DES, 3DES, AES | RSA, Diffie-Hellman |
| Speed | Fast, for bulk data | Slow |
| Key distribution | Needs a prior secure channel | Public key can be published, but must be certified |
| Typical use | Session data | Key exchange, signatures |

## 8.3 Message Integrity and Digital Signatures

Bob must verify that a message came from Alice and was not tampered with. Example: OSPF routers must reject bogus link-state advertisements.

### 8.3.1 Cryptographic Hash Functions

- A hash maps any input to a fixed-size $H(m)$. A **cryptographic** hash must also make it **computationally infeasible to find $x \neq y$ with $H(x) = H(y)$**.
- Simple checksums fail: the book shows "IOU100.99BOB" and "IOU900.19BOB" with the same byte-sum checksum.
- **MD5**: 128-bit hash. **SHA-1**: 160-bit hash, a US federal standard.

### 8.3.2 Message Authentication Code

- Sending $(m, H(m))$ is useless, since Trudy can send $(m', H(m'))$.
- With a shared **authentication key** $s$, Alice sends $(m, H(m + s))$, where $+$ is concatenation. Bob recomputes $H(m + s)$ and compares. $H(m+s)$ is the **MAC**.
- A MAC needs **no encryption**, which suits integrity-only uses like OSPF. **HMAC** is the standard; it hashes data and key twice using MD5 or SHA-1.
- The key must still be distributed, manually or encrypted with each router's public key.

### 8.3.3 Digital Signatures

- A signature must be **verifiable** and **nonforgeable**. A MAC cannot serve, because the verifier knows the key too.
- Bob signs with $K_B^-(m)$. Anyone checks $K_B^+(K_B^-(m)) = m$. Only Bob holds $K_B^-$, and any change to $m$ invalidates the signature.
- For efficiency, **sign the hash**: send $m$ and $K_B^-(H(m))$. The receiver compares $K_B^+(K_B^-(H(m)))$ with its own $H(m)$.

| | MAC | Digital signature |
|---|---|---|
| Computation | $H(m + s)$ with shared secret | $K^-(H(m))$ with private key |
| Encryption needed | No | Yes (public key) |
| Nonrepudiation | No (verifier could forge) | Yes |
| Infrastructure | Shared key | PKI with CAs |
| Used by | OSPF, TLS, IPsec | PGP, certificates |

**Public key certification**

- In the "pizza prank", Trudy signs an order as "Bob" and supplies her own public key. Alice's check succeeds. The lesson: Alice must know the key really is Bob's.
- A **Certification Authority (CA)** verifies an entity's identity and issues a **certificate** binding its public key to its identity, **signed with the CA's private key**. Trust in the key is only as good as trust in the CA.
- The receiver verifies the certificate with the CA's public key and extracts the subject's key.
- Standard: ITU **X.509** (also RFC 1422). Main fields: version, serial number, signature algorithm, issuer name, validity period, subject name, and subject public key.

## 8.4 End-Point Authentication

The goal is to prove identity to a **live** peer using only exchanged messages, before running another protocol. The book refines an authentication protocol "ap" step by step:

| Protocol | Idea | Flaw |
|---|---|---|
| ap1.0 | "I am Alice" | Anyone can say it |
| ap2.0 | Plus a check of Alice's known source IP | **IP spoofing** (ingress filtering is not universal) |
| ap3.0 | Plus a cleartext password | Sniffing (e.g., Telnet) |
| ap3.1 | Password encrypted with shared $K_{A-B}$ | **Playback attack**: record and replay |
| ap4.0 | Bob sends **nonce** $R$; Alice returns $K_{A-B}(R)$ | Secure: proves key knowledge and liveness |

- A **nonce** is a number used once in a lifetime. It is analogous to TCP's fresh initial sequence number, which detects old duplicate SYNs.
- In ap4.0, Bob checks that the decrypted reply equals $R$. A public key version ($K_A^-(R)$) is possible but needs a trustworthy $K_A^+$.

## 8.5 Securing E-Mail

Security can be added at the application, transport, network, or link layer. Each layer protects everything above it on that path. Multiple layers are used because network-layer "blanket" security cannot do **user-level** authentication, and application-level security is easier to deploy (PGP needs only client code).

### 8.5.1 Secure E-Mail

The goals are confidentiality, sender authentication, message integrity, and receiver authentication. The design is built in steps:

1. **Confidentiality**: Alice picks a random session key $K_S$ and sends $K_S(m)$ together with $K_B^+(K_S)$. Bob uses $K_B^-$ to get $K_S$, then decrypts $m$.
2. **Authentication and integrity**: Alice sends $m$ and $K_A^-(H(m))$. Bob checks the signature with $K_A^+$.
3. **All three**: build the step-2 package, then encrypt it as in step 1. Each side uses public key crypto twice.

The remaining issue is obtaining **authentic public keys** (Trudy could substitute hers). CA certification solves it.

### 8.5.2 PGP

- Pretty Good Privacy (Zimmermann, 1991) follows design 3.
- Algorithms: MD5/SHA for hashing; CAST, 3DES, or IDEA for symmetric encryption; RSA for public key operations.
- The private key is password-protected. Users can sign, encrypt, or both.
- Certification uses a **web of trust**: users certify keys they believe in and name others they trust to vouch, sometimes at key-signing parties.

## 8.6 Securing TCP Connections: TLS

- **TLS** (RFC 4346, successor to SSL v3) adds confidentiality, integrity, server authentication, and optional client authentication to TCP. It is used for HTTPS and e-commerce.
- Without it, Trudy could steal card numbers, modify orders, or impersonate the shop.
- TLS runs in the application layer, but developers see it as a secure TCP socket usable by any TCP application.

### 8.6.1 The Big Picture ("almost-TLS")

**Handshake** (client Bob, server Alice with a certificate):

1. Set up TCP (SYN, SYNACK, ACK).
2. Bob sends hello. Alice returns her certificate, and Bob verifies her public key through the CA.
3. Bob creates a **Master Secret (MS)** and sends $EMS = K_A^+(MS)$. Alice decrypts it with $K_A^-$.

**Key derivation**: it is safer to use different keys per direction and purpose, so four keys come from the MS:

- $E_B$ and $M_B$: encryption and HMAC keys for Bob to Alice.
- $E_A$ and $M_A$: encryption and HMAC keys for Alice to Bob.

**Data transfer**

- TCP is a byte stream, so TLS splits data into **records**. Each record gets an HMAC (using $M_B$), and the record plus HMAC is encrypted with $E_B$.
- A woman-in-the-middle could still reorder, delete, or replay segments, because TCP sequence numbers are unprotected.
- Fix: a per-direction **TLS sequence number**, starting at 0. It is not sent, but it is included in the HMAC: $\text{HMAC} = H(\text{data}, M_B, \text{seq})$.

**Record format**: Type | Version | Length (cleartext) | Data | HMAC (encrypted).

- **Type**: handshake, application data, or closure.
- **Length**: lets the receiver extract records from the byte stream.

### 8.6.2 A More Complete Picture

**TLS handshake (as described in the book)**

1. The client sends its supported algorithms and a **client nonce**.
2. The server chooses symmetric (e.g., AES), public key (e.g., RSA), and HMAC (MD5/SHA-1) algorithms. It returns its choices, its **certificate**, and a **server nonce**.
3. The client verifies the certificate, creates a **Pre-Master Secret (PMS)**, and sends it encrypted with the server's public key.
4. Both sides compute the **MS from the PMS and both nonces**. The MS is sliced into two encryption keys, two HMAC keys, and (for CBC ciphers) two IVs.
5. The client sends an HMAC of all handshake messages.
6. The server sends an HMAC of all handshake messages.

Each defense and what it stops:

- **Steps 5 and 6**: the algorithm list is cleartext, so Trudy could strip the strong options (a downgrade). Comparing handshake HMACs detects this.
- **Nonces**: stop a **connection replay attack**, where Trudy replays a whole recorded session. Fresh server nonces give new keys, so replayed records fail integrity checks.
- **Sequence numbers**: stop replay or reordering of individual records within a session.

**TLS 1.3 (not covered in the chapter text)**

The book describes the classic RSA key-transport handshake. For reference, TLS 1.3 completes in one round trip:

- The ClientHello carries a Diffie-Hellman key share.
- The server's reply after the ServerHello (certificate, signature, Finished) is already encrypted.
- RSA key transport is removed, and ephemeral Diffie-Hellman provides forward secrecy.

**Connection closure**

- A forged TCP FIN would allow a **truncation attack** (ending the session early without the receiver noticing).
- Fix: a closure record type. The type is sent in cleartext but covered by the HMAC. A FIN arriving before an authenticated closure record signals an attack.

## 8.7 Network-Layer Security: IPsec and Virtual Private Networks

**IPsec** secures datagrams between hosts and/or routers. It encrypts all payloads (TCP, UDP, ICMP, and so on), giving "blanket coverage". It provides confidentiality, source authentication, integrity, and replay prevention.

### 8.7.1 IPsec and Virtual Private Networks (VPNs)

- A physically separate **private network** is costly. A **VPN** sends inter-office traffic over the public Internet but encrypts it first.
- Inside each office, plain IPv4 is used. Gateway routers (or travelling users' laptops) convert to IPsec when traffic crosses the Internet.
- The IPsec datagram has a normal IPv4 header, so Internet routers forward it as usual.

### 8.7.2 The AH and ESP Protocols

| | AH | ESP |
|---|---|---|
| Source authentication and integrity | Yes | Yes |
| Confidentiality | No | Yes |
| Usage | Rare | Dominant (VPNs need confidentiality) |

The book focuses on ESP.

### 8.7.3 Security Associations

- A **Security Association (SA)** is a **one-way** network-layer logical connection, so two-way traffic needs two SAs.
- VPN example: headquarters with one branch and $n$ salespersons, with bidirectional traffic from HQ to each, needs $2 + 2n$ SAs.
- Per-SA state:
  - 32-bit **SPI** (Security Parameter Index).
  - Origin and destination interfaces.
  - Encryption type (e.g., 3DES-CBC) and key.
  - Integrity type (e.g., HMAC-MD5) and key.
- All SAs live in the kernel's **Security Association Database (SAD)**.

### 8.7.4 The IPsec Datagram

There are two packet forms:

- **Tunnel mode**: encapsulates the whole original datagram. It suits VPNs, is most deployed, and is what the book covers.
- **Transport mode**: protects only the payload and keeps the original IP header (general background; the book does not detail it).

Tunnel-mode ESP at router R1:

1. Append an **ESP trailer** (padding, pad length, next header) to the original datagram, including its header.
2. Encrypt the result with the SA's algorithm and key.
3. Prepend the cleartext **ESP header** (SPI, sequence number). The result is the "enchilada".
4. Compute a **MAC over the enchilada** and append it.
5. Prepend a **new IP header** with the tunnel endpoints as source and destination, and **protocol = 50**.

Layout: new IP header | ESP header | [original IP header | payload | ESP trailer] (encrypted) | ESP MAC.

Field roles:

- **Padding**: fills the data out to whole cipher blocks.
- **Next header**: the payload type.
- **SPI**: selects the SA at the receiver.
- **Sequence number**: defeats replay.

At R2:

1. Look up the SA by SPI.
2. Verify the MAC.
3. Check the sequence number.
4. Decrypt.
5. Strip the padding.
6. Forward the inner datagram.

The **Security Policy Database (SPD)** decides *whether* a datagram gets IPsec processing and *which* SA to use, based on source, destination, and protocol. The SPD says "what", the SAD says "how".

Against Trudy without the keys:

- She sees only the tunnel endpoints. The inner addresses, protocol, and data are hidden, which is more than TLS hides.
- Tampering and forged datagrams fail the MAC check.
- Replays fail the sequence number check.

### 8.7.5 IKE: Key Management in IPsec

Manual keying does not scale, so the **Internet Key Exchange (IKE)** protocol (RFC 5996) creates SAs. Like TLS, it uses certificates, negotiates algorithms, and exchanges key material, but it runs in **two phases**:

- **Phase 1**, two message-pair exchanges:
  - First exchange: **Diffie-Hellman** builds a bidirectional **IKE SA** (encrypted and authenticated) and a master secret. No signatures yet.
  - Second exchange: each side signs to reveal its identity, inside the IKE SA so sniffers cannot see it. The IPsec algorithms are negotiated.
- **Phase 2**: create one IPsec SA per direction with session keys. This needs no public key operations, so many SAs can be made cheaply.

## 8.8 Securing Wireless LANs and 4G/5G Cellular Networks

Anyone in radio range can sniff. Both WiFi and cellular use nonces, cryptographic hashing, derived symmetric session keys, and AES.

### 8.8.1 Authentication and Key Agreement in 802.11 Wireless LANs

The goals are **mutual authentication** (network and device authenticate each other) and **encryption** of frames between the device and the AP. The parties are the mobile device (M), the **AP** (a pass-through), and an **authentication server (AS)** serving many APs.

Phases:

1. **Discovery** of security capabilities.
2. **Mutual authentication and key derivation** between M and the AS, using a pre-shared secret, nonces, and hashing.
3. **Key distribution** from the AS to the AP.
4. **Encrypted communication** via the AP, usually AES.

Evolution:

- **WEP**: badly flawed.
- **WPA1** (2003): added integrity checks.
- **WPA2**: mandates AES. It corresponds to IEEE **802.11i**; that name is background, not from the text.
- **WPA3** (2018): fixes a nonce-reuse attack on the handshake and adds longer keys.

**WPA2 four-way handshake** (simplified). M and the AS share $K_{AS\text{-}M}$.

a. The AS sends $Nonce_{AS}$.

b. M picks $Nonce_M$ and derives $K_{M\text{-}AP}$ from $K_{AS\text{-}M}$, both nonces, and the MAC addresses. It sends $Nonce_M$ and $HMAC(f(K_{AS\text{-}M}, Nonce_{AS}))$. The HMAC over the fresh nonce shows the AS that M is **live** and **knows the secret**. The AS then derives the same $K_{M\text{-}AP}$ and gives it to the AP.

c, d. Derive a group key.

**Messaging protocols**

- **EAP** (RFC 3748) carries end-to-end request/response messages between M and the AS (e.g., EAP-TLS).
- On the wireless hop, EAP travels over **EAPoL**.
- From the AP to the AS, it travels over **RADIUS** on UDP/IP. DIAMETER may replace RADIUS.

### 8.8.2 Authentication and Key Agreement in 4G/5G Cellular Networks

- The goals are the same as WiFi. Rogue base stations make network authentication important, and roaming requires the visited and home networks to cooperate.
- Entities: mobile device (M), base station (BS), **MME** (visited network), and **HSS** (home network).
- M and the HSS share $K_{HSS\text{-}M}$, stored in the **SIM**.

**4G AKA**

a. M sends an attach message with its **IMSI**. The MME forwards the IMSI and visited-network info to the HSS.

b. Using $K_{HSS\text{-}M}$, the HSS computes an **auth_token** (proving it knows the key) and an **expected response** $xres_{HSS}$. The MME stores $xres_{HSS}$, forwards the token, and never learns the key.

c. M verifies auth_token, which authenticates the network. It then computes $res_M$ and sends it to the MME.

d. The MME checks $res_M = xres_{HSS}$, which authenticates M, and sends keys to the BS.

e. M and the BS derive separate AES keys for the **data plane and control plane**.

**5G changes**

- The **home network** makes the authentication decision.
- New **AKA'** runs over EAP, and an IoT protocol needs no pre-shared key.
- The IMSI is encrypted with public key crypto, so it is never sent in cleartext.

## 8.9 Operational Security: Firewalls and Intrusion Detection Systems

Traffic crossing an organization's boundary is checked, logged, dropped, or forwarded by firewalls, IDSs, and IPSs.

### 8.9.1 Firewalls

A **firewall** isolates the internal network from the Internet, passing some packets and blocking others. Its goals:

1. All traffic passes through it.
2. Only traffic authorized by policy passes.
3. It is itself immune to penetration.

Implementations include vendor appliances, Linux iptables, and router ACLs (also via SDN).

**Traditional (stateless) packet filters**

Each datagram is examined in isolation at the gateway router, based on:

- IP source and destination addresses
- protocol (TCP, UDP, ICMP, OSPF)
- TCP/UDP ports
- TCP flags (SYN, ACK)
- ICMP type
- direction and interface

Example policies (network 130.207/16, Web server 130.207.244.203):

| Policy | Filter setting |
|---|---|
| No outside Web access | Drop outgoing packets to any IP, port 80 |
| Only inbound TCP to the public Web server | Drop incoming TCP SYN except to 130.207.244.203, port 80 |
| Stop Web radio from using bandwidth | Drop incoming UDP except DNS |
| Prevent smurf DoS | Drop ICMP pings to broadcast addresses |
| Prevent traceroute mapping | Drop outgoing ICMP TTL-expired messages |

- **ACK-bit trick**: a connection's first segment has ACK = 0. Dropping inbound segments with ACK = 0 blocks connections opened from outside but allows those opened from inside.
- Address-based rules do not stop spoofed source addresses.
- Rules are **access control lists** per interface, checked **top to bottom**. Example for 222.22/16:

| Action | Source address | Dest address | Protocol | Source port | Dest port | Flag bit |
|---|---|---|---|---|---|---|
| allow | 222.22/16 | outside of 222.22/16 | TCP | > 1023 | 80 | any |
| allow | outside of 222.22/16 | 222.22/16 | TCP | 80 | > 1023 | ACK |
| allow | 222.22/16 | outside of 222.22/16 | UDP | > 1023 | 53 | - |
| allow | outside of 222.22/16 | 222.22/16 | UDP | 53 | > 1023 | - |
| deny | all | all | all | all | all | all |

This permits only internally initiated Web traffic and DNS.

**Stateful packet filters**

- The ACL above still admits any outside packet with source port 80 and ACK = 1. Attackers can use these for malformed-packet attacks, DoS, or mapping.
- A stateful filter keeps a **connection table**:
  - It adds connections when it sees the SYN, SYNACK, ACK handshake.
  - It removes them on FIN or after about 60 s idle.
- Rules marked "**check connection**" admit a packet only if it matches a table entry. So a forged ACK packet from 150.23.23.155 is dropped, while replies to internal Web requests pass.

**Application gateways**

- These filter on application data and **user identity**, which headers do not carry.
- An application gateway is an application-specific relay server.
- Telnet example:
  - The router blocks all Telnet except from the gateway's address.
  - Users authenticate to the gateway, which checks their permissions, opens the outside connection, and relays data both ways.
- Mail servers and Web caches are also application gateways.
- Drawbacks: one gateway per application, a performance cost, and clients must be configured to use it.

| Type | Inspects | State | Pros | Cons |
|---|---|---|---|---|
| Stateless filter | Headers per packet | None | Simple, fast | Forged ACKs pass; no user identity |
| Stateful filter | Headers plus connection table | Per TCP connection | Drops packets outside real connections | Still header-only |
| Application gateway | Application data, user identity | Per session | User authentication, fine-grained policy | Per-application, slow, client setup |

### 8.9.2 Intrusion Detection Systems

- Detecting many attacks requires **deep packet inspection** of payloads.
- An **IDS** raises alerts on suspicious traffic. An **IPS** drops it.
- They detect mapping (nmap), port scans, TCP stack scans, DoS floods, worms, viruses, and OS and application exploits.
- Deployment:
  - Multiple **sensors** report to a central processor.
  - The internal network sits behind a filter plus an application gateway. The **DMZ** holds public servers (Web, FTP, DNS) behind only the filter.
  - Distributing sensors spreads the heavy signature-matching load.

| | Signature-based | Anomaly-based |
|---|---|---|
| Method | Match packets or sequences against a database of known attack signatures | Learn normal traffic profile; flag statistically unusual traffic |
| New attacks | Blind to them | Can detect them |
| Problems | False alarms; overload | Hard to define "normal" |
| Deployment | Most common | Usually add-on features |

**Snort**: open source, signature-based, using libpcap. Example rule:

```
alert icmp $EXTERNAL_NET any -> $HOME_NET any (msg:"ICMP PING NMAP"; dsize: 0; itype: 8;)
```

This flags incoming empty ICMP echo requests, which are typical of nmap ping sweeps. A large community publishes new signatures within hours of new attacks.

## 8.10 Summary

- Symmetric crypto (DES, AES with CBC) and public key crypto (RSA) are combined through session keys.
- MACs and digital signatures both use hashes to give source and integrity checks. MACs need a shared key; signatures need a PKI and are the basis of certificates. Nonces defeat replay.
- PGP uses signatures; TLS and IPsec use MACs. Symmetric crypto is at the core of all of them and of wireless security.
- Beyond secure channels, firewalls and IDSs protect network infrastructure.

## Key Terms

| Term | Definition |
|---|---|
| Confidentiality | Only sender and intended receiver understand the message |
| Message integrity | Message is unaltered and from the claimed source |
| End-point authentication | Proving the identity of a live communicating peer |
| Symmetric key cryptography | Both parties share one secret key |
| Public key cryptography | Public key for anyone, private key for the owner only |
| Block cipher | Maps $k$-bit plaintext blocks to $k$-bit ciphertext blocks (DES, AES) |
| CBC | Each block is XORed with the previous ciphertext block before encryption |
| Initialization Vector (IV) | Random cleartext first block $c(0)$ that starts CBC |
| RSA | Public key algorithm based on modular exponentiation; secure while factoring is hard |
| Diffie-Hellman | Algorithm for agreeing on a shared secret over an insecure channel |
| Session key | Temporary symmetric key for bulk data, exchanged using public key crypto |
| Cryptographic hash function | Hash where finding a collision is computationally infeasible (MD5, SHA-1) |
| MAC / HMAC | $H(m + s)$ with shared secret $s$ / the standard double-hash MAC |
| Digital signature | $K^-(H(m))$; verifiable, nonforgeable, gives nonrepudiation |
| Certification Authority (CA) | Trusted entity that signs (X.509) certificates binding identities to public keys |
| Nonce | Number used once, proving liveness |
| Playback (replay) attack | Re-sending recorded messages to impersonate someone |
| IP spoofing | Forging a datagram's source IP address |
| PGP | Secure e-mail combining session keys, RSA, hashing, signatures, web of trust |
| TLS | Security layer over TCP: confidentiality, integrity, authentication |
| Master Secret / Pre-Master Secret | TLS shared secrets from which session keys and IVs are derived |
| Truncation attack | Ending a session early with a forged TCP FIN |
| IPsec (AH / ESP) | Network-layer security; AH authenticates, ESP also encrypts |
| Tunnel mode | IPsec mode encapsulating the whole original datagram |
| Security Association (SA) | One-way IPsec logical connection with its keys and algorithms |
| SAD / SPD / SPI | SA database ("how") / policy database ("what") / SA index in the ESP header |
| IKE | Two-phase protocol that creates IPsec SAs automatically |
| VPN | Private network built from encrypted tunnels over the public Internet |
| WPA2 four-way handshake | Nonce-based handshake for mutual authentication and session key derivation |
| EAP | End-to-end authentication protocol between device and authentication server |
| AKA | 4G/5G Authentication and Key Agreement using the SIM's shared key |
| Stateful packet filter | Firewall that tracks TCP connections |
| Application gateway | Application-specific relay that filters on application data and users |
| IDS / IPS | Alerts on / blocks suspicious traffic via deep packet inspection |
| DMZ | Lower-security zone for publicly reachable servers |

## Key Takeaways

- The four properties are confidentiality, integrity, end-point authentication, and operational security. Trudy can eavesdrop and modify, insert, or delete messages.
- RSA by hand: $n = pq$, $z = (p-1)(q-1)$, $\gcd(e,z)=1$, $ed \bmod z = 1$, $c = m^e \bmod n$, $m = c^d \bmod n$. It works because $m^{ed} \bmod n = m^{(ed \bmod z)} \bmod n = m$.
- Public key crypto is slow, so it is used to exchange **session keys** (PGP, TLS, IKE) and to sign, while symmetric ciphers encrypt the data.
- CBC, $c(i) = K_S(m(i) \oplus c(i-1))$, hides repeated blocks at the cost of one IV.
- A hash alone gives no security. A MAC needs a shared secret. A signature uses a private key and gives nonrepudiation. Certificates stop public key substitution.
- ap1.0 to ap3.1 fail through spoofing, sniffing, and replay. ap4.0's nonce proves liveness.
- TLS: negotiate algorithms, verify the certificate, send an encrypted PMS, and derive four keys (plus IVs) from the PMS and both nonces. HMACs cover hidden sequence numbers. The handshake HMAC stops downgrade, nonces stop connection replay, and a closure record stops truncation.
- IPsec ESP tunnel mode encrypts the whole original datagram. SPI and sequence number travel in the clear, the MAC covers the enchilada, and the outer protocol field is 50. SAs are one-way ($2+2n$ in the VPN example). IKE builds them in two phases.
- WPA2 and 4G AKA both use a pre-shared secret, nonces, and HMAC-style checks for mutual authentication and AES key derivation. The 4G MME compares $res_M$ with $xres_{HSS}$ without learning the key.
- Stateless filters use ordered header-based ACLs; stateful filters add a connection table; application gateways add user-level control. Signature IDSs miss new attacks, while anomaly IDSs struggle to define normal.
