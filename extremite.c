#define _POSIX_C_SOURCE 200809L
#include "extremite.h"

#include <errno.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int make_socket(const char *host, const char *port, int passive)
{
    struct addrinfo hints, *res = NULL, *it;
    int fd = -1, rc, yes = 1;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = passive ? AI_PASSIVE : 0;

    rc = getaddrinfo((host && host[0]) ? host : NULL, port, &hints, &res);
    if (rc != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rc));
        return -1;
    }

    for (it = res; it != NULL; it = it->ai_next) {
        fd = socket(it->ai_family, it->ai_socktype, it->ai_protocol);
        if (fd < 0) continue;

        if (passive) {
            (void)setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
            if (bind(fd, it->ai_addr, it->ai_addrlen) == 0 &&
                listen(fd, 1) == 0) break;
        } else {
            if (connect(fd, it->ai_addr, it->ai_addrlen) == 0) break;
        }
        close(fd);
        fd = -1;
    }

    freeaddrinfo(res);
    if (fd < 0) perror(passive ? "bind/listen" : "connect");
    return fd;
}

int ext_in(const char *remote_ip, const char *remote_port)
{
    return make_socket(remote_ip, remote_port, 0);
}

int ext_out(const char *local_ip, const char *local_port)
{
    int listener = make_socket(local_ip, local_port, 1);
    int conn;

    if (listener < 0) return -1;
    fprintf(stderr, "tunnel64d: waiting for TCP connection on %s:%s\n",
            (local_ip && local_ip[0]) ? local_ip : "*", local_port);
    do {
        conn = accept(listener, NULL, NULL);
    } while (conn < 0 && errno == EINTR);

    if (conn < 0) perror("accept");
    close(listener);
    return conn;
}
