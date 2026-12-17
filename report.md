# X2 CS425
    
    Author: Zachary Johnston
    Due: December 17th 2026

## Task 3 Predict

1. For TLS 1.3, how many round trips the handshake takes, so how the handshake time should compare with the connect time to Japan.

2. How many different autonomous systems your packets cross from Onyx to Japan.

3. Which of the five badssl.com hosts in Task 4 tlscheck will fail, and which of its four checks each one will fail.

4. Your laptop's link has a rate: the transmit rate on Wi-Fi, or the link speed on a cable. Whether the 13 MB download from Utah to your laptop will run faster or slower than that rate, and by roughly how much.

5. Whether www.boisestate.edu hands the same certificate chain to all three vantage points.

## Task 6 Catch the Agent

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

The link check printout miscounts the number of chain links. As mentioned in the output above, there are 3 certificates in the chain, each of which is a link, meaning there are three links. It also differs from your example in Canvas.

This error was caused by line 661 in session-1.md, where for some reason Gemini decided to subtract one from its own count. My guess is it decided not to count the link to the root certificate authority, but that would be inaccurate since it still is a certificate link, as it's the root certificate authority's certificate that gives the other certificates in the chain validity.

### Correction

I removed the -1 from the count totals for the printout. It's not a major error, but it is interesting that Gemini got it wrong. Also, Gemini did not generate any documentation for the code, which hurts the maintainability of the program.
