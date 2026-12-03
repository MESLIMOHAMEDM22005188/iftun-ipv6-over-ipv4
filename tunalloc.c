#define _GNU_SOURCE
#include "tunalloc.h"
#include <errno.h>
#include <fcntl.h>
#include <linux/if.h>
#include <linux/if_tun.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

/* Ouvre /dev/net/tun et configure l'interface via TUNSETIFF. */
int tun_alloc(char *dev, int flags)
{
    struct ifreq ifr;
    int fd = open("/dev/net/tun", O_RDWR);
    if (fd < 0) { perror("open(/dev/net/tun)"); return -1; }

    memset(&ifr, 0, sizeof(ifr));
    ifr.ifr_flags = (short)flags;
    if (dev && dev[0]) {
        if (strlen(dev) >= IFNAMSIZ) {
            fprintf(stderr, "Nom d'interface trop long\n");
            close(fd); errno = EINVAL; return -1;
        }
        strncpy(ifr.ifr_name, dev, IFNAMSIZ - 1);
    }
    if (ioctl(fd, TUNSETIFF, (void *)&ifr) < 0) {
        perror("ioctl(TUNSETIFF)"); close(fd); return -1;
    }
    if (dev) {
        strncpy(dev, ifr.ifr_name, IFNAMSIZ - 1);
        dev[IFNAMSIZ - 1] = '\0';
    }
    return fd;
}

/* Recopie en continu les paquets (buffer 65536 octets, adapté aux paquets IP
   et au préfixe PI), avec gestion des interruptions et écritures partielles. */
int tun_copy(int src_fd, int dst_fd)
{
    unsigned char buffer[65536];
    for (;;) {
        ssize_t nr = read(src_fd, buffer, sizeof(buffer));
        if (nr == 0) return 0;
        if (nr < 0) {
            if (errno == EINTR) continue;
            perror("read"); return -1;
        }
        ssize_t off = 0;
        while (off < nr) {
            ssize_t nw = write(dst_fd, buffer + off, (size_t)(nr - off));
            if (nw < 0) {
                if (errno == EINTR) continue;
                perror("write"); return -1;
            }
            if (nw == 0) { errno = EIO; perror("write"); return -1; }
            off += nw;
        }
    }
}
