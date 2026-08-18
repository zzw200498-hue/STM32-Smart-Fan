#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"

void LED_Init(void);
void LED_Red_ON(void);
void LED_Red_OFF(void);
void LED_Red_Toggle(void);
void LED_Green_ON(void);
void LED_Green_OFF(void);
void LED_Green_Toggle(void);

#endif