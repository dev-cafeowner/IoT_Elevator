#ifndef LCD_H
#define LCD_H

#include "config.h"
#include "stm32f4xx_hal.h" // I2C 통신을 위해 HAL 라이브러리 추가
#include "pinmap.h"


// 메인에서 사용할 함수 선언
void LCD_Init(void);
void LCD_UpdateDisplay(void);

#endif