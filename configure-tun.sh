#!/usr/bin/env bash
# Configure the IPv6 TUN interface created by tunnel64d.
# Usage: sudo ./configure-tun.sh [interface] [local_ipv6/prefix] [peer_ipv6]
set -euo pipefail

if [[ $EUID -ne 0 ]]; then
  echo "Run this script with sudo." >&2
  exit 1
fi

IFACE="${1:-tun0}"
LOCAL="${2:-fc00:1234:ffff::1/64}"
PEER="${3:-}"

ip link set "$IFACE" up
ip -6 addr replace "$LOCAL" dev "$IFACE"

if [[ -n "$PEER" ]]; then
  ip -6 route replace "$PEER/128" dev "$IFACE"
fi

echo "Configured $IFACE:"
ip -6 addr show dev "$IFACE"
ip -6 route show dev "$IFACE"
