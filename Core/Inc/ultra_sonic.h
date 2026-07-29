#ifndef __ULTRA_SONIC_H
#define __ULTRA_SONIC_H

#include "stm32f4xx_hal.h"
#include "tim.h"
#include "config.h"
#include "pinmap.h"
#include <stdlib.h>

/**
 * @brief 초음파 센서 제어 및 데이터 관리를 위한 통합 구조체
 */
typedef struct {
    uint8_t  trig_state;    // 트리거 넌블로킹 상태 (0: Ready, 1: Waiting)
    uint8_t  captureFlag;   // 인풋 캡처 에지 상태 (0: Rising, 1: Falling)
    uint16_t IC_Value1;     // 상승 에지 캡처 값
    uint16_t IC_Value2;     // 하강 에지 캡처 값
    uint16_t echoTime;      // 에코 하이 전송 시간 (IC_Value2 - IC_Value1)
    volatile uint8_t distance; // 최종 실측 거리 (cm)
} Ultrasonic_HandleTypeDef;

/* =============================================================================
 * 초음파 센서 전역 인스턴스 일괄 관리 (중복 정의 방지)
 * ============================================================================= */
#ifdef MAIN_C_OWNER
    volatile Ultrasonic_HandleTypeDef hultrasonic;
#else
    extern volatile Ultrasonic_HandleTypeDef hultrasonic;
#endif

// 함수 프로토타입
void HCSR04_TRIG(void);
void handle_Ultrasonic_Capture(TIM_HandleTypeDef *htim);
void update_Elevator_Floor_And_Human(void);

#endif /* __ULTRA_SONIC_H */