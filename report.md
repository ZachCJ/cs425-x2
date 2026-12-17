# X2 CS425
    
    Author: Zachary Johnston
    Due: December 17th 2026

## Task 3 Predict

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