#ifndef __DOOR_H
#define __DOOR_H

#include "main.h"
#include "pinmap.h"


void Door_Init(TIM_HandleTypeDef *htim);
void Door_Process(TIM_HandleTypeDef *htim);

#endif