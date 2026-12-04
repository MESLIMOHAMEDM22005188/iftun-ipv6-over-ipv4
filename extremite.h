#ifndef EXTREMITE_H
#define EXTREMITE_H

/* TCP endpoint helpers. ext_in connects to a remote endpoint;
 * ext_out listens locally and accepts one connection. */
int ext_in(const char *remote_ip, const char *remote_port);
int ext_out(const char *local_ip, const char *local_port);

#endif
