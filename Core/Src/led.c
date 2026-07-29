#include "led.h"

// 현재 배열에 대기 중인 호출(예약)이 1개라도 있는지 검사하는 함수
static uint8_t checkAnyCallExists(void) {
    for (int i = 1; i <= 3; i++) {
        if (elev.inside_btns[i] || elev.outside_up_btns[i] || elev.outside_down_btns[i]) {
            return 1; // 처리할 명령어가 하나라도 있음!
        }
    }
    return 0; // 처리할 명령어가 전혀 없음 (완전 대기)
}

void Eco_LED_On(void) {
    HAL_GPIO_WritePin(ECO_LED_PORT, ECO_LED_PIN, GPIO_PIN_SET);
}

void Eco_LED_Off(void) {
    HAL_GPIO_WritePin(ECO_LED_PORT, ECO_LED_PIN, GPIO_PIN_RESET);
}

void Eco_LED_Toggle(void) {
    HAL_GPIO_TogglePin(ECO_LED_PORT, ECO_LED_PIN);
}

void processEcoMode(void) {
    // 0. 비상 사태일 때는 내부 상황 파악을 위해 조명을 강제로 켭니다.
    if (elev.sys_mode == MODE_EMERGENCY) {
        Eco_LED_On();
        return;
    }

    // 1. 사람이 있거나(문 열림), 이동 중이거나, 대기 중인 명령어가 있다면 불을 켬
    if (elev.is_door_opened == 1 || elev.is_moving == 1 || checkAnyCallExists() == 1) {
        Eco_LED_On();
    } 
    // 2. 문도 닫혀있고, 이동 중도 아니며, 예약된 명령어도 없다면 불을 끔 (에코 모드 진입)
    else {
        Eco_LED_Off();
    }
}