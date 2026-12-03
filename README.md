# iftun — partie 1 du tunnel IPv6-sur-IPv4

## Prérequis
Linux, GCC, Make, `/dev/net/tun` et des privilèges root (ou capacités réseau).

## Compiler
```sh
make
```
Nettoyage : `make clean`.

## Lancer
PI activé par défaut :
```sh
sudo ./test_iftun tun0
```
Désactiver l'en-tête PI :
```sh
sudo ./test_iftun tun0 --no-pi
```
Le programme crée l'interface puis attend Entrée. Pendant cette pause, lancez
le script de configuration dans un autre terminal :
```sh
sudo ./configure-tun.sh
```
Après Entrée, le programme recopie les paquets TUN sur stdout, filtrable ainsi :
```sh
sudo ./test_iftun tun0 --no-pi | hexdump -C
```

`IFF_TUN` transporte des paquets IP (niveau 3), tandis que `IFF_TAP` transporte
des trames Ethernet. `IFF_NO_PI` retire le préfixe Packet Information.
Ce programme de test effectue uniquement la recopie TUN vers stdout ; il ne
réalise pas encore l'encapsulation IPv6 dans IPv4. L'adresse et le MTU sont
à configurer via le script externe.
