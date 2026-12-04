#define _POSIX_C_SOURCE 200809L
#include "tunalloc.h"
#include "extremite.h"

#include <arpa/inet.h>
#include <errno.h>
#include <linux/if.h>
#include <linux/if_tun.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_PACKET 65535
#define CONFIG_LINE 512

struct config {
    char tun[IFNAMSIZ];
    char inip[128];
    char inport[16];
    char outip[128];
    char outport[16];
    char options[32];
};

static void usage(const char *p)
{
    fprintf(stderr, "Usage: sudo %s <config-file>\n", p);
    fprintf(stderr, "Config options: tun=tun0, inip=, inport=123, "
                    "outip=, outport=123, options=listen|connect\n");
}

static void trim(char *s)
{
    size_t n = strlen(s);
    while (n && (s[n-1] == '\n' || s[n-1] == '\r' || s[n-1] == ' ' || s[n-1] == '\t'))
        s[--n] = '\0';
    char *p = s;
    while (*p == ' ' || *p == '\t') p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
}

static int read_config(const char *path, struct config *cfg)
{
    FILE *f = fopen(path, "r");
    char line[CONFIG_LINE];
    if (!f) { perror("fopen config"); return -1; }

    memset(cfg, 0, sizeof(*cfg));
    snprintf(cfg->tun, sizeof(cfg->tun), "tun0");
    snprintf(cfg->inport, sizeof(cfg->inport), "123");
    snprintf(cfg->outport, sizeof(cfg->outport), "123");

    while (fgets(line, sizeof(line), f)) {
        char *eq, *key, *value;
        trim(line);
        if (!line[0] || line[0] == '#') continue;
        eq = strchr(line, '=');
        if (!eq) {
            fprintf(stderr, "Config line ignored (expected key=value): %s\n", line);
            continue;
        }
        *eq = '\0';
        key = line;
        value = eq + 1;
        trim(key); trim(value);

        if (strcmp(key, "tun") == 0) snprintf(cfg->tun, sizeof(cfg->tun), "%s", value);
        else if (strcmp(key, "inip") == 0) snprintf(cfg->inip, sizeof(cfg->inip), "%s", value);
        else if (strcmp(key, "inport") == 0) snprintf(cfg->inport, sizeof(cfg->inport), "%s", value);
        else if (strcmp(key, "outip") == 0) snprintf(cfg->outip, sizeof(cfg->outip), "%s", value);
        else if (strcmp(key, "outport") == 0) snprintf(cfg->outport, sizeof(cfg->outport), "%s", value);
        else if (strcmp(key, "options") == 0) snprintf(cfg->options, sizeof(cfg->options), "%s", value);
        else fprintf(stderr, "Unknown config key: %s\n", key);
    }
    fclose(f);

    if (strcmp(cfg->options, "listen") != 0 && strcmp(cfg->options, "connect") != 0) {
        fprintf(stderr, "options must be listen or connect\n");
        return -1;
    }
    if (!cfg->inport[0] || !cfg->outport[0]) {
        fprintf(stderr, "inport/outport must not be empty\n");
        return -1;
    }
    if (strcmp(cfg->options, "connect") == 0 && !cfg->outip[0]) {
        fprintf(stderr, "outip is required with options=connect\n");
        return -1;
    }
    return 0;
}

static int write_all(int fd, const unsigned char *buf, size_t len)
{
    size_t off = 0;
    while (off < len) {
        ssize_t n = write(fd, buf + off, len - off);
        if (n < 0) { if (errno == EINTR) continue; return -1; }
        if (n == 0) { errno = EPIPE; return -1; }
        off += (size_t)n;
    }
    return 0;
}

static int send_frame(int sock, const unsigned char *packet, size_t len)
{
    uint16_t netlen;
    unsigned char header[2];
    size_t off = 0;

    if (len == 0 || len > MAX_PACKET) { errno = EMSGSIZE; return -1; }
    netlen = htons((uint16_t)len);
    memcpy(header, &netlen, sizeof(header));

    while (off < sizeof(header)) {
        ssize_t n = send(sock, header + off, sizeof(header) - off, 0);
        if (n < 0) { if (errno == EINTR) continue; return -1; }
        if (n == 0) { errno = EPIPE; return -1; }
        off += (size_t)n;
    }
    off = 0;
    while (off < len) {
        ssize_t n = send(sock, packet + off, len - off, 0);
        if (n < 0) { if (errno == EINTR) continue; return -1; }
        if (n == 0) { errno = EPIPE; return -1; }
        off += (size_t)n;
    }
    return 0;
}

static int recv_exact(int sock, unsigned char *buf, size_t len)
{
    size_t off = 0;
    while (off < len) {
        ssize_t n = recv(sock, buf + off, len - off, 0);
        if (n == 0) return 0; /* orderly shutdown */
        if (n < 0) { if (errno == EINTR) continue; return -1; }
        off += (size_t)n;
    }
    return 1;
}

/* Receives a length-prefixed IPv6 packet and injects it into TUN. */
static int receive_frame(int sock, int tun_fd)
{
    unsigned char header[2], packet[MAX_PACKET];
    uint16_t netlen, len;
    int rc = recv_exact(sock, header, sizeof(header));
    if (rc <= 0) return rc;

    memcpy(&netlen, header, sizeof(netlen));
    len = ntohs(netlen);
    if (len == 0 || len > MAX_PACKET) { errno = EMSGSIZE; return -1; }

    rc = recv_exact(sock, packet, len);
    if (rc <= 0) return rc;
    if (write_all(tun_fd, packet, len) < 0) { perror("write TUN"); return -1; }
    return 1;
}

static int bridge(int tun_fd, int sock)
{
    unsigned char packet[MAX_PACKET];
    struct pollfd fds[2];

    fds[0].fd = tun_fd; fds[0].events = POLLIN;
    fds[1].fd = sock;   fds[1].events = POLLIN;

    fprintf(stderr, "tunnel64d: tunnel active (bidirectional, framed TCP)\n");
    for (;;) {
        int rc = poll(fds, 2, -1);
        if (rc < 0) { if (errno == EINTR) continue; perror("poll"); return -1; }

        if (fds[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
            fprintf(stderr, "TUN descriptor closed/error\n"); return -1;
        }
        if (fds[1].revents & (POLLERR | POLLHUP | POLLNVAL)) {
            fprintf(stderr, "TCP connection closed/error\n"); return -1;
        }

        if (fds[0].revents & POLLIN) {
            ssize_t n = read(tun_fd, packet, sizeof(packet));
            if (n < 0) { if (errno == EINTR) continue; perror("read TUN"); return -1; }
            if (n == 0) { fprintf(stderr, "TUN EOF\n"); return 0; }
            if (send_frame(sock, packet, (size_t)n) < 0) { perror("send frame"); return -1; }
        }
        if (fds[1].revents & POLLIN) {
            int r = receive_frame(sock, tun_fd);
            if (r == 0) { fprintf(stderr, "Remote endpoint disconnected\n"); return 0; }
            if (r < 0) { perror("receive frame"); return -1; }
        }
    }
}

int main(int argc, char **argv)
{
    struct config cfg;
    int tun_fd, sock;
    char dev[IFNAMSIZ];

    if (argc != 2) { usage(argv[0]); return EXIT_FAILURE; }
    if (read_config(argv[1], &cfg) < 0) return EXIT_FAILURE;

    strncpy(dev, cfg.tun, sizeof(dev) - 1);
    dev[sizeof(dev) - 1] = '\0';
    tun_fd = tun_alloc(dev, IFF_TUN | IFF_NO_PI);
    if (tun_fd < 0) return EXIT_FAILURE;
    fprintf(stderr, "tunnel64d: TUN interface %s created. Configure it before traffic.\n", dev);

    if (strcmp(cfg.options, "listen") == 0)
        sock = ext_out(cfg.inip, cfg.inport);
    else
        sock = ext_in(cfg.outip, cfg.outport);

    if (sock < 0) { close(tun_fd); return EXIT_FAILURE; }
    int result = bridge(tun_fd, sock);
    close(sock);
    close(tun_fd);
    return result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
