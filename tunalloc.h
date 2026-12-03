#ifndef IFTUN_TUNALLOC_H
#define IFTUN_TUNALLOC_H
int tun_alloc(char *dev, int flags);
int tun_copy(int src_fd, int dst_fd);
#endif
