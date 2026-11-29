#ifndef DRVPOOL_H
#define DRVPOOL_H

#include "dpmi.h"

extern unsigned char *driver_pool_current;
extern unsigned char *driver_pool_end;
extern unsigned char *driver_pool_base;

void *initialize_driver_pool(unsigned size, unsigned char flags);
void *allocate_driver_pool(unsigned size);
void finish_driver_pool(void);
#endif
