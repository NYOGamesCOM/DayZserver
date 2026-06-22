#include "dayz_server.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#endif

int server_query_players(int game_port, int query_port, int *players, int *max_players)
{
    if (players) {
        *players = 0;
    }
    if (max_players) {
        *max_players = 0;
    }

#ifdef _WIN32
    static int wsa_init = 0;
    if (!wsa_init) {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            return -1;
        }
        wsa_init = 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET) {
        return -1;
    }

    DWORD timeout = 1500;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof(timeout));
    setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, (const char *)&timeout, sizeof(timeout));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)query_port);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    const char req[] = "\xFF\xFF\xFF\xFFTSource Engine Query\x00";
    if (sendto(sock, req, (int)(sizeof(req) - 1), 0, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        closesocket(sock);
        return -1;
    }

    unsigned char buf[2048];
    int len = recvfrom(sock, (char *)buf, sizeof(buf), 0, NULL, NULL);
    closesocket(sock);

    if (len < 20 || buf[0] != 0xFF || buf[1] != 0xFF || buf[2] != 0xFF || buf[3] != 0xFF) {
        return -1;
    }

    /* A2S_INFO 'I' response — walk strings to player counts */
    int i = 5; /* skip header + protocol */
    for (int skip = 0; skip < 4 && i < len; skip++) {
        while (i < len && buf[i] != 0) {
            i++;
        }
        i++;
    }
    if (i + 4 >= len) {
        return -1;
    }

    i += 2; /* app id */
    if (players) {
        *players = buf[i];
    }
    if (max_players && i + 1 < len) {
        *max_players = buf[i + 1];
    }
    return 0;
#else
    (void)game_port;
    (void)query_port;
    return -1;
#endif
}
