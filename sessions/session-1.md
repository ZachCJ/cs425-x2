# Session 1

- **Date**: 2026-12-17
- **Repository State at Start**: Branch `main` (`743a9db Init`), empty working tree changes; existing empty (0-byte) files `Makefile`, `measure.sh`, `tlscheck.c`.

## Prompts & Goals

1. **Session Logging Rule**:
   > For this project keep a markdown file for each session labeled session-(session number).md
   - Clarifications: store detailed logs in `sessions/session-<N>.md`, persist the rule in `AGENTS.md`, and keep `sessions/` tracked in git.

2. **`tlscheck` & `Makefile` Planning and Implementation (`/plan`)**:
   > The command line usage of tlscheck.c is tlscheck [-4 | -6] [-n trials] host[:port] ...
   > Take one or more targets. The port defaults to 443. ...
   - Clarified plan diagram layout (linear top-to-bottom control flow) and added Onyx validation via `scp` + `ssh onyx`.
   - Approved `implementation_plan.md`.

## Key Decisions & Reasoning

- **Directory Structure & Persistence (`AGENTS.md`, `sessions/session-<N>.md`)**: Keeps the project root clean while ensuring future sessions automatically maintain detailed sequential logs tracked in git.
- **OpenSSL Version Portability (`OPENSSL_VERSION_NUMBER`)**: Local Codespaces/Ubuntu runs OpenSSL 3.0.13 (GCC 13.3.0), while `onyx.boisestate.edu` runs OpenSSL 3.5.8 (GCC 11.5.0). Guarded `SSL_get1_peer_certificate` vs `SSL_get_peer_certificate` (`>= 3.0.0`) and `SSL_get0_group_name` (`>= 3.2.0`) vs `SSL_get_negotiated_group` (`>= 3.0.0`) vs `SSL_get_server_tmp_key` (`< 3.0.0`) so builds produce zero `-Wall -Wextra` warnings on both systems.
- **Leaf Deduplication with `SSL_get_peer_cert_chain`**: Empirical testing showed that on OpenSSL TLS clients, `SSL_get_peer_cert_chain(ssl)` includes the leaf certificate at index `0`. Checking `X509_cmp(leaf, sk_X509_value(extra, 0)) == 0` avoids duplicating `[0]` in the chain array while preserving server wire order.
- **Independent Verification Checks**: Implemented `dates` (using `ASN1_TIME_diff` on every certificate in the server-sent chain), `name` (DNS SAN matching with strict single leftmost `*` label wildcard rule, ignoring CN and rejecting embedded NULs), `links` (`X509_NAME_cmp` + `X509_verify` across adjacent chain pairs), and `root` (`X509_STORE_CTX_get1_issuer` against the system trust store followed by `X509_verify`). Configured `SSL_VERIFY_NONE` + `SSL_SESS_CACHE_OFF` + `SSL_CTX_set_default_verify_paths` + `SSL_set1_host` so `SSL_get_verify_result` runs alongside our checks without aborting handshakes.
- **Error Handling & Formatting Fixes**:
  - Enlarged `struct check_result.reason` to 512 bytes to resolve GCC 13 `-Wformat-truncation` in `check_root`.
  - Flushed `stdout` before printing to `stderr` so redirected streams stay ordered.
  - Formatted IPv6 socket/connect error targets with `[addr]:port` via `format_sockaddr`.

## Changes Made

- Created [`AGENTS.md`](../AGENTS.md) with project rules for `sessions/session-<N>.md` logging.
- Created and updated [`sessions/session-1.md`](./session-1.md).
- Implemented [`Makefile`](../Makefile) (`CC = gcc`, `CFLAGS = -Wall -Wextra -O2`, `LDLIBS = -lssl -lcrypto`, `all` and `clean` targets).
- Implemented [`tlscheck.c`](../tlscheck.c) with CLI/target parsing, POSIX socket + `CLOCK_MONOTONIC` timing, OpenSSL TLS handshake & inspection, four manual certificate checks, summary min/median stats, and `0`/`1`/`2` exit status handling.
- Left [`measure.sh`](../measure.sh) untouched (0 bytes; requirements not yet specified).

## Commands & Verification

- **Local Build (`make clean && make`)**: Compiled with GCC 13.3.0 (`-Wall -Wextra -O2`) with 0 warnings and 0 errors.
- **Local CLI Error Tests**: Verified 19 invalid flag / `-n` / malformed target invocations all exit with status `1` and print stderr diagnostics.
- **Local TLS Harness (`-fsanitize=address,undefined`)**: Verified valid trusted chain (`SSL_CERT_FILE`, `-4 -n 3`, exit `0`), CN-ignored/wildcard boundary (`exit 2`), broken link DN mismatch (`exit 2`), broken link signature mismatch with matching DN (`exit 2`), expired cert (`exit 2`), IPv6 `[::1]:port` (`exit 2`), and multi-target failure + unreachable port (`exit 1` precedence) with zero ASan/UBSan errors.
- **Onyx Remote Build & Live Validation (`scp` + `ssh onyx`)**:
  - Built cleanly with GCC 11.5.0 / OpenSSL 3.5.8 (`-Wall -Wextra -O2`, 0 warnings).
  - `-n 3 example.com` -> `EXIT=0` (all 4 checks `ok`, OpenSSL `ok`).
  - `-4 example.com` -> `EXIT=0`.
  - `-6 example.com` -> `EXIT=1` (`Network is unreachable` on Onyx IPv6).
  - `www.github.com` -> `EXIT=0`.
  - `example.com nonexistent.invalid` -> continues to next target, `EXIT=1`.
  - `expired.badssl.com` (`dates: FAIL`, `EXIT=2`), `wrong.host.badssl.com` (`name: FAIL`, `EXIT=2`), `self-signed.badssl.com` (`root: FAIL`, `EXIT=2`), `untrusted-root.badssl.com` (`root: FAIL`, `EXIT=2`), `incomplete-chain.badssl.com` (`root: FAIL`, `EXIT=2`).
  - `example.com wrong.host.badssl.com` -> `EXIT=2`.
  - Removed temporary `/tmp/tlscheck_val` directory on Onyx after testing.

## Open Items / Next Steps

- Implement `measure.sh` once measurement targets/requirements are specified.
- Review and commit `AGENTS.md`, `Makefile`, `tlscheck.c`, and `sessions/session-1.md` when ready.
