#include "dayz_server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <wininet.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "wininet.lib")

static bool net_ip_is_virtual(const char *ip)
{
    if (strncmp(ip, "169.254.", 8) == 0) {
        return true;
    }
    if (strncmp(ip, "127.", 4) == 0) {
        return true;
    }
    if (strncmp(ip, "172.", 4) == 0) {
        int second = atoi(ip + 4);
        if (second >= 16 && second <= 31) {
            return true;
        }
    }
    return false;
}

static int net_ip_preference(const char *ip)
{
    if (strncmp(ip, "192.168.", 8) == 0) {
        return 3;
    }
    if (strncmp(ip, "10.", 3) == 0) {
        return 2;
    }
    return 1;
}
#endif

int net_get_local_ip(char *out, size_t out_size)
{
    out[0] = '\0';
#ifdef _WIN32
    ULONG size = 15000;
    PIP_ADAPTER_ADDRESSES addrs = (PIP_ADAPTER_ADDRESSES)malloc(size);
    if (!addrs) {
        strncpy(out, "127.0.0.1", out_size - 1);
        return 0;
    }

    if (GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER,
                             NULL, addrs, &size) != NO_ERROR) {
        free(addrs);
        strncpy(out, "127.0.0.1", out_size - 1);
        return 0;
    }

    char best[64];
    int best_score = -1;
    best[0] = '\0';

    for (PIP_ADAPTER_ADDRESSES cur = addrs; cur; cur = cur->Next) {
        if (cur->OperStatus != IfOperStatusUp) {
            continue;
        }
        if (cur->IfType == IF_TYPE_SOFTWARE_LOOPBACK) {
            continue;
        }
        for (PIP_ADAPTER_UNICAST_ADDRESS ua = cur->FirstUnicastAddress; ua; ua = ua->Next) {
            if (ua->Address.lpSockaddr->sa_family != AF_INET) {
                continue;
            }
            struct sockaddr_in *sin = (struct sockaddr_in *)ua->Address.lpSockaddr;
            const char *ip = inet_ntoa(sin->sin_addr);
            if (!ip || net_ip_is_virtual(ip)) {
                continue;
            }
            int score = net_ip_preference(ip);
            if (score > best_score) {
                best_score = score;
                strncpy(best, ip, sizeof(best) - 1);
                best[sizeof(best) - 1] = '\0';
            }
        }
    }
    free(addrs);

    if (best[0] != '\0') {
        strncpy(out, best, out_size - 1);
        out[out_size - 1] = '\0';
        return 0;
    }
#endif
    strncpy(out, "127.0.0.1", out_size - 1);
    return 0;
}

int net_get_public_ip(char *out, size_t out_size)
{
    out[0] = '\0';
#ifdef _WIN32
    HINTERNET inet = InternetOpenA("DayZServerManager/1.0", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!inet) {
        return -1;
    }
    HINTERNET url = InternetOpenUrlA(inet, "https://api.ipify.org", NULL, 0, INTERNET_FLAG_RELOAD, 0);
    if (!url) {
        InternetCloseHandle(inet);
        return -1;
    }

    char buf[64];
    DWORD read = 0;
    DWORD total = 0;
    while (InternetReadFile(url, buf + total, (DWORD)(sizeof(buf) - total - 1), &read) && read > 0) {
        total += read;
        if (total >= sizeof(buf) - 1) {
            break;
        }
    }
    buf[total] = '\0';

    while (total > 0 && (buf[total - 1] == '\n' || buf[total - 1] == '\r')) {
        buf[--total] = '\0';
    }

    strncpy(out, buf, out_size - 1);
    out[out_size - 1] = '\0';

    InternetCloseHandle(url);
    InternetCloseHandle(inet);
    return out[0] ? 0 : -1;
#else
    (void)out_size;
    return -1;
#endif
}
