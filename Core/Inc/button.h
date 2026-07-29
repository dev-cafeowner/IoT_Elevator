#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include "stm32f4xx_hal.h"
#include "config.h"
#include "pinmap.h"
#include "usart.h"
#include "stepper.h" // startElevatorIfNeeded 호출 연동을 위해 포함
#include "ultra_sonic.h"
#include <string.h>
#include <stdio.h>
#include "pinmap.h"


// 호출 등록 관련 함수 프로토타입
void requestHallUp(int floor);
void requestHallDown(int floor);
void requestCarCall(int floor);
void scanEmergencyButton(void);

// 외부 타이머 인터럽트 등에서 주기적으로 폴링하기 위한 메인 루프 함수
void scanButtonsAndSchedule(TIM_HandleTypeDef *htim);

#endif /* INC_BUTTON_H_ */
