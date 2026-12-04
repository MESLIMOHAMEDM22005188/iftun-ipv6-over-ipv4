# iftun — partie 1 du tunnel IPv6-sur-IPv4

## Prérequis
Linux, GCC, Make, `/dev/net/tun` et des privilèges root (ou capacités réseau).

## Compiler
```sh
make
```
Nettoyage : `make clean`.

## Lancer
```sh
sudo ./test_iftun tun0
```
```sh
sudo ./test_iftun tun0 --no-pi
```
```sh
sudo ./configure-tun.sh
```
```sh
sudo ./test_iftun tun0 --no-pi | hexdump -C
```

`IFF_TUN` transporte des paquets IP (niveau 3), tandis que `IFF_TAP` transporte
des trames Ethernet. `IFF_NO_PI` retire le préfixe Packet Information.
