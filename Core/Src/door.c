#include "door.h"
#include "config.h"
#include <stdio.h>

#define DOOR_CLOSE_PWM  1000  // 닫힘 위치 PWM
#define DOOR_OPEN_PWM   2000  // 열림 위치 PWM

static uint32_t door_open_tick = 0;
static uint8_t prev_moving = 0;

void Door_Init(TIM_HandleTypeDef *htim) {
    HAL_TIM_PWM_Start(htim, DOOR_CHANNEL);

    elev.door_open_request = 0;
    elev.door_close_request = 0;
    elev.is_door_opened = 0;

    __HAL_TIM_SET_COMPARE(htim, DOOR_CHANNEL, DOOR_CLOSE_PWM);
}

void Door_Process(TIM_HandleTypeDef *htim) {
    uint32_t current_tick = HAL_GetTick();

    if (elev.sys_mode == MODE_EMERGENCY) {
        elev.door_open_request = 0;
        elev.door_close_request = 0;
        elev.is_door_opened = 0;
        prev_moving = elev.is_moving;
        __HAL_TIM_SET_COMPARE(htim, DOOR_CHANNEL, DOOR_CLOSE_PWM);
        return;
    }

    // 1. 목표 층 도착 직후 자동 열림 요청
    if (prev_moving == 1 && elev.is_moving == 0) {
        elev.door_open_request = 1;
    }
    prev_moving = elev.is_moving;

    // 2. 문 열림 처리
    if (elev.door_open_request == 1) {
        elev.door_open_request = 0;

        __HAL_TIM_SET_COMPARE(htim, DOOR_CHANNEL, DOOR_OPEN_PWM);

        if (elev.is_door_opened == 0) {
            printf("[DOOR] Opened.\r\n");
        }

        elev.is_door_opened = 1;
        door_open_tick = current_tick; // 열림 시점 기록, 자동 닫힘 타이머 기준
    }

    // 3. 수동 닫힘 버튼 처리
    if (elev.door_close_request == 1) {
        elev.door_close_request = 0;

        // 현재 문 상태와 무관하게 닫힘 PWM을 즉시 적용합니다.
        __HAL_TIM_SET_COMPARE(htim, DOOR_CHANNEL, DOOR_CLOSE_PWM);

        if (elev.is_door_opened == 1) { // 중복 로그 방지
            elev.is_door_opened = 0;
            printf("[DOOR] Closed Instantly by Button.\r\n");
        }
    }

    // 4. 자동 닫힘 타이머 (3초)
    if (elev.is_door_opened == 1 && (current_tick - door_open_tick >= 3000)) {
        __HAL_TIM_SET_COMPARE(htim, DOOR_CHANNEL, DOOR_CLOSE_PWM);
        elev.is_door_opened = 0;
        printf("[DOOR] Auto-Closed after 3 sec.\r\n");
    }
}
