#!/usr/bin/env bash
# Configuration réseau - Section 1 du TP IPv6 sur IPv4
# Usage:
#   sudo ./configure-section1.sh VM1 IF_IPV4 IF_IPV6
#   sudo ./configure-section1.sh VM2 IF_IPV4_LAN1 IF_IPV4_LAN2
#   sudo ./configure-section1.sh VM3 IF_IPV4 IF_IPV6
#   sudo ./configure-section1.sh VM1-6 IF_IPV6_LAN3 IF_IPV6_LAN1
#   sudo ./configure-section1.sh VM2-6 IF_IPV6_LAN1 IF_IPV6_LAN2
#   sudo ./configure-section1.sh VM3-6 IF_IPV6_LAN4 IF_IPV6_LAN2

set -euo pipefail

if [[ $EUID -ne 0 ]]; then
  echo "Erreur : lancez ce script avec sudo." >&2
  exit 1
fi

if [[ $# -ne 3 ]]; then
  echo "Usage: sudo $0 VM IFACE1 IFACE2" >&2
  exit 1
fi

VM="$1"
IF1="$2"
IF2="$3"

check_iface() {
  ip link show "$1" >/dev/null 2>&1 || {
    echo "Interface inexistante : $1" >&2
    exit 1
  }
  ip link set "$1" up
}

set_ipv4() {
  local iface="$1" address="$2"
  check_iface "$iface"
  ip addr replace "$address/28" dev "$iface"
}

set_ipv6() {
  local iface="$1" address="$2"
  check_iface "$iface"
  ip -6 addr replace "$address/64" dev "$iface"
}

enable_ipv4_forwarding() {
  sysctl -w net.ipv4.ip_forward=1
}

enable_ipv6_forwarding() {
  sysctl -w net.ipv6.conf.all.forwarding=1
  sysctl -w net.ipv6.conf.default.forwarding=1
}

enable_slaac() {
  local iface="$1"
  check_iface "$iface"
  # Autoriser les annonces de routeur et l'auto-configuration IPv6.
  sysctl -w "net.ipv6.conf.$iface.accept_ra=2"
  sysctl -w "net.ipv6.conf.$iface.autoconf=1"
}

case "$VM" in
  VM1)
    # IPv4 LAN 172.16.2.128/28 ; IPv6 LAN fc00:1234:3::/64
    set_ipv4 "$IF1" "172.16.2.131"
    set_ipv6 "$IF2" "fc00:1234:3::1"
    ;;
  VM2)
    # Routeur IPv4 entre les deux sous-réseaux.
    set_ipv4 "$IF1" "172.16.2.132"
    set_ipv4 "$IF2" "172.16.2.162"
    enable_ipv4_forwarding
    ;;
  VM3)
    # IPv4 LAN 172.16.2.160/28 ; IPv6 LAN fc00:1234:4::/64
    set_ipv4 "$IF1" "172.16.2.163"
    set_ipv6 "$IF2" "fc00:1234:4::3"
    ;;
  VM1-6)
    # Adresse fixe dans LAN3-6, SLAAC dans LAN1-6.
    set_ipv6 "$IF1" "fc00:1234:3::16"
    enable_slaac "$IF2"
    ;;
  VM2-6)
    # Routeur IPv6 entre LAN1-6 et LAN2-6.
    set_ipv6 "$IF1" "fc00:1234:1::26"
    set_ipv6 "$IF2" "fc00:1234:2::26"
    enable_ipv6_forwarding
    ;;
  VM3-6)
    # Adresse fixe dans LAN4-6, SLAAC dans LAN2-6.
    set_ipv6 "$IF1" "fc00:1234:4::36"
    enable_slaac "$IF2"
    ;;
  *)
    echo "VM inconnue : $VM (valeurs : VM1, VM2, VM3, VM1-6, VM2-6, VM3-6)" >&2
    exit 1
    ;;
esac

echo "Configuration appliquée pour $VM."
echo "--- ip addr ---"
ip addr
echo "--- ip route ---"
ip route
echo "--- ip -6 route ---"
ip -6 route
