# iftun — tunnel IPv6 sur TCP/IPv4

Projet de TP Réseaux IPv6/IPv4 : mise en place d'une interface TUN et d'un tunnel TCP bidirectionnel entre deux extrémités.

## Contenu

- `tunalloc.c/.h` : création d'une interface TUN et copie générique de données.
- `test_iftun.c` : programme de test TUN pour la première partie.
- `extremite.c/.h` : fonctions de connexion TCP (`ext_in`) et d'écoute/acceptation (`ext_out`).
- `tunnel64d.c` : daemon de tunnel bidirectionnel.
- `configure-tun.sh` : configuration IPv6 de l'interface TUN.
- `configure-section1.sh` et `SECTION1.md` : configuration/documentation du plan réseau des VM.

## Prérequis

Linux, GCC, Make, `/dev/net/tun`, privilèges root. Les deux endpoints doivent pouvoir se joindre en IPv4 sur TCP port 123.

## Compilation

```sh
make
```

Nettoyage : `make clean`.

## Test de l'interface TUN seule

```sh
sudo ./test_iftun tun0
sudo ./test_iftun tun0 --no-pi
sudo ./test_iftun tun0 --no-pi | hexdump -C
``

Le mode `IFF_NO_PI` supprime le préfixe Packet Information. Le daemon utilise ce mode pour que les données lues sur TUN soient des paquets IP bruts.

## Lancer le tunnel

Le fichier de configuration accepte les clés `tun`, `inip`, `inport`, `outip`, `outport`, `options`. `options` est `listen` ou `connect`.

### Endpoint serveur (exemple sur VM3)

Créer `vm3.conf` :

```ini
tun=tun0
inip=172.16.2.163
inport=123
options=listen
outip=
outport=123
```

Sur VM3, lancer :

```sh
sudo ./tunnel64d vm3.conf
```

### Endpoint client (exemple sur VM1)

Créer `vm1.conf` :

```ini
tun=tun0
inip=172.16.2.131
inport=123
options=connect
outip=172.16.2.163
outport=123
```

Sur VM1, lancer :

```sh
sudo ./tunnel64d vm1.conf
```

Le serveur attend une connexion. Le client initie la connexion TCP. Un seul client est accepté par lancement ; relancer le serveur pour un nouveau test.

## Configurer les interfaces TUN

Après le démarrage de `tunnel64d`, dans un autre terminal sur chaque endpoint :

VM1 :
```sh
sudo ./configure-tun.sh tun0 fc00:1234:ffff::1/64 fc00:1234:ffff::2
sudo ip -6 route replace fc00:1234:4::/64 dev tun0
```

VM3 :
```sh
sudo ./configure-tun.sh tun0 fc00:1234:ffff::2/64 fc00:1234:ffff::1
sudo ip -6 route replace fc00:1234:3::/64 dev tun0
```

Pour tester uniquement la liaison tunnel entre les deux endpoints :
```sh
ping -6 -c 4 fc00:1234:ffff::2   # depuis VM1
ping -6 -c 4 fc00:1234:ffff::1   # depuis VM3
``

Pour le test de bout en bout entre VM1-6 et VM3-6, les routes vers les LAN distants doivent être installées sur les routeurs IPv6 VM1/VM3 et le forwarding IPv6 doit être activé. Vérifier la topologie du TP et les routes avant le test.

## Framing TCP

TCP est un flux d'octets, pas un protocole à frontières de paquets. Le daemon préfixe donc chaque paquet IP par sa longueur sur 2 octets (ordre réseau), puis transmet le paquet. Le côté réception lit exactement la longueur annoncée avant d'écrire le paquet sur TUN.

## Tests et état

La compilation est à effectuer dans l'environnement Linux/VM du TP. Le code présent dans le dépôt n'a pas été exécuté dans les VM depuis cette modification ; les tests de connectivité et les tests de charge (`nc`, `iperf3`) restent à réaliser et à documenter.
