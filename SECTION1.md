# Section 1 — Configuration réseau des VM

Le script `configure-section1.sh` applique les adresses du tableau du sujet. Il ne crée pas les VM ni leurs interfaces virtuelles : celles-ci doivent déjà exister et être reliées aux bons réseaux (Vagrant/VirtualBox et configuration du TP précédent).

## Plan d'adressage

| VM | Interface 1 | Interface 2 |
|---|---|---|
| VM1 | IPv4 `172.16.2.131/28` | IPv6 `fc00:1234:3::1/64` |
| VM2 | IPv4 `172.16.2.132/28` | IPv4 `172.16.2.162/28` |
| VM3 | IPv4 `172.16.2.163/28` | IPv6 `fc00:1234:4::3/64` |
| VM1-6 | IPv6 `fc00:1234:3::16/64` | SLAAC sur LAN1-6 |
| VM2-6 | IPv6 `fc00:1234:1::26/64` | IPv6 `fc00:1234:2::26/64` |
| VM3-6 | IPv6 `fc00:1234:4::36/64` | SLAAC sur LAN2-6 |

Les deux réseaux IPv4 sont `172.16.2.128/28` et `172.16.2.160/28`. Les réseaux IPv6 sont `fc00:1234:3::/64`, `fc00:1234:4::/64`, `fc00:1234:1::/64` et `fc00:1234:2::/64`.

## Exécution

Rendre le script exécutable :

```bash
chmod +x configure-section1.sh
```

Lancer sur chaque VM en remplaçant les noms d'interfaces par ceux de votre machine (à repérer avec `ip -br link`) :

```bash
sudo ./configure-section1.sh VM1 enp0s8 enp0s9
sudo ./configure-section1.sh VM2 enp0s8 enp0s9
sudo ./configure-section1.sh VM3 enp0s8 enp0s9
sudo ./configure-section1.sh VM1-6 enp0s8 enp0s9
sudo ./configure-section1.sh VM2-6 enp0s8 enp0s9
sudo ./configure-section1.sh VM3-6 enp0s8 enp0s9
```

Les exemples `enp0s8` et `enp0s9` sont illustratifs : vérifiez la correspondance avec les réseaux attachés à chaque VM avant de lancer les commandes.

## Vérifications

Sur chacune des VM :

```bash
ip -br addr
ip route
ip -6 route
```

Tests de base à réaliser selon les liaisons effectivement prévues dans la topologie :

- Depuis VM1, ping IPv4 VM2 : `ping -c 4 172.16.2.132`
- Depuis VM2, ping IPv4 VM3 : `ping -c 4 172.16.2.163`
- Sur les LAN IPv6, tester les adresses IPv6 voisines avec `ping -6`.

Attention : le script configure les adresses et active le forwarding sur VM2 (IPv4) et VM2-6 (IPv6). Les routes supplémentaires ou annonces SLAAC nécessaires dépendent de la configuration Vagrant/Salt du TP précédent. Vérifiez le sujet et la topologie réelle avant de considérer la section comme validée.
