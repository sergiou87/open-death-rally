#include "platform.h"
#include "vga.h"
#include <SDL.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#undef fopen
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
#ifdef __SWITCH__
#include <netinet/in.h>
#include <switch.h>
#include <unistd.h>
#endif
#ifdef __vita__
#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/sysmodule.h>
#ifdef DRALLY_VITA_DIAGNOSTICS
#include "vita_log.h"
#endif
unsigned int _newlib_heap_size_user = 64 * 1024 * 1024;
#endif
#ifdef __PSP__
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspmoduleinfo.h>
#include <pspnet.h>
#include <pspnet_apctl.h>
#include <pspnet_inet.h>
#include <pspnet_resolver.h>
#include <psppower.h>
#include <pspthreadman.h>
#include <psputility.h>
#include <string.h>
PSP_HEAP_SIZE_KB(-1024);
#endif

static int g_platform_initialized = 0;
static int g_should_quit = 0;
#ifdef __SWITCH__
static int g_switch_socket_initialized = 0;
static int g_switch_nxlink_sock = -1;
static int g_switch_saved_stdout = -1;
static int g_switch_saved_stderr = -1;

static void switch_restore_fd(int *saved_fd, int target_fd)
{
    if (*saved_fd < 0)
        return;
    dup2(*saved_fd, target_fd);
    close(*saved_fd);
    *saved_fd = -1;
}

static void switch_net_init(void)
{
    if (g_switch_socket_initialized)
        return;
    if (R_FAILED(socketInitializeDefault()))
        return;
    g_switch_socket_initialized = 1;

    if (__nxlink_host.s_addr != 0) {
        g_switch_saved_stdout = dup(STDOUT_FILENO);
        g_switch_saved_stderr = dup(STDERR_FILENO);
        if (g_switch_saved_stdout >= 0 && g_switch_saved_stderr >= 0) {
            g_switch_nxlink_sock = nxlinkStdio();
            if (g_switch_nxlink_sock >= 0) {
                setvbuf(stdout, NULL, _IONBF, 0);
                setvbuf(stderr, NULL, _IONBF, 0);
            } else {
                switch_restore_fd(&g_switch_saved_stdout, STDOUT_FILENO);
                switch_restore_fd(&g_switch_saved_stderr, STDERR_FILENO);
            }
        } else {
            switch_restore_fd(&g_switch_saved_stdout, STDOUT_FILENO);
            switch_restore_fd(&g_switch_saved_stderr, STDERR_FILENO);
        }
    }
}

static void switch_net_shutdown(void)
{
    if (!g_switch_socket_initialized)
        return;
    if (g_switch_nxlink_sock >= 0) {
        fflush(stdout);
        fflush(stderr);
        switch_restore_fd(&g_switch_saved_stdout, STDOUT_FILENO);
        switch_restore_fd(&g_switch_saved_stderr, STDERR_FILENO);
        clearerr(stdout);
        clearerr(stderr);
        close(g_switch_nxlink_sock);
        g_switch_nxlink_sock = -1;
    }
    socketExit();
    g_switch_socket_initialized = 0;
}
#endif
#ifdef __vita__
static int g_vita_net_initialized = 0;
static char g_vita_net_memory[128 * 1024];

static void vita_net_init(void)
{
    if (g_vita_net_initialized)
        return;
    if (sceSysmoduleLoadModule(SCE_SYSMODULE_NET) >= 0) {
        SceNetInitParam initparam;
        initparam.memory = g_vita_net_memory;
        initparam.size = (int)sizeof(g_vita_net_memory);
        initparam.flags = 0;
        if (sceNetInit(&initparam) >= 0) {
            sceNetCtlInit();
            g_vita_net_initialized = 1;
#ifdef DRALLY_VITA_DIAGNOSTICS
            vita_log_init("ux0:/data/drally/vita-boot.log", "ux0:/data/drally/debugnet.txt");
#endif
        } else {
            sceSysmoduleUnloadModule(SCE_SYSMODULE_NET);
        }
    }
}

static void vita_net_shutdown(void)
{
    if (!g_vita_net_initialized)
        return;
#ifdef DRALLY_VITA_DIAGNOSTICS
    vita_log_shutdown();
#endif
    sceNetCtlTerm();
    sceNetTerm();
    sceSysmoduleUnloadModule(SCE_SYSMODULE_NET);
    g_vita_net_initialized = 0;
}
#endif
#ifdef __PSP__
static int g_psp_net_initialized = 0;

static void psp_net_init(void)
{
    if (g_psp_net_initialized)
        return;
    if (sceUtilityLoadNetModule(PSP_NET_MODULE_COMMON) < 0)
        return;
    if (sceUtilityLoadNetModule(PSP_NET_MODULE_INET) < 0) {
        sceUtilityUnloadNetModule(PSP_NET_MODULE_COMMON);
        return;
    }
    if (sceNetInit(128 * 1024, 42, 4 * 1024, 42, 4 * 1024) >= 0) {
        if (sceNetInetInit() >= 0) {
            if (sceNetResolverInit() >= 0) {
                if (sceNetApctlInit(0x8000, 48) >= 0) {
                    g_psp_net_initialized = 1;
                    return;
                }
                sceNetResolverTerm();
            }
            sceNetInetTerm();
        }
        sceNetTerm();
    }
    sceUtilityUnloadNetModule(PSP_NET_MODULE_INET);
    sceUtilityUnloadNetModule(PSP_NET_MODULE_COMMON);
}

void platform_net_disconnect(void)
{
    int state = PSP_NET_APCTL_STATE_DISCONNECTED;
    if (!g_psp_net_initialized)
        return;
    if (sceNetApctlGetState(&state) >= 0 && state != PSP_NET_APCTL_STATE_DISCONNECTED) {
        sceNetApctlDisconnect();
    }
}

static void psp_net_shutdown(void)
{
    if (!g_psp_net_initialized)
        return;
    platform_net_disconnect();
    sceNetApctlTerm();
    sceNetResolverTerm();
    sceNetInetTerm();
    sceNetTerm();
    sceUtilityUnloadNetModule(PSP_NET_MODULE_INET);
    sceUtilityUnloadNetModule(PSP_NET_MODULE_COMMON);
    g_psp_net_initialized = 0;
}

static unsigned int __attribute__((aligned(16))) g_psp_netconf_gu_list[256];

int platform_net_ensure_connected(void)
{
    int state = PSP_NET_APCTL_STATE_DISCONNECTED;
    pspUtilityNetconfData data;
    int done = 0;
    int wait_iters;

    if (!g_psp_net_initialized) {
        psp_net_init();
        if (!g_psp_net_initialized)
            return 0;
    }

    /* Wait briefly if a previous disconnect is still settling. */
    for (wait_iters = 0; wait_iters < 40; ++wait_iters) {
        if (sceNetApctlGetState(&state) < 0)
            break;
        if (state == PSP_NET_APCTL_STATE_GOT_IP)
            return 1;
        if (state == PSP_NET_APCTL_STATE_DISCONNECTED)
            break;
        sceKernelDelayThread(50 * 1000);
    }

    memset(&data, 0, sizeof(data));
    data.base.size = sizeof(data);
    sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &data.base.language);
    sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_BUTTON_SWAP, &data.base.buttonSwap);
    data.base.graphicsThread = 17;
    data.base.accessThread = 19;
    data.base.fontThread = 18;
    data.base.soundThread = 16;
    data.action = PSP_NETCONF_ACTION_CONNECTAP;
    data.hotspot = 1;
    data.wifisp = 1;

    if (sceUtilityNetconfInitStart(&data) < 0)
        return 0;

    while (!done) {
        sceGuStart(GU_DIRECT, g_psp_netconf_gu_list);
        sceGuClearColor(0xff000000);
        sceGuClear(GU_COLOR_BUFFER_BIT);
        sceGuFinish();
        sceGuSync(0, 0);

        switch (sceUtilityNetconfGetStatus()) {
        case PSP_UTILITY_DIALOG_VISIBLE:
            sceUtilityNetconfUpdate(1);
            break;
        case PSP_UTILITY_DIALOG_QUIT:
            sceUtilityNetconfShutdownStart();
            break;
        case PSP_UTILITY_DIALOG_NONE:
        case PSP_UTILITY_DIALOG_FINISHED:
            done = 1;
            break;
        default:
            break;
        }

        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    /* Restore GU state expected by SDL2's PSP renderer after utility dialog. */
    sceGuStart(GU_DIRECT, g_psp_netconf_gu_list);
    sceGuOffset(2048 - (480 / 2), 2048 - (272 / 2));
    sceGuViewport(2048, 2048, 480, 272);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_LIGHTING);
    sceGuDisable(GU_ALPHA_TEST);
    sceGuDisable(GU_BLEND);
    sceGuDisable(GU_STENCIL_TEST);
    sceGuDisable(GU_FOG);
    sceGuScissor(0, 0, 480, 272);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuColor(0xffffffff);
    sceGuShadeModel(GU_SMOOTH);
    sceGuFinish();
    sceGuSync(0, 0);

    platform_input_clear_buttons();
    platform_video_present();

    state = PSP_NET_APCTL_STATE_DISCONNECTED;
    return (sceNetApctlGetState(&state) >= 0 && state == PSP_NET_APCTL_STATE_GOT_IP) ? 1 : 0;
}
#else
int platform_net_ensure_connected(void)
{
    return 1;
}

void platform_net_disconnect(void)
{
}
#endif

static unsigned int g_rng_state = 1;

void platform_srand(unsigned int seed)
{
    g_rng_state = seed;
}

int platform_rand(void)
{
    g_rng_state = g_rng_state * 1103515245u + 12345u;
    return (int)((g_rng_state >> 16) & 0x7fffu);
}

int platform_init(void)
{
    if (g_platform_initialized)
        return 0;

#ifdef __SWITCH__
    switch_net_init();
#endif
#ifdef __vita__
    vita_net_init();
#endif
#ifdef __PSP__
    scePowerSetClockFrequency(333, 333, 166);
    psp_net_init();
#endif

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
#ifdef __SWITCH__
        switch_net_shutdown();
#endif
#ifdef __vita__
        vita_net_shutdown();
#endif
#ifdef __PSP__
        psp_net_shutdown();
#endif
        return -1;
    }

    platform_timer_init();
    if (platform_video_init() != 0) {
        SDL_Quit();
#ifdef __SWITCH__
        switch_net_shutdown();
#endif
#ifdef __vita__
        vita_net_shutdown();
#endif
#ifdef __PSP__
        psp_net_shutdown();
#endif
        return -1;
    }
    platform_input_init();
    platform_audio_init();

    g_platform_initialized = 1;
    g_should_quit = 0;
    return 0;
}

void platform_shutdown(void)
{
    if (!g_platform_initialized)
        return;

    platform_audio_shutdown();
    platform_input_shutdown();
    platform_video_shutdown();
    platform_timer_shutdown();
    SDL_Quit();
#ifdef __SWITCH__
    switch_net_shutdown();
#endif
#ifdef __vita__
    vita_net_shutdown();
#endif
#ifdef __PSP__
    psp_net_shutdown();
#endif
    g_platform_initialized = 0;
}

void platform_pump_events(void)
{
    SDL_Event ev;

    platform_input_begin_pump();

    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            g_should_quit = 1;
            platform_shutdown();
            exit(0);
        }
        if (ev.type == SDL_WINDOWEVENT) {
            if (ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                ev.window.event == SDL_WINDOWEVENT_RESIZED) {
                platform_video_update_viewport();
                platform_video_present();
            } else if (ev.window.event == SDL_WINDOWEVENT_EXPOSED) {
                platform_video_present();
            }
        }
        platform_input_handle_event(&ev);
    }

    platform_input_end_pump();
    platform_timer_update();
    platform_video_flush_dirty_if_due();
}

int platform_should_quit(void)
{
    return g_should_quit;
}

#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
static int env_is_true(const char *name)
{
    const char *v = getenv(name);
    if (!v || !v[0])
        return 0;
    return (strcmp(v, "1") == 0 || stricmp(v, "true") == 0);
}

static int env_is_set(const char *name)
{
    const char *v = getenv(name);
    return (v != NULL && v[0] != '\0');
}

#if defined(__linux__) || defined(_WIN32)
static int contains_ci(const char *haystack, const char *needle)
{
    size_t nlen;
    const char *p;
    if (!haystack || !needle || !needle[0])
        return 0;
    nlen = strlen(needle);
    for (p = haystack; *p; ++p) {
        size_t i;
        for (i = 0; i < nlen && p[i]; ++i) {
            if (tolower((unsigned char)p[i]) != tolower((unsigned char)needle[i]))
                break;
        }
        if (i == nlen)
            return 1;
    }
    return 0;
}

static int match_handheld_dmi(const char *vendor, const char *product, const char *board)
{
    if (contains_ci(product, "Steam Deck"))
        return 1;
    if (contains_ci(vendor, "Valve") &&
        (contains_ci(product, "Jupiter") || contains_ci(product, "Galileo") ||
         contains_ci(board, "Jupiter") || contains_ci(board, "Galileo")))
        return 1;
    if (contains_ci(product, "ROG Ally") || contains_ci(product, "ROG Xbox Ally"))
        return 1;
    if (contains_ci(product, "Legion Go"))
        return 1;
    if (contains_ci(product, "Claw ") ||
        ((contains_ci(vendor, "Micro-Star") || contains_ci(vendor, "MSI")) &&
         contains_ci(product, "Claw")))
        return 1;
    if (contains_ci(vendor, "AYANEO") || contains_ci(product, "AYANEO") ||
        contains_ci(product, "AYA NEO"))
        return 1;
    if (contains_ci(product, "GPD WIN") ||
        (contains_ci(vendor, "GPD") && contains_ci(product, "WIN")))
        return 1;
    if (contains_ci(product, "ONEXPLAYER") || contains_ci(vendor, "ONE-NETBOOK"))
        return 1;
    if (contains_ci(vendor, "AOKZOE") || contains_ci(product, "AOKZOE"))
        return 1;
    if (contains_ci(product, "ZOTAC GAMING ZONE") ||
        (contains_ci(vendor, "ZOTAC") && contains_ci(product, "ZONE")))
        return 1;
    if (contains_ci(product, "OrangePi NEO") || contains_ci(product, "Orange Pi NEO"))
        return 1;
    return 0;
}
#endif

#ifdef __linux__
static void read_sysfs_line(const char *path, char *buf, size_t buf_size)
{
    FILE *f;
    size_t len;
    buf[0] = '\0';
    f = fopen(path, "r");
    if (!f)
        return;
    if (fgets(buf, (int)buf_size, f)) {
        len = strlen(buf);
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
            buf[--len] = '\0';
    }
    fclose(f);
}
#endif

#ifdef _WIN32
static void read_bios_reg_str(HKEY hkey, const char *value_name, char *buf, DWORD buf_size)
{
    DWORD type = 0;
    DWORD size = buf_size - 1;
    buf[0] = '\0';
    if (RegQueryValueExA(hkey, value_name, NULL, &type, (LPBYTE)buf, &size) == ERROR_SUCCESS &&
        (type == REG_SZ || type == REG_EXPAND_SZ)) {
        buf[size] = '\0';
    } else {
        buf[0] = '\0';
    }
}
#endif
#endif

int platform_is_handheld(void)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    return 1;
#else
    static int cached = -1;
    if (cached >= 0)
        return cached;

    cached = 0;

    /* Session environment variables cover SteamOS, Bazzite, ChimeraOS, and
     * Steam Big Picture / Gaming Mode on any handheld PC. */
    if (env_is_true("SteamDeck") ||
        env_is_true("SteamGamepadUI") ||
        env_is_true("SteamTenfoot") ||
        env_is_set("GAMESCOPE_WAYLAND_DISPLAY")) {
        cached = 1;
        return cached;
    }

#ifdef __linux__
    {
        char vendor[128], product[128], board[128];
        read_sysfs_line("/sys/class/dmi/id/sys_vendor", vendor, sizeof(vendor));
        read_sysfs_line("/sys/class/dmi/id/product_name", product, sizeof(product));
        read_sysfs_line("/sys/class/dmi/id/board_name", board, sizeof(board));
        if (match_handheld_dmi(vendor, product, board))
            cached = 1;
    }
#elif defined(_WIN32)
    {
        typedef void (WINAPI *PFN_RtlGetDeviceFamilyInfoEnum)(
            ULONGLONG *, ULONG *, ULONG *);
        HMODULE ntdll = GetModuleHandleA("ntdll.dll");
        if (ntdll) {
            PFN_RtlGetDeviceFamilyInfoEnum fn =
                (PFN_RtlGetDeviceFamilyInfoEnum)GetProcAddress(
                    ntdll, "RtlGetDeviceFamilyInfoEnum");
            if (fn) {
                ULONG device_form = 0;
                fn(NULL, NULL, &device_form);
                if (device_form == 0x2E) { /* DEVICEFORM_GAMING_HANDHELD */
                    cached = 1;
                    return cached;
                }
            }
        }
    }
    {
        HKEY hkey = NULL;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                          "HARDWARE\\DESCRIPTION\\System\\BIOS",
                          0, KEY_READ, &hkey) == ERROR_SUCCESS) {
            char vendor[128], product[128], board[128];
            read_bios_reg_str(hkey, "SystemManufacturer", vendor, sizeof(vendor));
            read_bios_reg_str(hkey, "SystemProductName", product, sizeof(product));
            read_bios_reg_str(hkey, "BaseBoardProduct", board, sizeof(board));
            RegCloseKey(hkey);
            if (match_handheld_dmi(vendor, product, board))
                cached = 1;
        }
    }
#endif

    return cached;
#endif
}

int platform_inp(unsigned port)
{
    if (port == VGA_DAC_DATA || port == VGA_DAC_READ_INDEX || port == VGA_DAC_WRITE_INDEX)
        return platform_video_dac_inp(port);
    if (port == 0x201)
        return platform_read_gameport_buttons();
    if (port == 0x3da)
        return 0x08;
    return 0;
}

void platform_outp(unsigned port, int value)
{
    if (port == VGA_DAC_DATA || port == VGA_DAC_READ_INDEX || port == VGA_DAC_WRITE_INDEX) {
        platform_video_dac_outp(port, value);
        return;
    }
}
