#ifndef INC_STEPPER_H_
#define INC_STEPPER_H_

#include "stm32f4xx_hal.h"
#include "tim.h"
#include "config.h"       
#include "pinmap.h"       
#include <stdlib.h> 

/* =============================================================================
 * 1. 스텝 모터 상태 제어 구조체 정의
 * ============================================================================= */
typedef struct {
    int32_t  current_absolute_step; // 디버깅용 현재 절대 스텝 변수
    int32_t  target_absolute_step;  // 모니터링용 목표 절대 스텝 변수
    uint8_t  motor_direction;       // 기동 방향 플래그 (1: 상향, 0: 하향)
    uint8_t  current_step_index;    // 하프스텝 시퀀스 인덱스 (0~7 순환)
    uint8_t  locked_direction;      // 방향 잠금 변수
} Stepper_HandleTypeDef;

/* =============================================================================
 * 2. 스텝 모터 전역 인스턴스 공유 선언 (중복 정의 방지)
 * ============================================================================= */
#ifdef MAIN_C_OWNER
    volatile Stepper_HandleTypeDef hstepper;
#else
    extern volatile Stepper_HandleTypeDef hstepper;
#endif

/* =============================================================================
 * 3. 외부 공개용 함수 프로토타입 선언 (API Functions)
 * ============================================================================= */
void stepMotor(uint8_t step);
void moveStepperNonBlocking(void);
void checkMotorArrival(TIM_HandleTypeDef *htim);
void startElevatorIfNeeded(TIM_HandleTypeDef *htim);

#endif /* INC_STEPPER_H_ */