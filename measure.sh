#!/usr/bin/env bash
#
# measure.sh - Run TLS handshake, RIPEstat, download, and route measurements
#              from a specified vantage point (laptop | onyx | codespace).

# Unified target list: "roles|label|hostname"
# Roles (comma-separated): handshake, badssl, download, route
TARGETS=(
    "handshake|boise-state|www.boisestate.edu"
    "handshake|example|example.com"
    "handshake,download,route|utah|mirrors.xmission.com"
    "handshake|berkeley|mirrors.ocf.berkeley.edu"
    "handshake|rit|mirrors.rit.edu"
    "handshake|germany|ftp.fau.de"
    "handshake,download,route|japan|ftp.jaist.ac.jp"
    "badssl|expired|expired.badssl.com"
    "badssl|wrong-host|wrong.host.badssl.com"
    "badssl|self-signed|self-signed.badssl.com"
    "badssl|untrusted-root|untrusted-root.badssl.com"
    "badssl|revoked|revoked.badssl.com"
)

DOWNLOAD_PATH="/debian/dists/trixie/main/binary-amd64/Packages.gz"

usage() {
    echo "Usage: $0 <laptop | onyx | codespace>" >&2
}

utc_hms() {
    date -u +%H:%M:%S
}

has_role() {
    local roles="$1"
    local wanted="$2"
    [[ ",${roles}," == *",${wanted},"* ]]
}

extract_asns() {
    local json="$1"
    if command -v python3 >/dev/null 2>&1; then
        python3 -c '
import json, sys
try:
    data = json.load(sys.stdin)
    for asn in data.get("data", {}).get("asns", []):
        s = str(asn).strip()
        if s.upper().startswith("AS"):
            s = s[2:]
        if s:
            print(s)
except Exception:
    pass
' <<< "$json"
    elif command -v jq >/dev/null 2>&1; then
        jq -r '.data.asns[]? // empty' <<< "$json" | sed 's/^[Aa][Ss]//'
    else
        printf '%s\n' "$json" | grep -oE '"asns"[[:space:]]*:[[:space:]]*\[[^]]*\]' \
            | grep -oE '[0-9]+' || true
    fi
}

print_neighbors() {
    if command -v ip >/dev/null 2>&1; then
        ip neigh 2>&1 || echo "ip neigh exited with status $?"
    elif command -v arp >/dev/null 2>&1; then
        arp -a 2>&1 || echo "arp -a exited with status $?"
    else
        echo "Note: neither ip nor arp is available to show neighbor table."
    fi
}

print_header() {
    local vantage="$1"
    printf '=== x2 measure.sh  vantage=%s ===\n' "$vantage"
    printf 'date      %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    printf 'hostname  %s\n' "$(hostname 2>/dev/null || echo unknown)"
    printf 'uname     %s\n' "$(uname -a 2>/dev/null || echo unknown)"
    printf 'commit    %s\n' "$(git rev-parse --short HEAD 2>/dev/null || echo unknown)"
    printf 'openssl   %s\n' "$(openssl version 2>/dev/null || echo unavailable)"
    printf 'curl      %s\n' "$(curl --version 2>/dev/null | head -n 1 || echo unavailable)"

    echo "--- ip -4 addr ---"
    if command -v ip >/dev/null 2>&1; then
        ip -4 addr 2>&1 || true
    elif command -v ifconfig >/dev/null 2>&1; then
        ifconfig 2>&1 || true
    else
        echo "Note: ip command not available."
    fi

    echo "--- ip route ---"
    if command -v ip >/dev/null 2>&1; then
        ip route 2>&1 || true
    elif command -v netstat >/dev/null 2>&1; then
        netstat -rn 2>&1 || true
    else
        echo "Note: ip command not available."
    fi

    echo "--- ip neigh ---"
    print_neighbors
    echo
}

query_ripestat_for_ip() {
    local ip="$1"
    local label_note="$2"
    printf '=== who owns %s  %s ===\n' "$ip" "$(utc_hms)"
    if [[ -n "$label_note" ]]; then
        printf '# %s\n' "$label_note"
    fi

    local net_json rc
    net_json=$(curl -fsS --max-time 20 "https://stat.ripe.net/data/network-info/data.json?resource=${ip}")
    rc=$?
    if [[ $rc -ne 0 ]]; then
        printf 'Error fetching network-info for %s (curl exit %d)\n' "$ip" "$rc"
        return
    fi
    printf '%s\n' "$net_json"

    local asn as_json
    while IFS= read -r asn; do
        [[ -z "$asn" ]] && continue
        printf '# AS%s overview\n' "$asn"
        as_json=$(curl -fsS --max-time 20 "https://stat.ripe.net/data/as-overview/data.json?resource=AS${asn}")
        rc=$?
        if [[ $rc -ne 0 ]]; then
            printf 'Error fetching as-overview for AS%s (curl exit %d)\n' "$asn" "$rc"
        else
            printf '%s\n' "$as_json"
        fi
    done < <(extract_asns "$net_json")
}

run_measurements() {
    local vantage="$1"
    local failed_count=0
    SECONDS=0

    print_header "$vantage"

    # 1. Public address
    printf '=== public address  %s ===\n' "$(utc_hms)"
    local pub_ip rc
    pub_ip=$(curl -4 -fsS --max-time 15 https://checkip.amazonaws.com/ | tr -d '[:space:]')
    rc=$?
    if [[ $rc -ne 0 || -z "$pub_ip" ]]; then
        printf 'Error fetching public IP (curl exit %d)\n' "$rc"
        pub_ip=""
    else
        printf '%s\n' "$pub_ip"
    fi
    echo

    # 2. Who owns it (public address + every handshake target)
    if [[ -n "$pub_ip" ]]; then
        query_ripestat_for_ip "$pub_ip" "vantage=${vantage} public address"
    else
        printf '=== who owns public-address  %s ===\n' "$(utc_hms)"
        echo "Skipped: public address unavailable."
    fi

    local entry roles label host tls_out target_ip
    for entry in "${TARGETS[@]}"; do
        IFS='|' read -r roles label host <<< "$entry"
        has_role "$roles" "handshake" || continue

        tls_out=$(./tlscheck -4 "$host" 2>&1)
        rc=$?
        target_ip=$(printf '%s\n' "$tls_out" | sed -n 's/^Trial 1: dns [^ ]* ms (\([0-9.]*\)).*/\1/p' | head -n 1)
        if [[ -z "$target_ip" ]]; then
            printf '=== who owns %s  %s ===\n' "$host" "$(utc_hms)"
            printf 'Could not resolve IPv4 for %s (%s), tlscheck exit %d\n' "$label" "$host" "$rc"
            printf '%s\n' "$tls_out"
            continue
        fi
        query_ripestat_for_ip "$target_ip" "target=${label} (${host})"
    done
    echo

    # 3. Handshakes (tlscheck -4 -n 5)
    for entry in "${TARGETS[@]}"; do
        IFS='|' read -r roles label host <<< "$entry"
        has_role "$roles" "handshake" || continue

        printf '=== handshake %s  %s ===\n' "$label" "$(utc_hms)"
        ./tlscheck -4 -n 5 "$host"
        rc=$?
        printf 'exit_status=%d\n' "$rc"
        if [[ $rc -ne 0 ]]; then
            ((failed_count++))
        fi
    done
    echo

    # 4. Bad certificates (retry once on exit 1; excluded from failed_count)
    for entry in "${TARGETS[@]}"; do
        IFS='|' read -r roles label host <<< "$entry"
        has_role "$roles" "badssl" || continue

        printf '=== bad certificate %s  %s ===\n' "$label" "$(utc_hms)"
        ./tlscheck -4 "$host"
        rc=$?
        printf 'exit_status=%d\n' "$rc"
        if [[ $rc -eq 1 ]]; then
            echo "Note: tlscheck exited with status 1 (possible connection drop); retrying once..."
            ./tlscheck -4 "$host"
            rc=$?
            printf 'retry_exit_status=%d\n' "$rc"
        fi
    done
    echo

    # 5. Downloads (Packages.gz from Utah and Japan, twice each)
    for entry in "${TARGETS[@]}"; do
        IFS='|' read -r roles label host <<< "$entry"
        has_role "$roles" "download" || continue

        printf '=== download %s  %s ===\n' "$label" "$(utc_hms)"
        local target_failed=0 trial curl_out http_code
        for trial in 1 2; do
            curl_out=$(curl -4 -sS -o /dev/null --connect-timeout 20 \
                -w "trial=${trial} http_code=%{http_code} size_bytes=%{size_download} speed_bps=%{speed_download} tuple=%{local_ip}:%{local_port}->%{remote_ip}:%{remote_port} time_namelookup=%{time_namelookup} time_connect=%{time_connect} time_appconnect=%{time_appconnect} time_starttransfer=%{time_starttransfer} time_total=%{time_total}" \
                "https://${host}${DOWNLOAD_PATH}" 2>&1)
            rc=$?
            http_code=$(printf '%s\n' "$curl_out" | sed -n 's/.*http_code=\([0-9]*\).*/\1/p')
            printf '%s exit_status=%d\n' "$curl_out" "$rc"
            if [[ $rc -ne 0 || "$http_code" != "200" ]]; then
                target_failed=1
            fi
        done
        if [[ $target_failed -ne 0 ]]; then
            ((failed_count++))
        fi
    done
    echo

    # 6. Route (mtr to Utah and Japan)
    for entry in "${TARGETS[@]}"; do
        IFS='|' read -r roles label host <<< "$entry"
        has_role "$roles" "route" || continue

        printf '=== route %s  %s ===\n' "$host" "$(utc_hms)"
        if ! command -v mtr >/dev/null 2>&1; then
            echo "Note: mtr is not installed on this host (or requires sudo/root); skipping."
            continue
        fi
        mtr -n -z -T -P 443 -r -c 3 "$host"
        rc=$?
        if [[ $rc -ne 0 ]]; then
            printf 'Note: mtr exited with status %d (TCP mtr often requires sudo or CAP_NET_RAW on laptop/Codespace); continuing.\n' "$rc"
        fi
    done
    echo

    # 7. Neighbors again
    printf '=== neighbors  %s ===\n' "$(utc_hms)"
    print_neighbors
    echo

    printf '=== done in %d s, %d failed ===\n' "$SECONDS" "$failed_count"
    return 0
}

if [[ $# -ne 1 ]]; then
    usage
    exit 1
fi

VANTAGE="$1"
case "$VANTAGE" in
    laptop|onyx|codespace) ;;
    *)
        usage
        exit 1
        ;;
esac

# Build first so a failed build stops immediately and never runs a stale binary.
if ! make; then
    echo "Error: build failed; aborting measurements." >&2
    exit 1
fi

OUT_FILE="measurements-${VANTAGE}.txt"
run_measurements "$VANTAGE" 2>&1 | tee "$OUT_FILE"
exit "${PIPESTATUS[0]}"
