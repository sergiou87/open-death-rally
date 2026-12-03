#include "net_upnp.h"

#include <SDL.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET upnp_socket_t;
#define UPNP_INVALID_SOCKET INVALID_SOCKET
#define upnp_close_socket closesocket
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#ifdef __SWITCH__
#include <switch.h>
#endif
#ifdef __PSP__
#include <pspnet_resolver.h>
#ifndef INADDR_NONE
#define INADDR_NONE ((in_addr_t)0xffffffffu)
#endif
#endif
typedef int upnp_socket_t;
#define UPNP_INVALID_SOCKET (-1)
#define upnp_close_socket close
#endif

#define UPNP_SSDP_ADDR "239.255.255.250"
#define UPNP_SSDP_PORT 1900
#define UPNP_LEASE_SECONDS 3600
#define UPNP_DESC_MAX_BYTES 65536
#define UPNP_HTTP_TIMEOUT_MS 2000
#define UPNP_SSDP_TIMEOUT_MS 2500

static int g_upnp_enabled = 0; /* Disabled by default for safety */

static SDL_atomic_t g_upnp_status;
static SDL_atomic_t g_upnp_cancel;
static SDL_Thread *g_upnp_thread = NULL;
static SDL_mutex *g_upnp_mutex = NULL;

static unsigned short g_target_port = 0;
static int g_is_mapped = 0;
static unsigned short g_mapped_port = 0;
static char g_ctrl_host[128];
static unsigned short g_ctrl_port = 0;
static char g_ctrl_path[256];
static char g_service_type[128];
static char g_external_ip[64];

static void upnp_ensure_mutex(void)
{
    if (!g_upnp_mutex)
        g_upnp_mutex = SDL_CreateMutex();
}

static int upnp_set_nonblocking(upnp_socket_t s)
{
#ifdef _WIN32
    u_long mode = 1;
    return ioctlsocket(s, FIONBIO, &mode) == 0;
#else
    int flags = fcntl(s, F_GETFL, 0);
    if (flags < 0)
        return 0;
    return fcntl(s, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
}

static int upnp_is_in_progress(void)
{
#ifdef _WIN32
    int err = WSAGetLastError();
    return err == WSAEWOULDBLOCK || err == WSAEINPROGRESS || err == WSAEALREADY;
#else
    return errno == EINPROGRESS || errno == EWOULDBLOCK || errno == EAGAIN || errno == EALREADY;
#endif
}

static int upnp_is_would_block(void)
{
#ifdef _WIN32
    int err = WSAGetLastError();
    return err == WSAEWOULDBLOCK || err == WSAEINTR;
#else
    return errno == EWOULDBLOCK || errno == EAGAIN || errno == EINTR;
#endif
}

static int upnp_strncasecmp(const char *a, const char *b, size_t n)
{
    size_t i;
    for (i = 0; i < n; ++i) {
        int ca = tolower((unsigned char)a[i]);
        int cb = tolower((unsigned char)b[i]);
        if (ca != cb || ca == 0)
            return ca - cb;
    }
    return 0;
}

static const char *upnp_strcasestr(const char *haystack, const char *needle)
{
    size_t nlen;
    if (!haystack || !needle)
        return NULL;
    nlen = strlen(needle);
    if (nlen == 0)
        return haystack;
    while (*haystack) {
        if (upnp_strncasecmp(haystack, needle, nlen) == 0)
            return haystack;
        ++haystack;
    }
    return NULL;
}

static int upnp_parse_http_url(const char *url, char *host, size_t host_sz,
                               unsigned short *port, char *path, size_t path_sz)
{
    const char *p;
    const char *host_end;
    const char *slash;
    const char *colon;
    size_t hlen;

    if (!url || upnp_strncasecmp(url, "http://", 7) != 0)
        return 0;

    p = url + 7;
    slash = strchr(p, '/');
    host_end = slash ? slash : (p + strlen(p));

    colon = NULL;
    {
        const char *q;
        for (q = p; q < host_end; ++q) {
            if (*q == ':') {
                colon = q;
                break;
            }
        }
    }

    if (colon) {
        int pval = atoi(colon + 1);
        if (pval <= 0 || pval > 65535)
            return 0;
        *port = (unsigned short)pval;
        hlen = (size_t)(colon - p);
    } else {
        *port = 80;
        hlen = (size_t)(host_end - p);
    }

    if (hlen == 0 || hlen >= host_sz)
        return 0;
    memcpy(host, p, hlen);
    host[hlen] = '\0';

    if (slash) {
        size_t plen = strlen(slash);
        if (plen >= path_sz)
            return 0;
        memcpy(path, slash, plen + 1);
    } else {
        if (path_sz < 2)
            return 0;
        strcpy(path, "/");
    }
    return 1;
}

static int upnp_connect_tcp(const char *host, unsigned short port, int timeout_ms,
                            int honor_cancel, char *local_ip, size_t local_ip_sz,
                            upnp_socket_t *out_sock)
{
#ifdef __PSP__
    struct sockaddr_in target;
#else
    struct addrinfo hints;
    struct addrinfo *res = NULL;
    char port_str[16];
#endif
    upnp_socket_t s = UPNP_INVALID_SOCKET;
    int rc;
    Uint64 deadline;

#ifdef __PSP__
    memset(&target, 0, sizeof(target));
    target.sin_family = AF_INET;
    target.sin_port = htons(port);
    target.sin_addr.s_addr = inet_addr(host);
    if (target.sin_addr.s_addr == INADDR_NONE) {
        int rid = -1;
        char res_buf[1024];
        if (sceNetResolverCreate(&rid, res_buf, sizeof(res_buf)) < 0)
            return 0;
        if (sceNetResolverStartNtoA(rid, host, &target.sin_addr, 2, 3) < 0) {
            sceNetResolverDelete(rid);
            return 0;
        }
        sceNetResolverDelete(rid);
    }

    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == UPNP_INVALID_SOCKET)
        return 0;

    upnp_set_nonblocking(s);
    rc = connect(s, (const struct sockaddr *)&target, sizeof(target));
#else
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    snprintf(port_str, sizeof(port_str), "%u", (unsigned)port);

    if (getaddrinfo(host, port_str, &hints, &res) != 0 || !res)
        return 0;

    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == UPNP_INVALID_SOCKET) {
        freeaddrinfo(res);
        return 0;
    }

    upnp_set_nonblocking(s);
#ifdef SO_NOSIGPIPE
    {
        int one = 1;
        setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, (const char *)&one, sizeof(one));
    }
#endif
    rc = connect(s, res->ai_addr, (int)res->ai_addrlen);
    freeaddrinfo(res);
#endif

    if (rc != 0 && !upnp_is_in_progress()) {
        upnp_close_socket(s);
        return 0;
    }

    deadline = SDL_GetTicks64() + (Uint64)timeout_ms;
    if (rc != 0) {
        for (;;) {
            fd_set wfds, efds;
            struct timeval tv;
            int sel;
            Uint64 now;

            if (honor_cancel && SDL_AtomicGet(&g_upnp_cancel)) {
                upnp_close_socket(s);
                return 0;
            }
            now = SDL_GetTicks64();
            if (now >= deadline) {
                upnp_close_socket(s);
                return 0;
            }
            FD_ZERO(&wfds);
            FD_ZERO(&efds);
            FD_SET(s, &wfds);
            FD_SET(s, &efds);
            tv.tv_sec = 0;
            tv.tv_usec = 100000; /* 100ms slice */
            sel = select((int)s + 1, NULL, &wfds, &efds, &tv);
            if (sel > 0) {
                int so_err = 0;
                socklen_t len = (socklen_t)sizeof(so_err);
                if (getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&so_err, &len) != 0 || so_err != 0) {
                    upnp_close_socket(s);
                    return 0;
                }
                break;
            } else if (sel < 0 && !upnp_is_would_block()) {
                upnp_close_socket(s);
                return 0;
            }
        }
    }

    if (local_ip && local_ip_sz > 0) {
        struct sockaddr_in sin;
        socklen_t slen = (socklen_t)sizeof(sin);
        local_ip[0] = '\0';
        if (getsockname(s, (struct sockaddr *)&sin, &slen) == 0) {
            const char *ip = inet_ntoa(sin.sin_addr);
            if (ip) {
                strncpy(local_ip, ip, local_ip_sz - 1);
                local_ip[local_ip_sz - 1] = '\0';
            }
        }
    }

    *out_sock = s;
    return 1;
}

static int upnp_send_all(upnp_socket_t s, const char *data, int len, int timeout_ms,
                         int honor_cancel)
{
    int sent = 0;
    Uint64 deadline = SDL_GetTicks64() + (Uint64)timeout_ms;

    while (sent < len) {
        int n;
        if (honor_cancel && SDL_AtomicGet(&g_upnp_cancel))
            return 0;
        if (SDL_GetTicks64() >= deadline)
            return 0;

#ifdef MSG_NOSIGNAL
        n = (int)send(s, data + sent, (size_t)(len - sent), MSG_NOSIGNAL);
#else
        n = (int)send(s, data + sent, (size_t)(len - sent), 0);
#endif
        if (n > 0) {
            sent += n;
        } else if (n < 0 && upnp_is_would_block()) {
            fd_set wfds;
            struct timeval tv;
            FD_ZERO(&wfds);
            FD_SET(s, &wfds);
            tv.tv_sec = 0;
            tv.tv_usec = 100000;
            select((int)s + 1, NULL, &wfds, NULL, &tv);
        } else {
            return 0;
        }
    }
    return 1;
}

static int upnp_recv_all(upnp_socket_t s, char *buf, int buf_sz, int timeout_ms,
                         int honor_cancel)
{
    int total = 0;
    Uint64 deadline = SDL_GetTicks64() + (Uint64)timeout_ms;

    while (total < buf_sz - 1) {
        fd_set rfds;
        struct timeval tv;
        int sel;

        if (honor_cancel && SDL_AtomicGet(&g_upnp_cancel))
            break;
        if (SDL_GetTicks64() >= deadline)
            break;

        FD_ZERO(&rfds);
        FD_SET(s, &rfds);
        tv.tv_sec = 0;
        tv.tv_usec = 100000;
        sel = select((int)s + 1, &rfds, NULL, NULL, &tv);
        if (sel > 0) {
            int n = (int)recv(s, buf + total, (size_t)(buf_sz - 1 - total), 0);
            if (n > 0) {
                total += n;
            } else if (n == 0) {
                break;
            } else if (!upnp_is_would_block()) {
                break;
            }
        } else if (sel < 0 && !upnp_is_would_block()) {
            break;
        }
    }
    buf[total] = '\0';
    return total;
}

static int upnp_http_status_code(const char *resp)
{
    const char *sp;
    if (!resp || upnp_strncasecmp(resp, "HTTP/", 5) != 0)
        return 0;
    sp = strchr(resp, ' ');
    if (!sp)
        return 0;
    return atoi(sp + 1);
}

static int upnp_extract_xml_tag(const char *xml, const char *end_limit,
                                const char *tag, char *out, size_t out_sz)
{
    char open_tag[96];
    char close_tag[96];
    const char *p = xml;
    const char *val_start;
    const char *val_end;
    size_t len;

    snprintf(open_tag, sizeof(open_tag), "<%s", tag);
    snprintf(close_tag, sizeof(close_tag), "</%s>", tag);

    while ((p = upnp_strcasestr(p, open_tag)) != NULL) {
        const char *after = p + strlen(open_tag);
        if (end_limit && p >= end_limit)
            return 0;
        if (*after == '>' || *after == ' ' || *after == '\t' || *after == '\r' || *after == '\n') {
            val_start = strchr(after, '>');
            if (!val_start || (end_limit && val_start >= end_limit))
                return 0;
            ++val_start;
            val_end = upnp_strcasestr(val_start, close_tag);
            if (!val_end || (end_limit && val_end > end_limit))
                return 0;
            while (val_start < val_end && isspace((unsigned char)*val_start))
                ++val_start;
            while (val_end > val_start && isspace((unsigned char)val_end[-1]))
                --val_end;
            len = (size_t)(val_end - val_start);
            if (len >= out_sz)
                return 0;
            memcpy(out, val_start, len);
            out[len] = '\0';
            return 1;
        }
        p = after;
    }
    return 0;
}

static int upnp_resolve_control_url(const char *base_host, unsigned short base_port,
                                    const char *url_base, const char *ctrl_raw,
                                    char *out_host, size_t out_host_sz,
                                    unsigned short *out_port,
                                    char *out_path, size_t out_path_sz)
{
    char base_h[128];
    unsigned short base_p = base_port;
    char base_path[256];

    if (upnp_strncasecmp(ctrl_raw, "http://", 7) == 0) {
        return upnp_parse_http_url(ctrl_raw, out_host, out_host_sz, out_port, out_path, out_path_sz);
    }

    strncpy(base_h, base_host, sizeof(base_h) - 1);
    base_h[sizeof(base_h) - 1] = '\0';
    strcpy(base_path, "/");

    if (url_base && url_base[0]) {
        char ub_h[128];
        unsigned short ub_p = 80;
        char ub_path[256];
        if (upnp_parse_http_url(url_base, ub_h, sizeof(ub_h), &ub_p, ub_path, sizeof(ub_path))) {
            strncpy(base_h, ub_h, sizeof(base_h) - 1);
            base_h[sizeof(base_h) - 1] = '\0';
            base_p = ub_p;
            strncpy(base_path, ub_path, sizeof(base_path) - 1);
            base_path[sizeof(base_path) - 1] = '\0';
        }
    }

    if (strlen(base_h) >= out_host_sz)
        return 0;
    strcpy(out_host, base_h);
    *out_port = base_p;

    if (ctrl_raw[0] == '/') {
        if (strlen(ctrl_raw) >= out_path_sz)
            return 0;
        strcpy(out_path, ctrl_raw);
    } else {
        size_t blen = strlen(base_path);
        while (blen > 0 && base_path[blen - 1] != '/')
            --blen;
        base_path[blen] = '\0';
        if (blen == 0)
            strcpy(base_path, "/");
        if (snprintf(out_path, out_path_sz, "%s%s", base_path, ctrl_raw) >= (int)out_path_sz)
            return 0;
    }
    return 1;
}

static int upnp_fetch_and_parse_igd(const char *location_url,
                                    char *out_ctrl_host, size_t out_ctrl_host_sz,
                                    unsigned short *out_ctrl_port,
                                    char *out_ctrl_path, size_t out_ctrl_path_sz,
                                    char *out_service_type, size_t out_service_type_sz,
                                    char *out_local_ip, size_t out_local_ip_sz)
{
    char host[128];
    unsigned short port = 80;
    char path[256];
    char req[512];
    char *resp = NULL;
    const char *body;
    const char *scan;
    char url_base[256];
    upnp_socket_t s = UPNP_INVALID_SOCKET;
    int req_len, rlen;
    int found = 0;

    if (!upnp_parse_http_url(location_url, host, sizeof(host), &port, path, sizeof(path)))
        return 0;

    if (!upnp_connect_tcp(host, port, UPNP_HTTP_TIMEOUT_MS, 1,
                          out_local_ip, out_local_ip_sz, &s))
        return 0;

    req_len = snprintf(req, sizeof(req),
                       "GET %s HTTP/1.1\r\n"
                       "Host: %s:%u\r\n"
                       "User-Agent: OpenDeathRally/1.0 UPnP/1.0\r\n"
                       "Connection: close\r\n\r\n",
                       path, host, (unsigned)port);
    if (req_len <= 0 || req_len >= (int)sizeof(req) ||
        !upnp_send_all(s, req, req_len, UPNP_HTTP_TIMEOUT_MS, 1)) {
        upnp_close_socket(s);
        return 0;
    }

    resp = (char *)malloc(UPNP_DESC_MAX_BYTES);
    if (!resp) {
        upnp_close_socket(s);
        return 0;
    }

    rlen = upnp_recv_all(s, resp, UPNP_DESC_MAX_BYTES, UPNP_HTTP_TIMEOUT_MS, 1);
    upnp_close_socket(s);

    if (rlen <= 0 || upnp_http_status_code(resp) != 200) {
        free(resp);
        return 0;
    }

    body = strstr(resp, "\r\n\r\n");
    body = body ? (body + 4) : resp;

    url_base[0] = '\0';
    upnp_extract_xml_tag(body, NULL, "URLBase", url_base, sizeof(url_base));

    scan = body;
    while ((scan = upnp_strcasestr(scan, "<service>")) != NULL) {
        const char *svc_end = upnp_strcasestr(scan, "</service>");
        char svc_type[128];
        char ctrl_url[256];
        if (!svc_end)
            break;

        if (upnp_extract_xml_tag(scan, svc_end, "serviceType", svc_type, sizeof(svc_type)) &&
            upnp_extract_xml_tag(scan, svc_end, "controlURL", ctrl_url, sizeof(ctrl_url))) {
            if (upnp_strcasestr(svc_type, "WANIPConnection:1") ||
                upnp_strcasestr(svc_type, "WANIPConnection:2") ||
                upnp_strcasestr(svc_type, "WANPPPConnection:1")) {
                if (upnp_resolve_control_url(host, port, url_base, ctrl_url,
                                             out_ctrl_host, out_ctrl_host_sz,
                                             out_ctrl_port,
                                             out_ctrl_path, out_ctrl_path_sz)) {
                    strncpy(out_service_type, svc_type, out_service_type_sz - 1);
                    out_service_type[out_service_type_sz - 1] = '\0';
                    found = 1;
                    break;
                }
            }
        }
        scan = svc_end + 10;
    }

    free(resp);
    return found;
}

static int upnp_soap_post(const char *host, unsigned short port, const char *path,
                          const char *service_type, const char *action,
                          const char *soap_body, int timeout_ms, int honor_cancel,
                          char *resp_buf, int resp_buf_sz)
{
    char req[2048];
    int req_len;
    upnp_socket_t s = UPNP_INVALID_SOCKET;
    int rlen;

    req_len = snprintf(req, sizeof(req),
                       "POST %s HTTP/1.1\r\n"
                       "Host: %s:%u\r\n"
                       "Content-Type: text/xml; charset=\"utf-8\"\r\n"
                       "Content-Length: %u\r\n"
                       "SOAPAction: \"%s#%s\"\r\n"
                       "Connection: close\r\n\r\n"
                       "%s",
                       path, host, (unsigned)port,
                       (unsigned)strlen(soap_body),
                       service_type, action, soap_body);
    if (req_len <= 0 || req_len >= (int)sizeof(req))
        return 0;

    if (!upnp_connect_tcp(host, port, timeout_ms, honor_cancel, NULL, 0, &s))
        return 0;

    if (!upnp_send_all(s, req, req_len, timeout_ms, honor_cancel)) {
        upnp_close_socket(s);
        return 0;
    }

    rlen = upnp_recv_all(s, resp_buf, resp_buf_sz, timeout_ms, honor_cancel);
    upnp_close_socket(s);
    if (rlen <= 0)
        return 0;

    return upnp_http_status_code(resp_buf);
}

static int upnp_add_port_mapping(const char *host, unsigned short port, const char *path,
                                 const char *service_type, const char *local_ip,
                                 unsigned short map_port, unsigned int lease_seconds,
                                 char *resp_buf, int resp_buf_sz)
{
    char body[1024];
    int blen = snprintf(body, sizeof(body),
                        "<?xml version=\"1.0\"?>"
                        "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
                        "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
                        "<s:Body>"
                        "<u:AddPortMapping xmlns:u=\"%s\">"
                        "<NewRemoteHost></NewRemoteHost>"
                        "<NewExternalPort>%u</NewExternalPort>"
                        "<NewProtocol>TCP</NewProtocol>"
                        "<NewInternalPort>%u</NewInternalPort>"
                        "<NewInternalClient>%s</NewInternalClient>"
                        "<NewEnabled>1</NewEnabled>"
                        "<NewPortMappingDescription>Open Death Rally</NewPortMappingDescription>"
                        "<NewLeaseDuration>%u</NewLeaseDuration>"
                        "</u:AddPortMapping>"
                        "</s:Body>"
                        "</s:Envelope>",
                        service_type, (unsigned)map_port, (unsigned)map_port,
                        local_ip, lease_seconds);
    if (blen <= 0 || blen >= (int)sizeof(body))
        return 0;

    return upnp_soap_post(host, port, path, service_type, "AddPortMapping",
                          body, UPNP_HTTP_TIMEOUT_MS, 1, resp_buf, resp_buf_sz);
}

static void upnp_delete_port_mapping(const char *host, unsigned short port, const char *path,
                                     const char *service_type, unsigned short map_port)
{
    char body[768];
    char resp[1024];
    int blen = snprintf(body, sizeof(body),
                        "<?xml version=\"1.0\"?>"
                        "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
                        "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
                        "<s:Body>"
                        "<u:DeletePortMapping xmlns:u=\"%s\">"
                        "<NewRemoteHost></NewRemoteHost>"
                        "<NewExternalPort>%u</NewExternalPort>"
                        "<NewProtocol>TCP</NewProtocol>"
                        "</u:DeletePortMapping>"
                        "</s:Body>"
                        "</s:Envelope>",
                        service_type, (unsigned)map_port);
    if (blen <= 0 || blen >= (int)sizeof(body))
        return;

    upnp_soap_post(host, port, path, service_type, "DeletePortMapping",
                   body, 1500, 0, resp, (int)sizeof(resp));
}

static void upnp_get_external_ip_soap(const char *host, unsigned short port, const char *path,
                                      const char *service_type, char *out_ip, size_t out_ip_sz)
{
    char body[512];
    char resp[2048];
    int code;
    int blen;

    out_ip[0] = '\0';
    blen = snprintf(body, sizeof(body),
                    "<?xml version=\"1.0\"?>"
                    "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
                    "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
                    "<s:Body>"
                    "<u:GetExternalIPAddress xmlns:u=\"%s\"></u:GetExternalIPAddress>"
                    "</s:Body>"
                    "</s:Envelope>",
                    service_type);
    if (blen <= 0 || blen >= (int)sizeof(body))
        return;

    code = upnp_soap_post(host, port, path, service_type, "GetExternalIPAddress",
                          body, UPNP_HTTP_TIMEOUT_MS, 1, resp, (int)sizeof(resp));
    if (code == 200) {
        upnp_extract_xml_tag(resp, NULL, "NewExternalIPAddress", out_ip, out_ip_sz);
    }
}

static int upnp_extract_location_header(const char *ssdp_resp, char *out_url, size_t out_sz)
{
    const char *p = ssdp_resp;
    while (*p) {
        const char *line_end = strstr(p, "\r\n");
        size_t line_len = line_end ? (size_t)(line_end - p) : strlen(p);
        if (line_len > 9 && upnp_strncasecmp(p, "LOCATION:", 9) == 0) {
            const char *val = p + 9;
            const char *val_end = p + line_len;
            size_t len;
            while (val < val_end && (*val == ' ' || *val == '\t'))
                ++val;
            while (val_end > val && (val_end[-1] == ' ' || val_end[-1] == '\t'))
                --val_end;
            len = (size_t)(val_end - val);
            if (len > 0 && len < out_sz) {
                memcpy(out_url, val, len);
                out_url[len] = '\0';
                return 1;
            }
        }
        if (!line_end)
            break;
        p = line_end + 2;
    }
    return 0;
}

static int upnp_discover_igd(char *out_ctrl_host, size_t out_ctrl_host_sz,
                             unsigned short *out_ctrl_port,
                             char *out_ctrl_path, size_t out_ctrl_path_sz,
                             char *out_service_type, size_t out_service_type_sz,
                             char *out_local_ip, size_t out_local_ip_sz)
{
    static const char *const k_targets[] = {
        "urn:schemas-upnp-org:service:WANIPConnection:1",
        "urn:schemas-upnp-org:service:WANIPConnection:2",
        "urn:schemas-upnp-org:service:WANPPPConnection:1",
        "urn:schemas-upnp-org:device:InternetGatewayDevice:1"
    };
    upnp_socket_t s;
    struct sockaddr_in bind_addr;
    struct sockaddr_in mcast_addr;
    char tried_urls[8][256];
    int tried_count = 0;
    int i;
    Uint64 deadline;

    s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == UPNP_INVALID_SOCKET)
        return 0;

    upnp_set_nonblocking(s);

    memset(&bind_addr, 0, sizeof(bind_addr));
    bind_addr.sin_family = AF_INET;
    bind_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    bind_addr.sin_port = 0;
    if (bind(s, (struct sockaddr *)&bind_addr, sizeof(bind_addr)) != 0) {
        upnp_close_socket(s);
        return 0;
    }

    memset(&mcast_addr, 0, sizeof(mcast_addr));
    mcast_addr.sin_family = AF_INET;
    mcast_addr.sin_addr.s_addr = inet_addr(UPNP_SSDP_ADDR);
    mcast_addr.sin_port = htons(UPNP_SSDP_PORT);

#ifdef __SWITCH__
    {
        u32 ip = 0, mask = 0, gw = 0, dns1 = 0, dns2 = 0;
        if (R_SUCCEEDED(nifmInitialize(NifmServiceType_User))) {
            if (R_SUCCEEDED(nifmGetCurrentIpConfigInfo(&ip, &mask, &gw, &dns1, &dns2)) &&
                ip != 0) {
                struct in_addr mif;
                mif.s_addr = (in_addr_t)ip;
                (void)setsockopt(s, IPPROTO_IP, IP_MULTICAST_IF,
                                 (const char *)&mif, sizeof(mif));
            }
            nifmExit();
        }
    }
#endif

    for (i = 0; i < (int)(sizeof(k_targets) / sizeof(k_targets[0])); ++i) {
        char req[256];
        int len = snprintf(req, sizeof(req),
                           "M-SEARCH * HTTP/1.1\r\n"
                           "HOST: 239.255.255.250:1900\r\n"
                           "MAN: \"ssdp:discover\"\r\n"
                           "MX: 2\r\n"
                           "ST: %s\r\n\r\n",
                           k_targets[i]);
        if (len > 0 && len < (int)sizeof(req)) {
            sendto(s, req, (size_t)len, 0,
                   (const struct sockaddr *)&mcast_addr, sizeof(mcast_addr));
        }
    }

    deadline = SDL_GetTicks64() + UPNP_SSDP_TIMEOUT_MS;
    while (!SDL_AtomicGet(&g_upnp_cancel) && SDL_GetTicks64() < deadline) {
        fd_set rfds;
        struct timeval tv;
        int sel;

        FD_ZERO(&rfds);
        FD_SET(s, &rfds);
        tv.tv_sec = 0;
        tv.tv_usec = 150000; /* 150ms slice */
        sel = select((int)s + 1, &rfds, NULL, NULL, &tv);
        if (sel > 0) {
            char buf[2048];
            struct sockaddr_in from;
            socklen_t flen = (socklen_t)sizeof(from);
            int n = (int)recvfrom(s, buf, sizeof(buf) - 1, 0,
                                  (struct sockaddr *)&from, &flen);
            if (n > 0) {
                char location[256];
                buf[n] = '\0';
                if (upnp_extract_location_header(buf, location, sizeof(location))) {
                    int seen = 0;
                    for (i = 0; i < tried_count; ++i) {
                        if (strcmp(tried_urls[i], location) == 0) {
                            seen = 1;
                            break;
                        }
                    }
                    if (!seen) {
                        if (tried_count < 8) {
                            strncpy(tried_urls[tried_count], location,
                                    sizeof(tried_urls[tried_count]) - 1);
                            tried_urls[tried_count][sizeof(tried_urls[tried_count]) - 1] = '\0';
                            ++tried_count;
                        }
                        if (upnp_fetch_and_parse_igd(location,
                                                     out_ctrl_host, out_ctrl_host_sz,
                                                     out_ctrl_port,
                                                     out_ctrl_path, out_ctrl_path_sz,
                                                     out_service_type, out_service_type_sz,
                                                     out_local_ip, out_local_ip_sz)) {
                            upnp_close_socket(s);
                            return 1;
                        }
                    }
                }
            }
        }
    }

    upnp_close_socket(s);
    return 0;
}

static int SDLCALL upnp_worker_thread(void *userdata)
{
    char ctrl_host[128];
    unsigned short ctrl_port = 0;
    char ctrl_path[256];
    char service_type[128];
    char local_ip[64];
    char ext_ip[64];
    char resp[2048];
    unsigned short map_port;
    int code;

    (void)userdata;

    SDL_LockMutex(g_upnp_mutex);
    map_port = g_target_port;
    SDL_UnlockMutex(g_upnp_mutex);

    if (!upnp_discover_igd(ctrl_host, sizeof(ctrl_host), &ctrl_port,
                           ctrl_path, sizeof(ctrl_path),
                           service_type, sizeof(service_type),
                           local_ip, sizeof(local_ip))) {
        if (!SDL_AtomicGet(&g_upnp_cancel))
            SDL_AtomicSet(&g_upnp_status, NET_UPNP_STATUS_FAILED);
        return 0;
    }

    if (SDL_AtomicGet(&g_upnp_cancel) || !local_ip[0]) {
        if (!SDL_AtomicGet(&g_upnp_cancel))
            SDL_AtomicSet(&g_upnp_status, NET_UPNP_STATUS_FAILED);
        return 0;
    }

    code = upnp_add_port_mapping(ctrl_host, ctrl_port, ctrl_path, service_type,
                                 local_ip, map_port, UPNP_LEASE_SECONDS,
                                 resp, (int)sizeof(resp));
    if (code != 200 && !SDL_AtomicGet(&g_upnp_cancel) && strstr(resp, "725") != NULL) {
        /* Router only supports permanent leases (error 725 OnlyPermanentLeasesSupported) */
        code = upnp_add_port_mapping(ctrl_host, ctrl_port, ctrl_path, service_type,
                                     local_ip, map_port, 0,
                                     resp, (int)sizeof(resp));
    }

    if (code != 200) {
        if (!SDL_AtomicGet(&g_upnp_cancel))
            SDL_AtomicSet(&g_upnp_status, NET_UPNP_STATUS_FAILED);
        return 0;
    }

    if (SDL_AtomicGet(&g_upnp_cancel)) {
        upnp_delete_port_mapping(ctrl_host, ctrl_port, ctrl_path, service_type, map_port);
        return 0;
    }

    ext_ip[0] = '\0';
    upnp_get_external_ip_soap(ctrl_host, ctrl_port, ctrl_path, service_type,
                              ext_ip, sizeof(ext_ip));

    SDL_LockMutex(g_upnp_mutex);
    strncpy(g_ctrl_host, ctrl_host, sizeof(g_ctrl_host) - 1);
    g_ctrl_host[sizeof(g_ctrl_host) - 1] = '\0';
    g_ctrl_port = ctrl_port;
    strncpy(g_ctrl_path, ctrl_path, sizeof(g_ctrl_path) - 1);
    g_ctrl_path[sizeof(g_ctrl_path) - 1] = '\0';
    strncpy(g_service_type, service_type, sizeof(g_service_type) - 1);
    g_service_type[sizeof(g_service_type) - 1] = '\0';
    strncpy(g_external_ip, ext_ip, sizeof(g_external_ip) - 1);
    g_external_ip[sizeof(g_external_ip) - 1] = '\0';
    g_mapped_port = map_port;
    g_is_mapped = 1;
    SDL_UnlockMutex(g_upnp_mutex);

    SDL_AtomicSet(&g_upnp_status, NET_UPNP_STATUS_MAPPED);
    return 0;
}

void net_upnp_set_enabled(int enabled)
{
    g_upnp_enabled = enabled ? 1 : 0;
}

int net_upnp_is_enabled(void)
{
    return g_upnp_enabled;
}

void net_upnp_start(unsigned short port)
{
    if (!g_upnp_enabled || port == 0)
        return;

    net_upnp_stop();
    upnp_ensure_mutex();
    if (!g_upnp_mutex)
        return;

    SDL_LockMutex(g_upnp_mutex);
    g_target_port = port;
    g_is_mapped = 0;
    g_mapped_port = 0;
    g_external_ip[0] = '\0';
    SDL_UnlockMutex(g_upnp_mutex);

    SDL_AtomicSet(&g_upnp_cancel, 0);
    SDL_AtomicSet(&g_upnp_status, NET_UPNP_STATUS_SEARCHING);

    g_upnp_thread = SDL_CreateThread(upnp_worker_thread, "dr_upnp", NULL);
    if (!g_upnp_thread) {
        SDL_AtomicSet(&g_upnp_status, NET_UPNP_STATUS_FAILED);
    }
}

void net_upnp_stop(void)
{
    int was_mapped = 0;
    char ctrl_host[128];
    unsigned short ctrl_port = 0;
    char ctrl_path[256];
    char service_type[128];
    unsigned short mapped_port = 0;

    SDL_AtomicSet(&g_upnp_cancel, 1);
    if (g_upnp_thread) {
        SDL_WaitThread(g_upnp_thread, NULL);
        g_upnp_thread = NULL;
    }

    if (g_upnp_mutex) {
        SDL_LockMutex(g_upnp_mutex);
        if (g_is_mapped) {
            was_mapped = 1;
            strncpy(ctrl_host, g_ctrl_host, sizeof(ctrl_host) - 1);
            ctrl_host[sizeof(ctrl_host) - 1] = '\0';
            ctrl_port = g_ctrl_port;
            strncpy(ctrl_path, g_ctrl_path, sizeof(ctrl_path) - 1);
            ctrl_path[sizeof(ctrl_path) - 1] = '\0';
            strncpy(service_type, g_service_type, sizeof(service_type) - 1);
            service_type[sizeof(service_type) - 1] = '\0';
            mapped_port = g_mapped_port;
            g_is_mapped = 0;
            g_mapped_port = 0;
            g_external_ip[0] = '\0';
        }
        SDL_UnlockMutex(g_upnp_mutex);
    }

    if (was_mapped) {
        upnp_delete_port_mapping(ctrl_host, ctrl_port, ctrl_path, service_type, mapped_port);
    }

    SDL_AtomicSet(&g_upnp_status, NET_UPNP_STATUS_IDLE);
}

int net_upnp_get_status(void)
{
    return SDL_AtomicGet(&g_upnp_status);
}

void net_upnp_get_external_ip(char *out_buf, int out_size)
{
    if (!out_buf || out_size <= 0)
        return;
    out_buf[0] = '\0';
    if (!g_upnp_mutex)
        return;
    SDL_LockMutex(g_upnp_mutex);
    strncpy(out_buf, g_external_ip, (size_t)out_size - 1);
    out_buf[out_size - 1] = '\0';
    SDL_UnlockMutex(g_upnp_mutex);
}
