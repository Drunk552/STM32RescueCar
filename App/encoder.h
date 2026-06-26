#ifndef __ENCODER_H
#define __ENCODER_H

#include "bsp_system.h"

void Encoder_Init(void);
int32_t Encoder_GetCount(uint8_t id);
void Encoder_proc(void);

#endif

