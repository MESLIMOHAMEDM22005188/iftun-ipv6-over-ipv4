#define _GNU_SOURCE
#include "tunalloc.h"
#include <linux/if.h>
#include <linux/if_tun.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void usage(const char *p) {
    fprintf(stderr, "Usage: %s <interface> [--no-pi]\n", p);
}

int main(int argc, char **argv)
{
    char dev[IFNAMSIZ] = {0};
    int flags = IFF_TUN; /* PI conservé par défaut. */
    if (argc < 2 || argc > 3) { usage(argv[0]); return EXIT_FAILURE; }
    if (strlen(argv[1]) >= sizeof(dev)) {
        fprintf(stderr, "Nom d'interface trop long (max %d)\n", IFNAMSIZ-1);
        return EXIT_FAILURE;
    }
    strncpy(dev, argv[1], sizeof(dev)-1);
    if (argc == 3) {
        if (strcmp(argv[2], "--no-pi") != 0) {
            usage(argv[0]); return EXIT_FAILURE;
        }
        flags |= IFF_NO_PI;
    }

    int fd = tun_alloc(dev, flags);
    if (fd < 0) return EXIT_FAILURE;
    fprintf(stderr, "Interface TUN %s ouverte (%s).\n", dev,
            (flags & IFF_NO_PI) ? "IFF_TUN | IFF_NO_PI" : "IFF_TUN");
    fprintf(stderr, "Configurez le réseau dans un autre terminal, puis appuyez sur Entrée.\n");
    if (getchar() == EOF) {
        fprintf(stderr, "Entrée standard fermée.\n");
        close(fd); return EXIT_FAILURE;
    }
    int rc = tun_copy(fd, STDOUT_FILENO);
    close(fd);
    return rc == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
