#ifdef __vita__

#include "vita_log.h"

#include <errno.h>
#include <psp2/io/stat.h>
#include <psp2/net/net.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef fopen
#undef fopen
#endif

static FILE *g_vita_trace = NULL;
static FILE *g_vita_stream = NULL;
static FILE *g_vita_orig_stdout = NULL;
static FILE *g_vita_orig_stderr = NULL;
static int g_vita_log_sock = -1;
static SceNetSockaddrIn g_vita_log_dest;
static int g_vita_log_udp_ready = 0;

static int parse_ipv4(const char *ip, unsigned char out[4])
{
    for (int part = 0; part < 4; ++part) {
        unsigned int value = 0;
        int digits = 0;
        while (*ip >= '0' && *ip <= '9') {
            if (++digits > 3)
                return 0;
            value = value * 10u + (unsigned int)(*ip++ - '0');
        }
        if (!digits || value > 255u)
            return 0;
        out[part] = (unsigned char)value;
        if (part == 3)
            return *ip == '\0';
        if (*ip++ != '.')
            return 0;
    }
    return 0;
}

static ssize_t vita_log_write(void *cookie, const char *bytes, size_t length)
{
    (void)cookie;
    if (g_vita_trace && length > 0) {
        fwrite(bytes, 1, length, g_vita_trace);
    }
    if (g_vita_log_udp_ready && g_vita_log_sock >= 0 && length > 0) {
        size_t offset = 0;
        while (offset < length) {
            size_t chunk = length - offset;
            if (chunk > 1000)
                chunk = 1000;
            int sent = sceNetSendto(g_vita_log_sock, bytes + offset, chunk, 0,
                                    (const SceNetSockaddr *)&g_vita_log_dest,
                                    sizeof(g_vita_log_dest));
            if (sent < 0) {
                if (g_vita_trace) {
                    fprintf(g_vita_trace,
                            "[Vita log] UDP send failed: 0x%08x; continuing with local file\n",
                            (unsigned int)sent);
                }
                g_vita_log_udp_ready = 0;
                break;
            }
            offset += chunk;
        }
    }
    return (ssize_t)length;
}

static void vita_log_init_udp(const char *net_config_path)
{
    FILE *fp = fopen(net_config_path, "rb");
    if (!fp) {
        if (errno == ENOENT) {
            fprintf(stderr, "[Vita log] UDP disabled: put receiver IPv4 in %s\n", net_config_path);
        } else {
            fprintf(stderr, "[Vita log] Cannot open %s: %s\n", net_config_path, strerror(errno));
        }
        return;
    }

    char ip[64];
    size_t n = fread(ip, 1, sizeof(ip) - 1, fp);
    int too_long = (fgetc(fp) != EOF);
    int read_err = ferror(fp);
    fclose(fp);

    if (read_err || too_long) {
        fprintf(stderr, "[Vita log] Invalid IPv4 config in %s\n", net_config_path);
        return;
    }

    ip[n] = '\0';
    while (n > 0 && (ip[n - 1] == '\r' || ip[n - 1] == '\n' ||
                     ip[n - 1] == ' ' || ip[n - 1] == '\t')) {
        ip[--n] = '\0';
    }

    unsigned char octets[4];
    if (strlen(ip) != n || !parse_ipv4(ip, octets)) {
        fprintf(stderr, "[Vita log] Invalid IPv4 address '%s' in %s\n", ip, net_config_path);
        return;
    }

    g_vita_log_sock = sceNetSocket("drally_log", SCE_NET_AF_INET, SCE_NET_SOCK_DGRAM, 0);
    if (g_vita_log_sock < 0) {
        fprintf(stderr, "[Vita log] sceNetSocket failed: 0x%08x\n", (unsigned int)g_vita_log_sock);
        g_vita_log_sock = -1;
        return;
    }

    memset(&g_vita_log_dest, 0, sizeof(g_vita_log_dest));
    g_vita_log_dest.sin_len = sizeof(g_vita_log_dest);
    g_vita_log_dest.sin_family = SCE_NET_AF_INET;
    g_vita_log_dest.sin_port = sceNetHtons(18194);
    memcpy(&g_vita_log_dest.sin_addr.s_addr, octets, 4);

    g_vita_log_udp_ready = 1;
    fprintf(stderr, "[Vita log] Streaming UDP logs to %s:18194\n", ip);
}

void vita_log_init(const char *trace_path, const char *net_config_path)
{
    if (g_vita_stream)
        return;

    sceIoMkdir("ux0:/data/drally", 0777);

    g_vita_trace = fopen(trace_path, "wb");
    if (!g_vita_trace)
        return;
    setvbuf(g_vita_trace, NULL, _IONBF, 0);

    cookie_io_functions_t funcs;
    memset(&funcs, 0, sizeof(funcs));
    funcs.write = vita_log_write;

    g_vita_stream = fopencookie(NULL, "w", funcs);
    if (!g_vita_stream) {
        fclose(g_vita_trace);
        g_vita_trace = NULL;
        return;
    }
    setvbuf(g_vita_stream, NULL, _IONBF, 0);

    g_vita_orig_stdout = stdout;
    g_vita_orig_stderr = stderr;
    stdout = g_vita_stream;
    stderr = g_vita_stream;

    fprintf(stderr, "[Vita log] Diagnostics started (%s)\n", trace_path);
    vita_log_init_udp(net_config_path);
}

void vita_log_shutdown(void)
{
    if (!g_vita_stream)
        return;

    fprintf(stderr, "[Vita log] Diagnostics shutdown\n");
    fflush(g_vita_stream);

    stdout = g_vita_orig_stdout;
    stderr = g_vita_orig_stderr;
    fclose(g_vita_stream);
    g_vita_stream = NULL;

    g_vita_log_udp_ready = 0;
    if (g_vita_log_sock >= 0) {
        sceNetSocketClose(g_vita_log_sock);
        g_vita_log_sock = -1;
    }
    if (g_vita_trace) {
        fclose(g_vita_trace);
        g_vita_trace = NULL;
    }
}

#endif /* __vita__ */
