#include "drally.h"
#include "soundcfg.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "sbprobe.h"

unsigned char detect_sound_device(unsigned char device, unsigned short port,
                                  unsigned char irq, unsigned char dma)
{
    switch (device) {
    case 0x10:
    case 0x18:
        if (probe_sb_reset(port)) {
            switch (probe_sb_version(port) >> 8) {
            case 1:
            case 2:
                if (device == 0x10)
                    device = 0x11;
                else
                    device = 0x19;
                break;
            case 3:
                if (device == 0x10)
                    device = 0x12;
                else
                    device = 0x1a;
                break;
            default:
                device = 0x13;
                break;
            }
        }
        return device;
    default:
        return 0;
    }
}

unsigned char detect_gus_environment(unsigned char *device, unsigned short *port,
                                     unsigned char *irq, unsigned char *dma)
{
    char *environment;
    int base, dma1, dma2, irq1, irq2;
    environment = getenv("ULTRASND");
    if (environment) {
        *port = *irq = *dma = 0;
        sscanf(environment, "%x,%d,%d,%d,%d", &base, &dma1, &dma2, &irq1, &irq2);
        *port = ((base) > 0 ? (base) : -(base));
        *dma = max(((dma1) > 0 ? (dma1) : -(dma1)), ((dma2) > 0 ? (dma2) : -(dma2)));
        *irq = min(((irq1) > 0 ? (irq1) : -(irq1)), ((irq2) > 0 ? (irq2) : -(irq2)));
        *device = 0x20;
        return *device && *port && *irq && *dma;
    }
    return 0;
}

int detect_sb_environment(unsigned char *device, unsigned short *port,
                           unsigned char *irq, unsigned char *dma)
{
    char *environment;
    int base, low_dma, high_dma, irq_value;
    unsigned short probe_port;
    unsigned char detected;
    environment = getenv("BLASTER");
    if (environment) {
        *port = *irq = *dma = 0;
        high_dma = 0;
        while (*environment) {
            switch (toupper(*environment)) {
            case 'A':
                sscanf(++environment, "%x", &base);
                *port = ((base) > 0 ? (base) : -(base));
                break;
            case 'I':
                sscanf(++environment, "%d", &irq_value);
                *irq = ((irq_value) > 0 ? (irq_value) : -(irq_value));
                break;
            case 'D':
                sscanf(++environment, "%d", &low_dma);
                low_dma = ((low_dma) > 0 ? (low_dma) : -(low_dma));
                if (low_dma <= 3)
                    *dma = ((low_dma) > 0 ? (low_dma) : -(low_dma));
                break;
            case 'H':
                sscanf(++environment, "%d", &high_dma);
                high_dma = ((high_dma) > 0 ? (high_dma) : -(high_dma));
                if (high_dma <= 3)
                    high_dma = 0;
                break;
            case 'P':
                environment += 4;
                break;
            case 'T':
                environment += 2;
                break;
            default:
                ++environment;
                break;
            }
        }
        if (*port && *irq) {
            probe_port = *port;
            detected = 0x10;
            if (probe_sb_reset(probe_port)) {
                switch (probe_sb_version(probe_port) >> 8) {
                case 1:
                case 2:
                    detected = 0x11;
                    break;
                case 3:
                    detected = 0x12;
                    break;
                default:
                    detected = 0x13;
                    break;
                }
            }
            *device = detected;
        }
        if (*device == 0x13 && high_dma)
            *dma = high_dma;
        return *device && *port && *irq && *dma;
    }
    return 0;
}

unsigned char apply_sound_device(unsigned char device, unsigned short port,
                                  unsigned char irq, unsigned char dma)
{
    unsigned short detected_port;
    unsigned char detected_dma, detected_irq, detected_device;
    detected_port = 0;
    detected_irq = 0;
    detected_dma = 0;
    detected_device = 0;
    switch (device) {
    case 1:
    case 2:
        return 1;
    case 0x10:
        break;
    case 0x18:
        return 0;
    case 0x20:
    case 0x21:
        if (detect_gus_environment(&detected_device, &detected_port, &detected_irq, &detected_dma)
                && port == detected_port && irq == detected_irq && dma == detected_dma)
            return 1;
        break;
    case 0x11:
    case 0x19:
        if (detect_sb_environment(&detected_device, &detected_port, &detected_irq, &detected_dma)
                && detected_device == 0x11 && port == detected_port
                && irq == detected_irq && dma == detected_dma)
            return 1;
        break;
    case 0x12:
    case 0x1a:
        if (detect_sb_environment(&detected_device, &detected_port, &detected_irq, &detected_dma)
                && detected_device == 0x12 && port == detected_port
                && irq == detected_irq && dma == detected_dma)
            return 1;
        break;
    case 0x13:
        if (detect_sb_environment(&detected_device, &detected_port, &detected_irq, &detected_dma)
                && detected_device == 0x13 && port == detected_port
                && irq == detected_irq && dma == detected_dma)
            return 1;
        break;
    }
    return 0;
}

void detect_sound_configuration(unsigned char *device, unsigned short *port,
                                unsigned char *irq, unsigned char *dma)
{
    if (!detect_gus_environment(device, port, irq, dma)
            && !detect_sb_environment(device, port, irq, dma)) {
        *port = *irq = *dma = 0;
        *device = 1;
    }
}
