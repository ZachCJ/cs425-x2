# X2 CS425
    
    Author: Zachary Johnston
    Due: December 17th 2026

## Task 3 - Predict

1. For TLS 1.3, how many round trips the handshake takes, so how the handshake time should compare with the connect time to Japan.

    TLS 1.3 handshake should ideally take 1 round trip since it is the session layer. The handshake time when compared to the connect time to Japan should scale linearly. The reason why is any errors or delays the connection time to Japan would experience it is likely that the handshake will encounter the same or similar errors since the handshake is on top of the connection in layers.

2. How many different autonomous systems your packets cross from Onyx to Japan.

    1 for BSU, 1 for Boise, 2-3 to get to Washington coast, 1 for the AS manaaging undersea cable. Which totals to 6 ASes to get from Onyx to Japan.

3. Which of the five badssl.com hosts in Task 4 tlscheck will fail, and which of its four checks each one will fail.

    expired.badssl.com will fail with the check on the dates failing.

    wrong.host.badssl.com will fail with the check om the name of the host failing.

    self-signed.badssl.com and untrusted-root.badssl.com will fail with the check on it's root's trustworthiness failing. 

    revoked.badssl.com will not fail because there isn't a check on whether a certificate is revoked or not. Since certificates are static the other parameters will check out unless if the revoked certificate happens to be out of date because it can't be renewed. 
    

4. Your laptop's link has a rate: the transmit rate on Wi-Fi, or the link speed on a cable. Whether the 13 MB download from Utah to your laptop will run faster or slower than that rate, and by roughly how much.

    The 13 MB download will run slower than the link rate because even if the Wi-Fi or cable is the bottleneck, at most it will be the same transmission rate. There is overhead however from things like checksums and header proccessing which at most makes it 1% to 2% slower on an okay system. 

5. Whether www.boisestate.edu hands the same certificate chain to all three vantage points.

    I don't think www.boisestate.edu will hand all of the certificates to onyx because onyx is local to the BSU netowrk so a certificate or two may be dropped from the chain. Also if I'm using the BSU VPN on my machine I could see the certificate chain changing by either adding or removing a certificate. 

## Task 5 - Analyze

> Note: I went back an forth redacting data from measure.sh getting the laptop interface, the questions require some of it which is why it's in. The laptop measurement is later because of that.

> I've noticed differences between the 9th edition that was given by IA and the 7th edition that you mentioned you had so the sections may no be completely accurate to the 7th.

### Looking back - Chapters 1 through 4

1. **Encapsulation.** Take one full-sized segment of the `Packages.gz` download from Utah as it arrives at your laptop. Draw the stack of headers around the file's bytes, from the link layer frame on the outside down to the TLS record on the inside, with the size of each header and trailer. Assume an MSS of 1,460 bytes and 12 bytes of TCP options. Draw it for the link your laptop used, then for the other one (an 802.11 frame if you were on a cable, an Ethernet frame if you were on Wi-Fi). What fraction of the bytes on the link is the file itself in each case? (sections 1.5, 3.5, 6.3, 7.3 and 8.6)

Link Layer:
(Section 6.4 Figure 6.20)

| Preamble  | Dest. Address     | Source Address    | Type          | Data               | CRC       |
| :------:  | :-----------:     | :------------:    | :--:          | :--:               | :-:       |
| Preset    | 9c:29:76:03:0f:de | 6c:cd:d6:6d:d1:d1 | Native 802.11 | Network Layer      | Unknown   |
| 0-8 Bytes | 8-14              | 14-20             | 20-22         | 22-1534            | 1534-1538 |
Fraction: 0.949


> I am ordering it by bytes and the Network Datagram does have half byte headers so it has .5 values. 

Since we are using a MSS I can assume that there is a TCP header (Section 3.5) so the header is 40 bytes + 12 bytes of options (Section 4.3)

Network Layer: 
(Section 4.3 IPv4 Datagram)
| Version | Header Length | Type of Service | Datagram Length | Identifier | Flags    | Fragmenation | TTL   | Upper Layer Protocol | Header Checksum | Source IP Address | Dest. IP Address | Options | Data + TCP Header    |
| :-----: | :-----------: | :-------------: | :-------------: | :--------: | :---:    | :----------: | :-:   | :------------------: | :-------------: | :---------------: | :--------------: | :-----: | :--:                 |
| 22-22.5 | 22.5-23       | 23-24           | 24-26           | 26-28      | 28-28.38 | 28.38-30     | 30-31 | 31-32                | 32-34           | 34-38             | 38-42            | 42-54   | 54-1534              |
Fraction: 0.966

Transport Layer: 
(Section 3.5)
| Source Port | Dest. Port | Sequence Number | Ack Number | Header Length | Unused to FIN | Recieve Window | Internet Checksum | Urgent Data Pointer | Data    |
| :---------: | :--------: | :-------------: | :--------: | :-----------: | :-----------: | :------------: | :---------------: | :-----------------: | :--:    |
| 54-56       | 56-58      | 58-62           | 62-66      | 66-66.5       | 66.5-68       | 68-70          | 70-72             | 72-74               | 74-1534 |
Fraction: 0.986

On top of Transport is then the TLS Record

> Note: I am not putting the individual bits from Unused to ack because that would make the table uncessary large since they are each a few bits.





2. **Counting round trips.** Take curl's times for the `Packages.gz` download from Utah and from Japan, from your laptop. They are running totals from the start, so subtract to get each step: the DNS lookup, the TCP handshake, the TLS handshake, and the wait from the end of the handshake to the first byte. Using your minimum connect time from `tlscheck` as the RTT, how many round trips is each step? Compare the total with the plain HTTP count from section 2.2 (or your X1 question 9). Then compare curl's TLS handshake time to Japan with `tlscheck`'s. If they differ by about a round trip, question 11 has the reason. (sections 2.2, 3.5 and 8.6)

Laptop:

Japan:  
minimum connect: T1: 219.094 ms / T2: 209.889 ms

| From     | DNS lookup | TCP Handshake | TLS Handshake | End of Handshake to First Byte |
| :--:     | :--:       | :--:          | :--:          | :--:                           |
| Times    | T1: 56.018 ms / T2: 40.680 ms | T1: 163.076 ms / T2: 169.209 ms | T1: 333.294 ms / T2: 342.845 ms | T1: 2839.414 ms / T2: 1658.785 ms |
| RTT      | T1: 0.35 / T2: 0.25 | T1: 1.02 / T2: 1.06 | T1: 2.09 / T2: 2.15 | T1: 17.78 / T2: 10.39 |

Utah:  
minimum connect: T1: 108.301 ms / T2: 87.289 ms

| From     | DNS lookup | TCP Handshake | TLS Handshake | End of Handshake to First Byte |
| :--:     | :--:       | :--:          | :--:          | :--:                           |
| Times    | T1: 66.940 ms / T2: 48.288 ms | T1: 41.361 ms / T2: 39.001 ms | T1: 49.100 ms / T2: 45.123 ms | T1: 45.054 ms / T2: 42.817 ms |
| RTT      | T1: 1.69 / T2: 1.22 | T1: 1.04 / T2: 0.98 | T1: 1.24 / T2: 1.14 | T1: 1.14 / T2: 1.08 |

Comparing with section 2.2

TLS Check: 
Japan:  
minimum connect: 159.726 ms

| From     | DNS lookup | TCP Handshake | TLS Handshake | End of Handshake to First Byte |
| :--:     | :--:       | :--:          | :--:          | :--:                           |
| Times    | min 37.258 ms / med 42.672 ms | min 159.726 ms / med 164.150 ms | min 324.963 ms / med 354.158 ms | N/A (closes after handshake) |
| RTT      | min 0.23 / med 0.27 | min 1.00 / med 1.03 | min 2.03 / med 2.22 | N/A |

Utah:  
minimum connect: 39.670 ms

| From     | DNS lookup | TCP Handshake | TLS Handshake | End of Handshake to First Byte |
| :--:     | :--:       | :--:          | :--:          | :--:                           |
| Times    | min 49.310 ms / med 55.414 ms | min 39.670 ms / med 42.181 ms | min 42.452 ms / med 50.895 ms | N/A (closes after handshake) |
| RTT      | min 1.24 / med 1.40 | min 1.00 / med 1.06 | min 1.07 / med 1.28 | N/A |


### Chapter 5 - The network layer, control plane

3. **Who owns your addresses.** For each vantage point, give the interface address and prefix from the header, the public address, and the AS number, AS name and announced prefix RIPEstat returned for it. Which vantage points are behind a NAT? Compare the prefix on the interface with the prefix the AS announces to the world. Which routers know about each one, and which kind of routing protocol tells them? (sections 4.3, 5.3 and 5.4)

| Vantage   | Interface Address & Prefix | Public Address | AS Number | AS Name | Announced Prefix |
| :-------: | :------------------------: | :------------: | :-------: | :-----: | :--------------: |
| Laptop    | `172.29.14.187/20` (`eth0`) | `67.60.217.222` | `AS11492` | `CABLEONE - CABLE ONE, INC.` | `67.60.217.0/24` |
| Codespace | `10.0.1.173/16` (`eth0`) | `4.155.74.50` | `AS8075` | `MICROSOFT-CORP-MSN-AS-BLOCK - Microsoft Corporation` | `4.144.0.0/12` |
| Onyx      | `132.178.227.11/25` (`eno12399np0`) | `132.178.227.11` | `AS46662` | `BSU-AS - Boise State University` | `132.178.0.0/16` |

My Laptop (desktop) and Codespace falls being a nat because they both have a prefix below 24 (Section 4.3.3). The Prefix lengths that are announce falls into the categories in the textbook. The /24 for a home network and /12 and /16 for for private networks (Section 4.3.3). The routers that announced the prefix should know each other scince they are likely the AS's routers so they would use the BGP protocol for routing (Section 5.4).

4. **The AS path.** Using the route from Onyx to Utah and to Japan, make a table of every hop with its address and AS. Mark every place the path crosses from one AS into another, and write the AS path the way BGP would. Which hops are inside one AS, where an intra-AS protocol like OSPF picked the path? How many ASes did you predict, and how many were there? (sections 5.3 and 5.4)

> Note the AS Crossings are marked in bold.

Onyx to Utah
| Hop Number | Address            | AS        |  
| :--------: | :-----------:      | :---:     |
| 1          | 132.178.227.1      | 46662     |
| 2          | 10.1.2.53          | ???       |
| 3          | 132.178.1.147      | 46662     |
| 4          | 132.178.1.98       | 46662     |
| **5**      | **209.249.232.13** | **6461**  |
| 6          | ???                | ???       |
| 7          | ???                | ???       |
| 8          | ???                | ???       |
| 9          | ???                | ???       |
| **10**     | **4.69.220.109**   | **3356**  |
| 11         |  4.35.168.186      | 3356      |
| **12**     | **166.70.1.2**     | **6315**  |
| 13         | 198.60.22.13       | 6315      |

BGP: 46662 -> 6461 -> 3356 -> 6315 (Section 5.4.3)

Hops 3,4,11, and 13 are intra-AS. 

Onyx To Japan

| Hop Number | Address             | AS        |   
| :--------: | :-----------:       | :---:     |
| 1          | 132.178.227.1       | 46662     |
| 2          | 10.1.2.53           | ???       |
| 3          | 132.178.1.147       | 46662     |
| 4          | 132.178.1.98        | 46662     |
| 5          | 74.118.19.33        | ???       |
| 6          | 74.118.19.130       | ???       |
| 7          | 64.57.28.206        | ???       |
| 8          | 163.253.1.157       | ???       |
| 9          | 163.253.2.55        | ???       |
| **10**     | **203.181.248.142** | **2907**  |
| **11**     | **203.178.136.157** | **2500**  |
| 12         | 203.178.136.116     | 2500      |
| 13         | 203.178.136.242     | 2500      |
| 14         | 203.178.138.171     | 2500      |
| **15**     | **150.65.7.130**    | **17932** |

BGP: 46662 -> 2907 -> 2500 -> 17932 (Section 5.4.3)

Hops 3,4,12,13,and 14 are intra-AS.

Japan had a total of 4 ASes on the path. I said 5-6 So I was off by 1-2 ASes. I likely over estimated how many ASes it would take to get to Washington for the Undersea cable. 

5. **Link state and distance vector by hand.** Build a graph with six nodes: your three vantage points (L, O, C) and Utah, Germany and Japan (U, G, J). Connect each vantage point to each mirror, nine links in all, and make each link's cost your minimum connect time between the two, rounded to the nearest millisecond. Run Dijkstra's algorithm from L and show the table the way section 5.2.1 does, one row per step. Then do one round of distance vector at J: start with only J's own link costs, receive the distance vectors of its three neighbors L, O and C, each still holding only its own link costs, and apply the Bellman-Ford equation once. Finally, the least-cost path from your laptop to Onyx in this graph goes through a mirror. Why does real traffic from your laptop to Onyx not go through Salt Lake City, and what decides the path instead? (sections 5.2 and 5.4)

Link Costs (rounded minimum connect time in ms):

| Vantage \ Mirror | Utah (`U`) | Germany (`G`) | Japan (`J`) |
| :--------------: | :--------: | :-----------: | :---------: |
| Laptop (`L`)     | 40 (`39.670 ms`) | 186 (`185.720 ms`) | 160 (`159.726 ms`) |
| Onyx (`O`)       | 42 (`41.631 ms`) | 146 (`145.693 ms`) | 132 (`132.253 ms`) |
| Codespace (`C`)  | 31 (`31.318 ms`) | 149 (`148.628 ms`) | 106 (`106.486 ms`) |

Dijkstra's Algorithm from `L` (Section 5.2.1):

| Step | `N'`      | `D(U), p(U)` | `D(C), p(C)` | `D(O), p(O)` | `D(J), p(J)` | `D(G), p(G)` |
| :--: | :-------: | :----------: | :----------: | :----------: | :----------: | :----------: |
| 0    | `L`       | `40, L`      | `∞`          | `∞`          | `160, L`     | `186, L`     |
| 1    | `LU`      | —            | `71, U`      | `82, U`      | `160, L`     | `186, L`     |
| 2    | `LUC`     | —            | —            | `82, U`      | `160, L`     | `186, L`     |
| 3    | `LUCO`    | —            | —            | —            | `160, L`     | `186, L`     |
| 4    | `LUCOJ`   | —            | —            | —            | —            | `186, L`     |
| 5    | `LUCOJG`  | —            | —            | —            | —            | —            |

Distance Vector at `J` (Initial DVs and 1 Round of Bellman-Ford):

| Destination `y` | Initial `D_J(y)` | via `L`: `160 + D_L(y)` | via `O`: `132 + D_O(y)` | via `C`: `106 + D_C(y)` | Updated `D_J(y)` (Next Hop) |
| :-------------: | :--------------: | :---------------------: | :---------------------: | :---------------------: | :-------------------------: |
| `L`             | `160`            | `160 + 0 = 160`         | `132 + ∞ = ∞`           | `106 + ∞ = ∞`           | `160` (`L`)                 |
| `O`             | `132`            | `160 + ∞ = ∞`           | `132 + 0 = 132`         | `106 + ∞ = ∞`           | `132` (`O`)                 |
| `C`             | `106`            | `160 + ∞ = ∞`           | `132 + ∞ = ∞`           | `106 + 0 = 106`         | `106` (`C`)                 |
| `U`             | `∞`              | `160 + 40 = 200`        | `132 + 42 = 174`        | `106 + 31 = 137`        | `137` (`C`)                 |
| `G`             | `∞`              | `160 + 186 = 346`       | `132 + 146 = 278`       | `106 + 149 = 255`       | `255` (`C`)                 |
| `J`             | `0`              | —                       | —                       | —                       | `0` (`J`)                   |

The real path doesn't go through Salt Lake City because routers don't typically use the LS Routing Algorithimn for it's message complexity and that routers would need to broadcast to all other nodes (which isn't feasable with the current internet). (Section 5.2.2)

> Note the tables above looked right to me when I checked it but it could be wrong (I got tired of filling and making tables. I have double checked them but I could've missed something.

6. **Near is not fast.** Compare the handshake times to the CDN and to Utah from each vantage point. Did `example.com` resolve to the same address everywhere, and which AS announces it? Use section 5.4 to explain how one address can be close to all three vantage points at once.

| Vantage | CDN Handshake Time (`example.com`) | Utah Handshake Time (`mirrors.xmission.com`) | `example.com` Resolved IPs (5 trials) | `example.com` AS (`who owns 104.20.23.154`) |
| --- | --- | --- | --- | --- |
| Laptop | `min 27.972 ms` / `med 34.664 ms` | `min 42.452 ms` / `med 50.895 ms` | `104.20.23.154` (trial 1), `172.66.147.243` (trials 2-5) | `AS13335` (`CLOUDFLARENET - Cloudflare, Inc.`, `104.20.16.0/20`) |
| Codespaces | `min 10.520 ms` / `med 10.857 ms` | `min 35.428 ms` / `med 35.677 ms` | `104.20.23.154` (trials 1-4), `172.66.147.243` (trial 5) | `AS13335` (`CLOUDFLARENET - Cloudflare, Inc.`, `104.20.16.0/20`) |
| Onyx | `min 36.002 ms` / `med 38.784 ms` | `min 46.830 ms` / `med 57.934 ms` | `172.66.147.243` (trials 1, 5), `104.20.23.154` (trials 2-4) | `AS13335` (`CLOUDFLARENET - Cloudflare, Inc.`, `104.20.16.0/20`) |

The reason why one address can be close to all three vantage points is because the aclual web servers are made to resolve to the same IP address for DNS server validation. (Section 5.4.6)

### Chapters 6 and 7 - The link layer and wireless

7. **Which addresses change.** For each vantage point, give the default gateway's IP address and its MAC address from the neighbor table. For one segment of the Japan download, give the source and destination MAC and IP addresses of the frame as it leaves your laptop, and again as it leaves your first router. Which addresses changed and which did not? Look up the vendor of each gateway's MAC address from its first three bytes. If one has no vendor, look at the second lowest bit of its first byte and explain what it means. (sections 6.4.1 and 6.4.2)

|   vantage     |   default gateway IP  | default gateway MAC Address   |
| :-----------: | :-------------------: | :---------------------------: |
| Laptop        | `172.29.0.1` (`eth0`) | `00:15:5d:5f:c7:0c` |
| Codespace     | `10.0.0.1` (`eth0`)   | `12:34:56:78:9a:bc` |
| Onyx          | `132.178.227.1` (`eno12399np0`) | `0c:d0:f8:cf:ec:eb` |



8. **Who checked your bytes.** Every byte of `Packages.gz` was checked for errors more than once on its way to you. List every check, from the link layer up to TLS, and say what each one covers, whether it is checked at every hop or only at the ends, and whether it would catch Trudy changing a byte on purpose. Which one is the only one that would, and why? (sections 3.3.2, 4.3.1, 6.2 and 8.3)

9. **Your laptop's link.** From the header of your laptop's file, give the link it used and its rate. On Wi-Fi, also give the 802.11 standard, the band, the channel and width, the signal and the noise, and compute the SNR in dB. On a cable, give the link speed and duplex. How does that rate compare with the throughput of the Utah download, and was your prediction right? Then, whichever link you had, use section 7.3 to explain what 802.11 spends air time on that full-duplex switched Ethernet does not, and why that means a Wi-Fi link never delivers its transmit rate to TCP.

10. **Is your link the bottleneck?** Compare the throughput of both downloads at all three vantage points. Was your laptop's link the bottleneck for Utah? For Japan? Use the slow start reasoning from X1 question 12, or section 3.7, to say what is limiting Japan instead. Section 7.3 also says 802.11 changes its transmit rate as the signal changes. If a laptop on Wi-Fi had its rate drop in the middle of the Japan download, what would that do to the TCP connection? (sections 3.7, 7.3)

### Chapter 8 - Security

11. **The handshake.** Make a table of the handshake time divided by the minimum connect time for every target at each vantage point, along with the key exchange group each one used. TLS 1.3 takes one round trip. Which targets took about one, and which took about two? For a target that took two, find out why with `openssl s_client -trace` (look for a `HelloRetryRequest`) and explain it from the key exchange groups the client offered and the one the server picked. Is it the same at every vantage point? (section 8.6)

Laptop:

| Target      | Handshake Time (HT) | Minimum Connect Time (MCT) | HT / MCT | Key Exchange Group |
| :---------: | :-----------------: | :------------------------: | :------: | :----------------: |
| Boise State | min 27.210 ms / med 30.901 ms | 21.809 ms | 1.25 (med 1.42) | `X25519` |
| CDN         | min 27.972 ms / med 34.664 ms | 21.649 ms | 1.29 (med 1.60) | `X25519` |
| Utah        | min 42.452 ms / med 50.895 ms | 39.670 ms | 1.07 (med 1.28) | `X25519` |
| California  | min 46.274 ms / med 50.827 ms | 38.846 ms | 1.19 (med 1.31) | `X25519` |
| New York    | min 88.731 ms / med 91.888 ms | 83.778 ms | 1.06 (med 1.10) | `X25519` |
| Germany     | min 193.771 ms / med 200.215 ms | 185.720 ms | 1.04 (med 1.08) | `X25519` |
| Japan       | min 324.963 ms / med 354.158 ms | 159.726 ms | 2.03 (med 2.22) | `prime256v1` |
| bad expired | 321.483 ms | 1115.338 ms | 0.29 | `prime256v1` |
| bad host    | 331.420 ms | 71.231 ms | 4.65 | `prime256v1` |
| bad signed  | 374.417 ms | 76.618 ms | 4.89 | `prime256v1` |
| bad untrust | 4807.079 ms | 70.670 ms | 68.02 | `prime256v1` |
| bad revoked | 36061.509 ms | 75.778 ms | 475.88 | `prime256v1` |

Targets that took about 1 RTT: New York and Germany
Targets that took about 2 RTT: Japan (Most of the Bad targets took above 2)

Codespaces:

| Target      | Handshake Time (HT) | Minimum Connect Time (MCT) | HT / MCT | Key Exchange Group |
| :---------: | :-----------------: | :------------------------: | :------: | :----------------: |
| Boise State | min 8.203 ms / med 9.097 ms | 4.822 ms | 1.70 (med 1.89) | `X25519` |
| CDN         | min 10.520 ms / med 10.857 ms | 5.068 ms | 2.08 (med 2.14) | `X25519` |
| Utah        | min 35.428 ms / med 35.677 ms | 31.318 ms | 1.13 (med 1.14) | `X25519` |
| California  | min 32.815 ms / med 33.549 ms | 23.994 ms | 1.37 (med 1.40) | `X25519` |
| New York    | min 73.739 ms / med 75.061 ms | 71.455 ms | 1.03 (med 1.05) | `X25519` |
| Germany     | min 153.863 ms / med 154.271 ms | 148.628 ms | 1.04 (med 1.04) | `X25519` |
| Japan       | min 218.942 ms / med 224.550 ms | 106.486 ms | 2.06 (med 2.11) | `prime256v1` |
| bad expired | 285.399 ms | 3110.799 ms | 0.09 | `prime256v1` |
| bad host    | 263.322 ms | 4183.214 ms | 0.06 | `prime256v1` |
| bad signed  | 720.776 ms | 3130.498 ms | 0.23 | `prime256v1` |
| bad untrust | 258.588 ms | 1067.860 ms | 0.24 | `prime256v1` |
| bad revoked | 296.643 ms | 5148.420 ms | 0.06 | `prime256v1` |

Targets that took about 1 RTT: Utah, New York, and Germany
Targets that took about 2 RTT: CDN and Japan

Onyx:

| Target      | Handshake Time (HT) | Minimum Connect Time (MCT) | HT / MCT | Key Exchange Group |
| :---------: | :-----------------: | :------------------------: | :------: | :----------------: |
| Boise State | min 21.895 ms / med 23.610 ms | 17.079 ms | 1.28 (med 1.38) | `x25519` |
| CDN         | min 36.002 ms / med 38.784 ms | 27.541 ms | 1.31 (med 1.41) | `x25519` |
| Utah        | min 46.830 ms / med 57.934 ms | 41.631 ms | 1.12 (med 1.39) | `x25519` |
| California  | min 37.924 ms / med 38.399 ms | 24.956 ms | 1.52 (med 1.54) | `x25519` |
| New York    | min 55.767 ms / med 56.097 ms | 52.425 ms | 1.06 (med 1.07) | `x25519` |
| Germany     | min 155.246 ms / med 155.629 ms | 145.693 ms | 1.07 (med 1.07) | `x25519` |
| Japan       | min 273.352 ms / med 274.477 ms | 132.253 ms | 2.07 (med 2.08) | `secp256r1` |
| bad expired | 258.740 ms | 7149.426 ms | 0.04 | `secp256r1` |
| bad host    | 264.211 ms | 3156.808 ms | 0.08 | `secp256r1` |
| bad signed  | 324.910 ms | 1098.816 ms | 0.30 | `secp256r1` |
| bad untrust | 532.740 ms | 7174.345 ms | 0.07 | `secp256r1` |
| bad revoked | 1293.666 ms | 3133.849 ms | 0.41 | `secp256r1` |

Targets that took about 1 RTT: New York and Germany
Targets that took about 2 RTT: Japan

12. **The cipher suite.** Take the cipher suite and the key exchange group from one of your connections apart. Which part provides confidentiality, which provides integrity, and where does authentication come from, given that it is not in the name at all? If your group name contains `MLKEM`, say what it is there to protect against. (sections 8.2, 8.3 and 8.6)

For my Connection from my laptop to Boise State: 

| Cipher                 | Confidentiality | Integrity | Authentication |
| :----:                 | :-------------: | :-------: | :------------: |
| TLS_AES_256_GCM_SHA384 | AES             | SHA384    | GCM            |

The group does not contain MLKEM.

13. **Who vouches for whom.** Draw the chain `www.boisestate.edu` sent to each vantage point, and the chain one of the mirrors sent. Where does each chain end, and where did that last certificate come from on each machine? Was your prediction about the three vantage points right? How many days is each leaf certificate valid in total, and why would a CA issue certificates that short on purpose? (section 8.3)

**`www.boisestate.edu`**:

| Chain Hop | Laptop | Onyx | Codespace |
| :-------: | :----: | :--: | :-------: |
| `[0]` (Leaf) | Subject: `CN = boise-state.implem-fe4.ps-pantheon.com`; Issuer: `C = US, O = Let's Encrypt, CN = YR1` | Subject: `CN = boise-state.implem-fe4.ps-pantheon.com`; Issuer: `C = US, O = Let's Encrypt, CN = YR1` | Subject: `CN = boise-state.implem-fe4.ps-pantheon.com`; Issuer: `C = US, O = Let's Encrypt, CN = YR1` |
| `[1]` | Subject: `C = US, O = Let's Encrypt, CN = YR1`; Issuer: `C = US, O = ISRG, CN = Root YR` | Subject: `C = US, O = Let's Encrypt, CN = YR1`; Issuer: `C = US, O = ISRG, CN = Root YR` | Subject: `C = US, O = Let's Encrypt, CN = YR1`; Issuer: `C = US, O = ISRG, CN = Root YR` |
| `[2]` | Subject: `C = US, O = ISRG, CN = Root YR`; Issuer: `C = US, O = Internet Security Research Group, CN = ISRG Root X1` | Subject: `C = US, O = ISRG, CN = Root YR`; Issuer: `C = US, O = Internet Security Research Group, CN = ISRG Root X1` | Subject: `C = US, O = ISRG, CN = Root YR`; Issuer: `C = US, O = Internet Security Research Group, CN = ISRG Root X1` |
| Chain End (Trusted Root) | `cert[2]` signed by `C = US, O = Internet Security Research Group, CN = ISRG Root X1` (local system CA store via OpenSSL `SSL_CTX_set_default_verify_paths`) | `cert[2]` signed by `C = US, O = Internet Security Research Group, CN = ISRG Root X1` (local system CA store via OpenSSL `SSL_CTX_set_default_verify_paths`) | `cert[2]` signed by `C = US, O = Internet Security Research Group, CN = ISRG Root X1` (local system CA store via OpenSSL `SSL_CTX_set_default_verify_paths`) |
| Leaf Validity | `90.0 days total` (`35.2 days left`) | `90.0 days total` (`35.2 days left`) | `90.0 days total` (`35.2 days left`) |

**`mirrors.xmission.com` (Utah mirror)**:

| Chain Hop | Laptop | Onyx | Codespace |
| :-------: | :----: | :--: | :-------: |
| `[0]` (Leaf) | Subject: `C = US, ST = Utah, L = Salt Lake City, O = XMission, CN = *.xmission.com`; Issuer: `C = US, O = DigiCert Inc, CN = DigiCert Global G2 TLS RSA SHA256 2020 CA1` | Subject: `C = US, ST = Utah, L = Salt Lake City, O = XMission, CN = *.xmission.com`; Issuer: `C = US, O = DigiCert Inc, CN = DigiCert Global G2 TLS RSA SHA256 2020 CA1` | Subject: `C = US, ST = Utah, L = Salt Lake City, O = XMission, CN = *.xmission.com`; Issuer: `C = US, O = DigiCert Inc, CN = DigiCert Global G2 TLS RSA SHA256 2020 CA1` |
| `[1]` | Subject: `C = US, O = DigiCert Inc, CN = DigiCert Global G2 TLS RSA SHA256 2020 CA1`; Issuer: `C = US, O = DigiCert Inc, OU = www.digicert.com, CN = DigiCert Global Root G2` | Subject: `C = US, O = DigiCert Inc, CN = DigiCert Global G2 TLS RSA SHA256 2020 CA1`; Issuer: `C = US, O = DigiCert Inc, OU = www.digicert.com, CN = DigiCert Global Root G2` | Subject: `C = US, O = DigiCert Inc, CN = DigiCert Global G2 TLS RSA SHA256 2020 CA1`; Issuer: `C = US, O = DigiCert Inc, OU = www.digicert.com, CN = DigiCert Global Root G2` |
| Chain End (Trusted Root) | `cert[1]` signed by `C = US, O = DigiCert Inc, OU = www.digicert.com, CN = DigiCert Global Root G2` (local system CA store via OpenSSL `SSL_CTX_set_default_verify_paths`) | `cert[0]` signed by `C = US, O = DigiCert Inc, CN = DigiCert Global G2 TLS RSA SHA256 2020 CA1` (matched directly in Onyx's local system CA store via `SSL_CTX_set_default_verify_paths`) | `cert[1]` signed by `C = US, O = DigiCert Inc, OU = www.digicert.com, CN = DigiCert Global Root G2` (local system CA store via OpenSSL `SSL_CTX_set_default_verify_paths`) |
| Leaf Validity | `199.0 days total` (`83.9 days left`) | `199.0 days total` (`83.9 days left`) | `199.0 days total` (`83.9 days left`) |


The chains all end with a trusted root. They come from a local CA store the OpennSSL manages. My prediction was incorrect which makes sense since even if you are in a network the Certificate chain should be the same for a particular web server. Each leag is valid for 90 days abd this is useful so if the certificate is compromised in some way they automatically expire and don't get renewed until the issues that cuase it are fixed. People can cause problems if they obtain the certificate of a trusted website. 
(Section 8.3.3)

14. **Five ways to fail.** For each `badssl.com` host, give the exit status, which of your four checks failed, and which property from section 8.1 each failed check protects. Did OpenSSL's verdict agree with yours every time? One of the five passed every check. Which one, and what would tlscheck have to do to catch it? Your four checks are not everything a browser checks. Name one more check a browser makes on the chain, and say what an attacker could do if nobody made it. Finally, for `untrusted-root.badssl.com` your links check passed, so every signature in that chain checks out. Why is a chain that holds together perfectly still worth nothing without the root check? (sections 8.1 and 8.3)

OpemSSL's verdict did not agree with mine every time. The revoked.badssl.com Failed OpenSSL's and passed my checks. TLS would need to be able to check with the root certicicate authority issuer whether the certificate itself is still valid (The 9th edition of the book does not contain the OpenSSL checks). A root certificate is a generally agreed upon trusted body, since certificates are issued typically by CAs they are the basis of the trustworthyness of a chain. Otherwise anyone could self validate which wouldn't be trustworthy in the slightests.

15. **What the network still sees.** Pick the vantage point behind a NAT. List everything the person running that network could still learn about your Japan download even though it used TLS: the addresses and ports, the name of the site, how much you downloaded and when, and anything else your measurements show. Use your own numbers. Which of these does TLS 1.3 encrypt, and which does it leave in the clear, and why? (section 8.6, and the warning box in the chapter 8 notes)


## Task 6 - Catch the Agent

### Post session1.md check

    ./tlscheck -4 www.boisestate.edu
    === Target: www.boisestate.edu (port 443) ===
    Trial 1: dns 43.021 ms (23.185.0.4) | connect 29.867 ms (172.29.14.187:37488 -> 23.185.0.4:443) | handshake 38.121 ms (TLSv1.3, TLS_AES_128_GCM_SHA256, X25519)
    Certificate:
      SANs: DNS:boise-state.implem-fe4.ps-pantheon.com, DNS:boisestate.edu, DNS:pan-live.boisestate.edu, DNS:www.boisestate.edu
      Validity: 90.0 days total, 35.4 days left
      Chain (3 certificates):
        [0] Subject: CN = boise-state.implem-fe4.ps-pantheon.com
            Issuer:  C = US, O = Let's Encrypt, CN = YR1
        [1] Subject: C = US, O = Let's Encrypt, CN = YR1
            Issuer:  C = US, O = ISRG, CN = Root YR
        [2] Subject: C = US, O = ISRG, CN = Root YR
            Issuer:  C = US, O = Internet Security Research Group, CN = ISRG Root X1
    Checks:
      dates: ok (all certificates valid right now)
      name:  ok (matched SAN DNS:www.boisestate.edu)
      links: ok (all 2 chain links verified)
      root:  ok (cert[2] signed by trusted root (C = US, O = Internet Security Research Group, CN = ISRG Root X1))   <--- Problematic Line
      OpenSSL verdict: ok
      Overall result:  ok
    Summary (1 trial):
      connect:   min 29.867 ms, median 29.867 ms
      handshake: min 38.121 ms, median 38.121 ms

### Error Explanation

The link check printout miscounts the number of chain links. As mentioned in the output above, there are 3 certificates in the chain, each of which is a link, meaning there are three links. It also differs from your example in Canvas. As a sanity check I used openssl's command line program to verify.

`openssl s_client -host www.boisestate.edu -port 443 -4`

    CONNECTED(00000003)
    depth=3 C = US, O = Internet Security Research Group, CN = ISRG Root X1
    verify return:1
    depth=2 C = US, O = ISRG, CN = Root YR
    verify return:1
    depth=1 C = US, O = Let's Encrypt, CN = YR1
    verify return:1
    depth=0 CN = boise-state.implem-fe4.ps-pantheon.com
    verify return:1
    ---
    Certificate chain
    0 s:CN = boise-state.implem-fe4.ps-pantheon.com
    i:C = US, O = Let's Encrypt, CN = YR1
    a:PKEY: rsaEncryption, 2048 (bit); sigalg: RSA-SHA256
    v:NotBefore: Oct 24 07:14:16 2026 GMT; NotAfter: Jan 22 07:14:15 2027 GMT
    1 s:C = US, O = Let's Encrypt, CN = YR1
    i:C = US, O = ISRG, CN = Root YR
    a:PKEY: rsaEncryption, 2048 (bit); sigalg: RSA-SHA256
    v:NotBefore: Sep  3 00:00:00 2025 GMT; NotAfter: Sep  2 23:59:59 2028 GMT
    2 s:C = US, O = ISRG, CN = Root YR
    i:C = US, O = Internet Security Research Group, CN = ISRG Root X1
    a:PKEY: rsaEncryption, 4096 (bit); sigalg: RSA-SHA256
    v:NotBefore: May 13 00:00:00 2026 GMT; NotAfter: Sep  2 23:59:59 2032 GMT
    ---
    Server certificate
    -----BEGIN CERTIFICATE-----
    MIIFYzCCBEugAwIBAgISBghuZF/ZAmlfmQya5NIIurQ/MA0GCSqGSIb3DQEBCwUA
    MDMxCzAJBgNVBAYTAlVTMRYwFAYDVQQKEw1MZXQncyBFbmNyeXB0MQwwCgYDVQQD
    EwNZUjEwHhcNMjYxMDI0MDcxNDE2WhcNMjcwMTIyMDcxNDE1WjAxMS8wLQYDVQQD
    EyZib2lzZS1zdGF0ZS5pbXBsZW0tZmU0LnBzLXBhbnRoZW9uLmNvbTCCASIwDQYJ
    KoZIhvcNAQEBBQADggEPADCCAQoCggEBANTIohtQtMPS3zXs2GXxZ5usAu2EFlj0
    teDUA9MOIIMHlA/981lV/83HaEFSuX4YX7ldSh9LkyVxnl3ruN8q6PVcofbIGmij
    CF3uDwPfNNwGeAHUFe7QAtudzvVPS1ZYuP6idvM8thjuoBPtvh2P6a3nPILKlz7e
    la+rjDynYVJCO8Y77S1j1c1QVDlM0S3zZMrh/ff5C4gzlR41eNIqIFxMWW4W4AUR
    YH9qOcMxTpyiSnAemqoIDEt7NIxoQp1wnuY5cvMnLhqllRcBhbpbC4BNGjSDke4e
    bk65gW7FiYDnOiFFlTy2Hoc5frzZYSbjzEq+X6QP2exQ0NVrTeIRQ+sCAwEAAaOC
    AnEwggJtMA4GA1UdDwEB/wQEAwIFoDATBgNVHSUEDDAKBggrBgEFBQcDATAMBgNV
    HRMBAf8EAjAAMB0GA1UdDgQWBBSCom89VkxzljXYIlvuf+uFN8aieDAfBgNVHSME
    GDAWgBQfLzW+RhSCzUCxrnksVXj699Ro+zAzBggrBgEFBQcBAQQnMCUwIwYIKwYB
    BQUHMAKGF2h0dHA6Ly95cjEuaS5sZW5jci5vcmcvMG4GA1UdEQRnMGWCJmJvaXNl
    LXN0YXRlLmltcGxlbS1mZTQucHMtcGFudGhlb24uY29tgg5ib2lzZXN0YXRlLmVk
    dYIXcGFuLWxpdmUuYm9pc2VzdGF0ZS5lZHWCEnd3dy5ib2lzZXN0YXRlLmVkdTAT
    BgNVHSAEDDAKMAgGBmeBDAECATAuBgNVHR8EJzAlMCOgIaAfhh1odHRwOi8veXIx
    LmMubGVuY3Iub3JnLzY0LmNybDCCAQwGCisGAQQB1nkCBAIEgf0EgfoA+AB1AExj
    3JjlnB2riPYeij3ero+rRKM3e1+blMP7oZz8wb4mAAABoWz4LosAAAQDAEYwRAIg
    anPAqxKqCL2gUnLIdbW58Vw9eV4ny5KcSlkexjUqJ/kCID7IYst+JqGgziUU9P67
    1is9bYKoU+fHCWSITlZjQEkpAH8AWW5sM4aUsllyolbIoOjdkEp26Ag92oc7AQg4
    KBQ87lkAAAGhbPguuQAIAAAFABPj4wsEAwBIMEYCIQC1T+8IAAZpw3sMMi9W2f2N
    Lluaiy27rttJPrNz9t6wUAIhAOyr2XV8kWN9cZMdbXJ+nNgI65xK9QRxAxLtYvi0
    Zd07MA0GCSqGSIb3DQEBCwUAA4IBAQCOzUeTatWyobCxZ+FDN3AuqrkT/i3kC8+7
    VYN36FRxIGxjMrO4/txymFc8KPuIW7oBO71QNDaZKfZ9mRMlVcUedkJaMfO217Am
    EM7GEQc7dV2lfXC7nS9Ew/yJYiD8L8bHrWSqF8WXGnAwFsnppgNlXYNekbQVdTy+
    y6Nxtsc/NrVHxLx47tbkbolxlwDjoGQaRc7EzXBq12H1BCbVHGoAAHq2ycVXaCTK
    NFtQRX08snHzXPCQqlxKyNTRNO49IzCpbHrrAuubXvSNnwIRiNlPfWABGjC9aqXt
    60um8WF1HJezEU/tt5Vd52y4InbOd1z3zMbxFgt3gEUDEwZPjVZW
    -----END CERTIFICATE-----
    subject=CN = boise-state.implem-fe4.ps-pantheon.com
    issuer=C = US, O = Let's Encrypt, CN = YR1
    ---
    No client certificate CA names sent
    Peer signing digest: SHA256
    Peer signature type: RSA-PSS
    Server Temp Key: X25519, 253 bits
    ---
    SSL handshake has read 4712 bytes and written 384 bytes
    Verification: OK
    ---
    New, TLSv1.3, Cipher is TLS_AES_128_GCM_SHA256
    Server public key is 2048 bit
    Secure Renegotiation IS NOT supported
    Compression: NONE
    Expansion: NONE
    No ALPN negotiated
    Early data was not sent
    Verify return code: 0 (ok)
    ---
    ---
    Post-Handshake New Session Ticket arrived:
    SSL-Session:
        Protocol  : TLSv1.3
        Cipher    : TLS_AES_128_GCM_SHA256
        Session-ID: 7591438C2A6EED8A2FEFF7E646983DE2BC35EEEE9F23D36537392AAF1C24F091
        Session-ID-ctx: 
        Resumption PSK: A76EA57E6A3EC6556EB519775987E5628CA6E9486317814C3E49BA7B009B9CF0
        PSK identity: None
        PSK identity hint: None
        SRP username: None
        TLS session ticket lifetime hint: 86400 (seconds)
        TLS session ticket:
        0000 - 32 f5 55 a6 f9 f1 31 b7-03 a0 2f 0a 15 a3 26 cf   2.U...1.../...&.
        0010 - a2 bf 49 ef ca c4 db aa-48 03 48 f2 22 e9 a8 15   ..I.....H.H."...
        0020 - 3b 12 e2 a5 c6 fb 32 fe-b7 19 01 ad c4 50 2c 76   ;.....2......P,v
        0030 - 9e 3b f3 4b ca 4f 58 a7-7a 0a ec 5e b4 de 83 56   .;.K.OX.z..^...V
        0040 - fb 2b 29 21 cf 13 cd ce-e4 ff 01 8e 86 54 98 b0   .+)!.........T..
        0050 - b6 2c 52 d1 3e 55 bf 15-ec f9 3a 8c fb d6 f3 15   .,R.>U....:.....
        0060 - f3 75 f7 9c ca 9e a2 fe-47 06 23 04 0f 10 44 a5   .u......G.#...D.
        0070 - b6 4a c7 79 d0 97 a0 8d-27 e8 9b d6 ed af 31 9d   .J.y....'.....1.
        0080 - bf 33 5a b5 ec b6 6a ab-42 e0 d0 1d ae f2 1c f5   .3Z...j.B.......
        0090 - 94 9d f3 3c 5e 9a 74 45-28 bb 8f e4 d6 60 55 b7   ...<^.tE(....`U.

        Start Time: 1797548738
        Timeout   : 7200 (sec)
        Verify return code: 0 (ok)
        Extended master secret: no
        Max Early Data: 8192
    ---
    read R BLOCK

Since this output gave a depth of three there are three links in the chain. 

This error was caused by line 661 in session-1.md, where for some reason Gemini decided to subtract one from its own count. My guess is it decided not to count the link to the root certificate authority, but that would be inaccurate since it still is a certificate link, as it's the root certificate authority's certificate that gives the other certificates in the chain validity.

### Correction

I removed the -1 from the count totals for the printout. It's not a major error, but it is interesting that Gemini got it wrong. I removed it since there's no need to waste tokens on something that simple.

### Commentary on AI's work

Gemini did not generate any documentation for the code initially, which hurts the maintainability of the program. In my opinion, AI agents should always default to generating documentation.

## Why it isn't fully complete

I ran into some fun issues this week but it's mostly my fault because I misread canvas thinking that it was due Friday so I didn't pace myself correctly, I didn't figure it out until Wednesday. Hopefully the questions I answered are enough to get an okay score.
Normally I'm more on top of things but I guess I just couldn't hit a stride this semester no matter what I did. I would've taken the exam if I remembered to schedule it, but I spent all my time on Senior Design post Thanksgiving so it left everything else being cramped. I was going to work on it on Tuesday but my car had issues that left me stranded waiting for help for a few hours. Even through the struggles I've been having I still enjoyed this class it's mainly been my end and external issues that've been holding me back. Though I do hate that textbook and I think the 9th edition that the Inclusive Access thing gave is pretty different from the 7th edition which I think I remember you mentioning was the version you were using. I did spend over 10 hours on this so maybe it's just my efficency. 