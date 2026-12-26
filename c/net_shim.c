#include "net_shim.h"

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>

static int g_wsa_ready = 0;

int32_t net_init(void) {
    if (g_wsa_ready) return 0;
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        return -1;
    }
    g_wsa_ready = 1;
    return 0;
}

uint64_t net_listen_local(uint16_t port) {
    if (net_init() != 0) return 0;
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return 0;

    u_long nonblock = 1;
    ioctlsocket(s, FIONBIO, &nonblock);

    BOOL reuse = TRUE;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuse, sizeof(reuse));

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(s, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        closesocket(s);
        return 0;
    }
    if (listen(s, 4) == SOCKET_ERROR) {
        closesocket(s);
        return 0;
    }
    return (uint64_t)(s + 1);
}

uint64_t net_accept_nb(uint64_t listen_fd) {
    if (listen_fd == 0) return 0;
    SOCKET ls = (SOCKET)(listen_fd - 1);
    SOCKET cs = accept(ls, NULL, NULL);
    if (cs == INVALID_SOCKET) return 0;
    u_long nonblock = 1;
    ioctlsocket(cs, FIONBIO, &nonblock);
    return (uint64_t)(cs + 1);
}

int32_t net_recv_nb(uint64_t fd, uint8_t* buf, uint32_t len) {
    if (fd == 0 || !buf || len == 0) return -1;
    SOCKET s = (SOCKET)(fd - 1);
    int n = recv(s, (char*)buf, (int)len, 0);
    if (n == SOCKET_ERROR) {
        int err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK) return 0;
        return -2;
    }
    if (n == 0) return -3; // closed cleanly by peer
    return (int32_t)n;
}

int32_t net_send_nb(uint64_t fd, const uint8_t* buf, uint32_t len) {
    if (fd == 0 || !buf || len == 0) return -1;
    SOCKET s = (SOCKET)(fd - 1);
    int n = send(s, (const char*)buf, (int)len, 0);
    if (n == SOCKET_ERROR) {
        int err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK) return 0;
        return -2;
    }
    return (int32_t)n;
}

void net_close(uint64_t fd) {
    if (fd != 0) {
        closesocket((SOCKET)(fd - 1));
    }
}
