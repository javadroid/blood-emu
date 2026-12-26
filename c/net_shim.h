#ifndef NET_SHIM_H
#define NET_SHIM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int32_t net_init(void);
uint64_t net_listen_local(uint16_t port);
uint64_t net_accept_nb(uint64_t listen_fd);
int32_t net_recv_nb(uint64_t fd, uint8_t* buf, uint32_t len);
int32_t net_send_nb(uint64_t fd, const uint8_t* buf, uint32_t len);
void net_close(uint64_t fd);

#ifdef __cplusplus
}
#endif

#endif
