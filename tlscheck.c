#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include <openssl/asn1.h>
#include <openssl/bio.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/objects.h>
#include <openssl/opensslv.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>

struct target {
    char *host;
    char port[16];
    const char *raw;
};

struct check_result {
    bool ok;
    char reason[512];
};

static void print_usage(const char *prog)
{
    fprintf(stderr, "Usage: %s [-4 | -6] [-n trials] host[:port] ...\n", prog);
}

static double elapsed_ms(const struct timespec *t0, const struct timespec *t1)
{
    return (double)(t1->tv_sec - t0->tv_sec) * 1e3 +
           (double)(t1->tv_nsec - t0->tv_nsec) / 1e6;
}

static int cmp_double(const void *a, const void *b)
{
    double da = *(const double *)a;
    double db = *(const double *)b;
    if (da < db)
        return -1;
    if (da > db)
        return 1;
    return 0;
}

static double compute_median(double *sorted, int n)
{
    if (n % 2 == 1)
        return sorted[n / 2];
    return 0.5 * (sorted[n / 2 - 1] + sorted[n / 2]);
}

static bool is_ip_literal(const char *host)
{
    struct in_addr a4;
    struct in6_addr a6;
    return inet_pton(AF_INET, host, &a4) == 1 ||
           inet_pton(AF_INET6, host, &a6) == 1;
}

static bool parse_positive_int(const char *s, int *out)
{
    if (s == NULL || *s == '\0')
        return false;
    for (const char *p = s; *p != '\0'; p++) {
        if (!isdigit((unsigned char)*p))
            return false;
    }
    errno = 0;
    char *end = NULL;
    long val = strtol(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0' || val < 1 || val > INT_MAX)
        return false;
    *out = (int)val;
    return true;
}

static bool parse_port(const char *s, char *out, size_t out_sz)
{
    int port = 0;
    if (!parse_positive_int(s, &port) || port > 65535)
        return false;
    snprintf(out, out_sz, "%d", port);
    return true;
}

static bool valid_hostname_chars(const char *host)
{
    if (host == NULL || *host == '\0')
        return false;
    for (const char *p = host; *p != '\0'; p++) {
        unsigned char c = (unsigned char)*p;
        if (isspace(c) || c == '/' || c == '[' || c == ']')
            return false;
    }
    return true;
}

static bool parse_target(const char *arg, struct target *t)
{
    memset(t, 0, sizeof(*t));
    t->raw = arg;

    if (arg == NULL || *arg == '\0') {
        fprintf(stderr, "Error: empty target\n");
        return false;
    }

    if (arg[0] == '[') {
        const char *rb = strchr(arg + 1, ']');
        if (rb == NULL || rb == arg + 1) {
            fprintf(stderr, "Error: malformed IPv6 target '%s'\n", arg);
            return false;
        }
        size_t hlen = (size_t)(rb - (arg + 1));
        t->host = malloc(hlen + 1);
        if (t->host == NULL) {
            perror("malloc");
            return false;
        }
        memcpy(t->host, arg + 1, hlen);
        t->host[hlen] = '\0';

        if (!valid_hostname_chars(t->host)) {
            fprintf(stderr, "Error: malformed host in target '%s'\n", arg);
            free(t->host);
            t->host = NULL;
            return false;
        }

        if (rb[1] == '\0') {
            snprintf(t->port, sizeof(t->port), "443");
        } else if (rb[1] == ':') {
            if (!parse_port(rb + 2, t->port, sizeof(t->port))) {
                fprintf(stderr, "Error: invalid port in target '%s'\n", arg);
                free(t->host);
                t->host = NULL;
                return false;
            }
        } else {
            fprintf(stderr, "Error: trailing characters in target '%s'\n", arg);
            free(t->host);
            t->host = NULL;
            return false;
        }
        return true;
    }

    const char *first_colon = strchr(arg, ':');
    if (first_colon == NULL) {
        if (!valid_hostname_chars(arg)) {
            fprintf(stderr, "Error: malformed target '%s'\n", arg);
            return false;
        }
        t->host = strdup(arg);
        if (t->host == NULL) {
            perror("strdup");
            return false;
        }
        snprintf(t->port, sizeof(t->port), "443");
        return true;
    }

    const char *second_colon = strchr(first_colon + 1, ':');
    if (second_colon != NULL) {
        struct in6_addr a6;
        if (inet_pton(AF_INET6, arg, &a6) != 1) {
            fprintf(stderr, "Error: malformed target '%s'\n", arg);
            return false;
        }
        t->host = strdup(arg);
        if (t->host == NULL) {
            perror("strdup");
            return false;
        }
        snprintf(t->port, sizeof(t->port), "443");
        return true;
    }

    size_t hlen = (size_t)(first_colon - arg);
    if (hlen == 0) {
        fprintf(stderr, "Error: missing host in target '%s'\n", arg);
        return false;
    }
    t->host = malloc(hlen + 1);
    if (t->host == NULL) {
        perror("malloc");
        return false;
    }
    memcpy(t->host, arg, hlen);
    t->host[hlen] = '\0';

    if (!valid_hostname_chars(t->host)) {
        fprintf(stderr, "Error: malformed host in target '%s'\n", arg);
        free(t->host);
        t->host = NULL;
        return false;
    }
    if (!parse_port(first_colon + 1, t->port, sizeof(t->port))) {
        fprintf(stderr, "Error: invalid port in target '%s'\n", arg);
        free(t->host);
        t->host = NULL;
        return false;
    }
    return true;
}

static void format_sockaddr(const struct sockaddr *sa, char *buf, size_t len,
                            bool with_port)
{
    char ip[INET6_ADDRSTRLEN] = "unknown";
    unsigned short port = 0;

    if (sa->sa_family == AF_INET) {
        const struct sockaddr_in *sin = (const struct sockaddr_in *)sa;
        inet_ntop(AF_INET, &sin->sin_addr, ip, sizeof(ip));
        port = ntohs(sin->sin_port);
        if (with_port)
            snprintf(buf, len, "%s:%u", ip, port);
        else
            snprintf(buf, len, "%s", ip);
    } else if (sa->sa_family == AF_INET6) {
        const struct sockaddr_in6 *sin6 = (const struct sockaddr_in6 *)sa;
        inet_ntop(AF_INET6, &sin6->sin6_addr, ip, sizeof(ip));
        port = ntohs(sin6->sin6_port);
        if (with_port)
            snprintf(buf, len, "[%s]:%u", ip, port);
        else
            snprintf(buf, len, "%s", ip);
    } else {
        snprintf(buf, len, "unknown");
    }
}

static X509 *get_peer_leaf(const SSL *ssl)
{
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
    return SSL_get1_peer_certificate(ssl);
#else
    return SSL_get_peer_certificate((SSL *)ssl);
#endif
}

static const char *get_kex_group(SSL *ssl)
{
#if OPENSSL_VERSION_NUMBER >= 0x30200000L
    const char *name = SSL_get0_group_name(ssl);
    return name ? name : "none";
#elif OPENSSL_VERSION_NUMBER >= 0x30000000L
    int nid = (int)SSL_get_negotiated_group(ssl);
    if (nid <= 0)
        return "none";
    const char *sn = OBJ_nid2sn(nid);
    return sn ? sn : "unknown";
#else
    EVP_PKEY *tmp = NULL;
    if (!SSL_get_server_tmp_key(ssl, &tmp) || tmp == NULL)
        return "none";
    int nid = EVP_PKEY_id(tmp);
    const char *name = OBJ_nid2sn(nid);
    if (nid == EVP_PKEY_EC) {
        const EC_KEY *ec = EVP_PKEY_get0_EC_KEY(tmp);
        const EC_GROUP *grp = ec ? EC_KEY_get0_group(ec) : NULL;
        if (grp != NULL) {
            int cnid = EC_GROUP_get_curve_name(grp);
            const char *cname = OBJ_nid2sn(cnid);
            if (cname != NULL)
                name = cname;
        }
    }
    EVP_PKEY_free(tmp);
    return name ? name : "unknown";
#endif
}

static void format_x509_name(const X509_NAME *name, char *buf, size_t len)
{
    if (name == NULL) {
        snprintf(buf, len, "(none)");
        return;
    }
    BIO *bio = BIO_new(BIO_s_mem());
    if (bio == NULL) {
        snprintf(buf, len, "(error)");
        return;
    }
    X509_NAME_print_ex(bio, name, 0, XN_FLAG_ONELINE & ~ASN1_STRFLGS_ESC_MSB);
    BUF_MEM *bptr = NULL;
    BIO_get_mem_ptr(bio, &bptr);
    if (bptr != NULL && bptr->length > 0) {
        size_t copy_len = bptr->length < len - 1 ? bptr->length : len - 1;
        memcpy(buf, bptr->data, copy_len);
        buf[copy_len] = '\0';
    } else {
        snprintf(buf, len, "(empty)");
    }
    BIO_free(bio);
}

static bool ascii_ieq(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return false;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

/*
 * Match hostname against a DNS SAN pattern.
 * A wildcard '*' is valid only as the complete leftmost label and matches
 * exactly one non-empty label.
 */
static bool match_dns_pattern(const char *host, const char *pattern)
{
    if (*host == '\0' || *pattern == '\0')
        return false;
    if (strchr(host, '*') != NULL)
        return false;

    const char *star = strchr(pattern, '*');
    if (star == NULL)
        return ascii_ieq(host, pattern);

    if (star != pattern || pattern[1] != '.' || pattern[2] == '\0')
        return false;
    if (strchr(pattern + 2, '*') != NULL)
        return false;

    const char *host_dot = strchr(host, '.');
    if (host_dot == NULL || host_dot == host || host_dot[1] == '\0')
        return false;

    return ascii_ieq(host_dot + 1, pattern + 2);
}

static void print_sans(const X509 *leaf)
{
    GENERAL_NAMES *sans = X509_get_ext_d2i(leaf, NID_subject_alt_name, NULL, NULL);
    printf("  SANs:");
    if (sans == NULL || sk_GENERAL_NAME_num(sans) == 0) {
        printf(" (none)\n");
        GENERAL_NAMES_free(sans);
        return;
    }

    int count = sk_GENERAL_NAME_num(sans);
    for (int i = 0; i < count; i++) {
        GENERAL_NAME *gn = sk_GENERAL_NAME_value(sans, i);
        printf("%s", i == 0 ? " " : ", ");
        if (gn->type == GEN_DNS) {
            const unsigned char *data = ASN1_STRING_get0_data(gn->d.dNSName);
            int len = ASN1_STRING_length(gn->d.dNSName);
            if (len < 0 || memchr(data, '\0', (size_t)len) != NULL) {
                printf("DNS:<invalid-nul>");
            } else {
                printf("DNS:%.*s", len, (const char *)data);
            }
        } else if (gn->type == GEN_IPADD) {
            const unsigned char *data = ASN1_STRING_get0_data(gn->d.iPAddress);
            int len = ASN1_STRING_length(gn->d.iPAddress);
            char ipbuf[INET6_ADDRSTRLEN];
            if (len == 4 && inet_ntop(AF_INET, data, ipbuf, sizeof(ipbuf))) {
                printf("IP:%s", ipbuf);
            } else if (len == 16 && inet_ntop(AF_INET6, data, ipbuf, sizeof(ipbuf))) {
                printf("IP:%s", ipbuf);
            } else {
                printf("IP:<invalid len=%d>", len);
            }
        } else if (gn->type == GEN_URI) {
            const unsigned char *data = ASN1_STRING_get0_data(gn->d.uniformResourceIdentifier);
            int len = ASN1_STRING_length(gn->d.uniformResourceIdentifier);
            printf("URI:%.*s", len, (const char *)data);
        } else if (gn->type == GEN_EMAIL) {
            const unsigned char *data = ASN1_STRING_get0_data(gn->d.rfc822Name);
            int len = ASN1_STRING_length(gn->d.rfc822Name);
            printf("email:%.*s", len, (const char *)data);
        } else {
            printf("other(type=%d)", gn->type);
        }
    }
    printf("\n");
    GENERAL_NAMES_free(sans);
}

static void print_validity(const X509 *leaf)
{
    const ASN1_TIME *nb = X509_get0_notBefore(leaf);
    const ASN1_TIME *na = X509_get0_notAfter(leaf);
    int tot_d = 0, tot_s = 0;
    int rem_d = 0, rem_s = 0;

    if (nb == NULL || na == NULL ||
        !ASN1_TIME_diff(&tot_d, &tot_s, nb, na) ||
        !ASN1_TIME_diff(&rem_d, &rem_s, NULL, na)) {
        printf("  Validity: unavailable\n");
        return;
    }

    double total_days = ((double)tot_d * 86400.0 + (double)tot_s) / 86400.0;
    double left_days = ((double)rem_d * 86400.0 + (double)rem_s) / 86400.0;
    printf("  Validity: %.1f days total, %.1f days left\n", total_days, left_days);
}

static void print_chain(X509 *const *certs, int count)
{
    char subj[512];
    char iss[512];
    printf("  Chain (%d certificate%s):\n", count, count == 1 ? "" : "s");
    for (int i = 0; i < count; i++) {
        format_x509_name(X509_get_subject_name(certs[i]), subj, sizeof(subj));
        format_x509_name(X509_get_issuer_name(certs[i]), iss, sizeof(iss));
        printf("    [%d] Subject: %s\n", i, subj);
        printf("        Issuer:  %s\n", iss);
    }
}

static struct check_result check_dates(X509 *const *certs, int count)
{
    struct check_result res = {true, "all certificates valid right now"};
    for (int i = 0; i < count; i++) {
        const ASN1_TIME *nb = X509_get0_notBefore(certs[i]);
        const ASN1_TIME *na = X509_get0_notAfter(certs[i]);
        int d = 0, s = 0;

        if (nb == NULL || na == NULL || !ASN1_TIME_diff(&d, &s, nb, NULL)) {
            res.ok = false;
            snprintf(res.reason, sizeof(res.reason),
                     "cert[%d] has invalid notBefore time", i);
            return res;
        }
        if (d < 0 || (d == 0 && s < 0)) {
            res.ok = false;
            snprintf(res.reason, sizeof(res.reason),
                     "cert[%d] is not yet valid", i);
            return res;
        }

        if (!ASN1_TIME_diff(&d, &s, NULL, na)) {
            res.ok = false;
            snprintf(res.reason, sizeof(res.reason),
                     "cert[%d] has invalid notAfter time", i);
            return res;
        }
        if (d < 0 || (d == 0 && s < 0)) {
            res.ok = false;
            snprintf(res.reason, sizeof(res.reason),
                     "cert[%d] is expired", i);
            return res;
        }
    }
    return res;
}

static struct check_result check_name(const X509 *leaf, const char *host)
{
    struct check_result res = {false, ""};
    GENERAL_NAMES *sans = X509_get_ext_d2i(leaf, NID_subject_alt_name, NULL, NULL);
    if (sans == NULL) {
        snprintf(res.reason, sizeof(res.reason), "no Subject Alternative Name extension");
        return res;
    }

    int dns_count = 0;
    int total = sk_GENERAL_NAME_num(sans);
    for (int i = 0; i < total; i++) {
        GENERAL_NAME *gn = sk_GENERAL_NAME_value(sans, i);
        if (gn->type != GEN_DNS)
            continue;
        dns_count++;
        const unsigned char *data = ASN1_STRING_get0_data(gn->d.dNSName);
        int len = ASN1_STRING_length(gn->d.dNSName);
        if (len <= 0 || memchr(data, '\0', (size_t)len) != NULL)
            continue;

        char *pat = malloc((size_t)len + 1);
        if (pat == NULL)
            continue;
        memcpy(pat, data, (size_t)len);
        pat[len] = '\0';

        if (match_dns_pattern(host, pat)) {
            res.ok = true;
            snprintf(res.reason, sizeof(res.reason), "matched SAN DNS:%s", pat);
            free(pat);
            GENERAL_NAMES_free(sans);
            return res;
        }
        free(pat);
    }

    GENERAL_NAMES_free(sans);
    if (dns_count == 0)
        snprintf(res.reason, sizeof(res.reason), "no DNS entries in SAN");
    else
        snprintf(res.reason, sizeof(res.reason),
                 "host '%s' does not match any DNS SAN", host);
    return res;
}

static struct check_result check_links(X509 *const *certs, int count)
{
    struct check_result res = {true, ""};
    if (count <= 1) {
        snprintf(res.reason, sizeof(res.reason),
                 "single certificate in chain (no intermediate links)");
        return res;
    }

    for (int i = 0; i < count - 1; i++) {
        const X509_NAME *issuer = X509_get_issuer_name(certs[i]);
        const X509_NAME *next_subj = X509_get_subject_name(certs[i + 1]);
        if (issuer == NULL || next_subj == NULL ||
            X509_NAME_cmp(issuer, next_subj) != 0) {
            res.ok = false;
            snprintf(res.reason, sizeof(res.reason),
                     "cert[%d] issuer does not match cert[%d] subject", i, i + 1);
            return res;
        }

        EVP_PKEY *pk = X509_get0_pubkey(certs[i + 1]);
        if (pk == NULL) {
            res.ok = false;
            snprintf(res.reason, sizeof(res.reason),
                     "cert[%d] has no readable public key", i + 1);
            return res;
        }

        int v = X509_verify(certs[i], pk);
        ERR_clear_error();
        if (v != 1) {
            res.ok = false;
            snprintf(res.reason, sizeof(res.reason),
                     "cert[%d] signature failed against cert[%d] public key",
                     i, i + 1);
            return res;
        }
    }

    snprintf(res.reason, sizeof(res.reason),
             "all %d chain link%s verified", count - 1, count - 1 == 1 ? "" : "s");
    return res;
}

static struct check_result check_root(X509 *const *certs, int count,
                                      X509_STORE *store)
{
    struct check_result res = {false, "no certificate in chain signed by a trusted root"};
    if (store == NULL) {
        snprintf(res.reason, sizeof(res.reason), "system trust store unavailable");
        return res;
    }

    for (int i = 0; i < count; i++) {
        X509_STORE_CTX *sctx = X509_STORE_CTX_new();
        if (sctx == NULL)
            continue;
        if (!X509_STORE_CTX_init(sctx, store, certs[i], NULL)) {
            X509_STORE_CTX_free(sctx);
            continue;
        }

        X509 *root = NULL;
        int found = X509_STORE_CTX_get1_issuer(&root, sctx, certs[i]);
        X509_STORE_CTX_free(sctx);

        if (found == 1 && root != NULL) {
            EVP_PKEY *pk = X509_get0_pubkey(root);
            int sig_ok = (pk != NULL) ? X509_verify(certs[i], pk) : 0;
            ERR_clear_error();
            if (sig_ok == 1) {
                char root_subj[256];
                format_x509_name(X509_get_subject_name(root), root_subj,
                                 sizeof(root_subj));
                res.ok = true;
                snprintf(res.reason, sizeof(res.reason),
                         "cert[%d] signed by trusted root (%s)", i, root_subj);
                X509_free(root);
                return res;
            }
            X509_free(root);
        } else if (root != NULL) {
            X509_free(root);
        }
    }
    ERR_clear_error();
    return res;
}

static bool inspect_and_verify(SSL *ssl, SSL_CTX *ctx, const char *host)
{
    X509 *leaf = get_peer_leaf(ssl);
    if (leaf == NULL) {
        printf("Certificate: (none received)\n");
        printf("Checks:\n");
        printf("  dates: FAIL (no certificate)\n");
        printf("  name:  FAIL (no certificate)\n");
        printf("  links: FAIL (no certificate)\n");
        printf("  root:  FAIL (no certificate)\n");
        long vr = SSL_get_verify_result(ssl);
        printf("  OpenSSL verdict: %s\n",
               vr == X509_V_OK ? "ok" : X509_verify_cert_error_string(vr));
        printf("  Overall result:  FAIL\n");
        return false;
    }

    STACK_OF(X509) *extra = SSL_get_peer_cert_chain(ssl);
    int extra_num = extra ? sk_X509_num(extra) : 0;
    int start_idx = 0;
    if (extra_num > 0 && X509_cmp(leaf, sk_X509_value(extra, 0)) == 0)
        start_idx = 1;

    int chain_len = 1 + (extra_num - start_idx);
    X509 **certs = calloc((size_t)chain_len, sizeof(X509 *));
    if (certs == NULL) {
        perror("calloc");
        X509_free(leaf);
        return false;
    }
    certs[0] = leaf;
    for (int i = start_idx; i < extra_num; i++)
        certs[1 + (i - start_idx)] = sk_X509_value(extra, i);

    printf("Certificate:\n");
    print_sans(leaf);
    print_validity(leaf);
    print_chain(certs, chain_len);

    struct check_result r_dates = check_dates(certs, chain_len);
    struct check_result r_name = check_name(leaf, host);
    struct check_result r_links = check_links(certs, chain_len);
    struct check_result r_root = check_root(certs, chain_len,
                                            SSL_CTX_get_cert_store(ctx));

    printf("Checks:\n");
    printf("  dates: %s (%s)\n", r_dates.ok ? "ok" : "FAIL", r_dates.reason);
    printf("  name:  %s (%s)\n", r_name.ok ? "ok" : "FAIL", r_name.reason);
    printf("  links: %s (%s)\n", r_links.ok ? "ok" : "FAIL", r_links.reason);
    printf("  root:  %s (%s)\n", r_root.ok ? "ok" : "FAIL", r_root.reason);

    long vr = SSL_get_verify_result(ssl);
    bool overall = r_dates.ok && r_name.ok && r_links.ok && r_root.ok;
    printf("  OpenSSL verdict: %s%s%s\n",
           vr == X509_V_OK ? "ok" : "FAIL (",
           vr == X509_V_OK ? "" : X509_verify_cert_error_string(vr),
           vr == X509_V_OK ? "" : ")");
    printf("  Overall result:  %s\n", overall ? "ok" : "FAIL");

    free(certs);
    X509_free(leaf);
    return overall;
}

static int run_target(const struct target *t, int af_family, int trials,
                      SSL_CTX *ctx)
{
    double *conn_times = calloc((size_t)trials, sizeof(double));
    double *hs_times = calloc((size_t)trials, sizeof(double));
    if (conn_times == NULL || hs_times == NULL) {
        perror("calloc");
        free(conn_times);
        free(hs_times);
        return 1;
    }

    printf("=== Target: %s (port %s) ===\n", t->host, t->port);

    SSL *last_ssl = NULL;
    bool reachable = true;

    for (int trial = 1; trial <= trials; trial++) {
        struct addrinfo hints;
        memset(&hints, 0, sizeof(hints));
        hints.ai_family = af_family;
        hints.ai_socktype = SOCK_STREAM;

        struct addrinfo *res = NULL;
        struct timespec t0, t1;

        clock_gettime(CLOCK_MONOTONIC, &t0);
        int gai_rc = getaddrinfo(t->host, t->port, &hints, &res);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double dns_ms = elapsed_ms(&t0, &t1);

        if (gai_rc != 0 || res == NULL) {
            fflush(stdout);
            fprintf(stderr, "Error resolving %s:%s (trial %d): %s\n",
                    t->host, t->port, trial, gai_strerror(gai_rc));
            if (res != NULL)
                freeaddrinfo(res);
            reachable = false;
            break;
        }

        char resolved_ip[INET6_ADDRSTRLEN];
        char peer_addr[INET6_ADDRSTRLEN + 16];
        format_sockaddr(res->ai_addr, resolved_ip, sizeof(resolved_ip), false);
        format_sockaddr(res->ai_addr, peer_addr, sizeof(peer_addr), true);

        int fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
        if (fd < 0) {
            fflush(stdout);
            fprintf(stderr, "Error creating socket for %s (%s, trial %d): %s\n",
                    t->host, peer_addr, trial, strerror(errno));
            freeaddrinfo(res);
            reachable = false;
            break;
        }

        clock_gettime(CLOCK_MONOTONIC, &t0);
        int conn_rc = connect(fd, res->ai_addr, res->ai_addrlen);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double conn_ms = elapsed_ms(&t0, &t1);

        if (conn_rc != 0) {
            fflush(stdout);
            fprintf(stderr, "Error connecting to %s (%s, trial %d): %s\n",
                    t->host, peer_addr, trial, strerror(errno));
            close(fd);
            freeaddrinfo(res);
            reachable = false;
            break;
        }

        struct sockaddr_storage local_sa, peer_sa;
        socklen_t local_len = sizeof(local_sa);
        socklen_t peer_len = sizeof(peer_sa);
        char local_str[INET6_ADDRSTRLEN + 16] = "unknown";
        char peer_str[INET6_ADDRSTRLEN + 16] = "unknown";

        if (getsockname(fd, (struct sockaddr *)&local_sa, &local_len) == 0)
            format_sockaddr((struct sockaddr *)&local_sa, local_str,
                            sizeof(local_str), true);
        if (getpeername(fd, (struct sockaddr *)&peer_sa, &peer_len) == 0)
            format_sockaddr((struct sockaddr *)&peer_sa, peer_str,
                            sizeof(peer_str), true);
        else
            format_sockaddr(res->ai_addr, peer_str, sizeof(peer_str), true);

        freeaddrinfo(res);

        SSL *ssl = SSL_new(ctx);
        if (ssl == NULL) {
            fprintf(stderr, "Error creating SSL object (trial %d)\n", trial);
            close(fd);
            reachable = false;
            break;
        }

        if (!SSL_set_fd(ssl, fd)) {
            fprintf(stderr, "Error attaching socket to SSL (trial %d)\n", trial);
            SSL_free(ssl);
            close(fd);
            reachable = false;
            break;
        }

        if (!is_ip_literal(t->host)) {
            if (!SSL_set_tlsext_host_name(ssl, t->host)) {
                fprintf(stderr, "Error setting SNI for %s (trial %d)\n",
                        t->host, trial);
                SSL_free(ssl);
                close(fd);
                reachable = false;
                break;
            }
        }

        if (!SSL_set1_host(ssl, t->host)) {
            fprintf(stderr, "Error setting expected host %s (trial %d)\n",
                    t->host, trial);
            SSL_free(ssl);
            close(fd);
            reachable = false;
            break;
        }

        ERR_clear_error();
        clock_gettime(CLOCK_MONOTONIC, &t0);
        int ssl_rc = SSL_connect(ssl);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double hs_ms = elapsed_ms(&t0, &t1);

        if (ssl_rc != 1) {
            fflush(stdout);
            fprintf(stderr, "TLS handshake failed for %s:%s (trial %d):\n",
                    t->host, t->port, trial);
            ERR_print_errors_fp(stderr);
            SSL_free(ssl);
            close(fd);
            reachable = false;
            break;
        }

        const char *ver = SSL_get_version(ssl);
        const char *cipher = SSL_get_cipher_name(ssl);
        const char *group = get_kex_group(ssl);

        SSL_shutdown(ssl);
        close(fd);

        conn_times[trial - 1] = conn_ms;
        hs_times[trial - 1] = hs_ms;

        printf("Trial %d: dns %.3f ms (%s) | connect %.3f ms (%s -> %s) | "
               "handshake %.3f ms (%s, %s, %s)\n",
               trial, dns_ms, resolved_ip, conn_ms, local_str, peer_str,
               hs_ms, ver ? ver : "unknown", cipher ? cipher : "unknown", group);

        if (trial == trials) {
            last_ssl = ssl;
        } else {
            SSL_free(ssl);
        }
    }

    int rc = 0;
    if (!reachable) {
        if (last_ssl != NULL)
            SSL_free(last_ssl);
        free(conn_times);
        free(hs_times);
        return 1;
    }

    bool checks_ok = inspect_and_verify(last_ssl, ctx, t->host);
    SSL_free(last_ssl);

    qsort(conn_times, (size_t)trials, sizeof(double), cmp_double);
    qsort(hs_times, (size_t)trials, sizeof(double), cmp_double);

    printf("Summary (%d trial%s):\n", trials, trials == 1 ? "" : "s");
    printf("  connect:   min %.3f ms, median %.3f ms\n",
           conn_times[0], compute_median(conn_times, trials));
    printf("  handshake: min %.3f ms, median %.3f ms\n",
           hs_times[0], compute_median(hs_times, trials));

    free(conn_times);
    free(hs_times);

    if (!checks_ok)
        rc = 2;
    return rc;
}

int main(int argc, char **argv)
{
    signal(SIGPIPE, SIG_IGN);

    int af_family = AF_UNSPEC;
    bool seen_4 = false;
    bool seen_6 = false;
    int trials = 1;
    int opt;

    while ((opt = getopt(argc, argv, "46n:")) != -1) {
        switch (opt) {
        case '4':
            seen_4 = true;
            af_family = AF_INET;
            break;
        case '6':
            seen_6 = true;
            af_family = AF_INET6;
            break;
        case 'n':
            if (!parse_positive_int(optarg, &trials)) {
                fprintf(stderr, "Error: invalid trial count '%s' (must be >= 1)\n",
                        optarg);
                print_usage(argv[0]);
                return 1;
            }
            break;
        default:
            print_usage(argv[0]);
            return 1;
        }
    }

    if (seen_4 && seen_6) {
        fprintf(stderr, "Error: -4 and -6 cannot be used together\n");
        print_usage(argv[0]);
        return 1;
    }

    if (optind >= argc) {
        fprintf(stderr, "Error: at least one target host[:port] is required\n");
        print_usage(argv[0]);
        return 1;
    }

    int num_targets = argc - optind;
    struct target *targets = calloc((size_t)num_targets, sizeof(*targets));
    if (targets == NULL) {
        perror("calloc");
        return 1;
    }

    for (int i = 0; i < num_targets; i++) {
        if (!parse_target(argv[optind + i], &targets[i])) {
            for (int j = 0; j < i; j++)
                free(targets[j].host);
            free(targets);
            return 1;
        }
    }

    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    if (ctx == NULL) {
        fprintf(stderr, "Error: SSL_CTX_new failed\n");
        ERR_print_errors_fp(stderr);
        for (int i = 0; i < num_targets; i++)
            free(targets[i].host);
        free(targets);
        return 1;
    }

    SSL_CTX_set_verify(ctx, SSL_VERIFY_NONE, NULL);
    SSL_CTX_set_session_cache_mode(ctx, SSL_SESS_CACHE_OFF);
    if (!SSL_CTX_set_default_verify_paths(ctx)) {
        fprintf(stderr, "Warning: failed to load default CA verify paths\n");
        ERR_clear_error();
    }

    int final_exit = 0;
    for (int i = 0; i < num_targets; i++) {
        if (i > 0)
            printf("\n");
        int trc = run_target(&targets[i], af_family, trials, ctx);
        if (trc == 1)
            final_exit = 1;
        else if (trc == 2 && final_exit == 0)
            final_exit = 2;
    }

    SSL_CTX_free(ctx);
    for (int i = 0; i < num_targets; i++)
        free(targets[i].host);
    free(targets);

    return final_exit;
}
