#include "button.h"
#include "rfid.h"

/* =============================================================================
 * 호출 등록 API
 * ============================================================================= */
void requestHallUp(int floor) {
    if (elev.sys_mode == MODE_EMERGENCY) return; 
    if (floor >= 1 && floor <= 3) elev.outside_up_btns[floor] = 1;
}

void requestHallDown(int floor) {
    if (elev.sys_mode == MODE_EMERGENCY) return;
    if (floor >= 1 && floor <= 3) elev.outside_down_btns[floor] = 1;
}

void requestCarCall(int floor) {
    if (elev.sys_mode == MODE_EMERGENCY) return;
    
    if (floor == 2) {
        if (RFID_IsAuthorized() == 1) {
            elev.inside_btns[2] = 1;
            RFID_ConsumeAuth(); 
        }
    } else if (floor >= 1 && floor <= 3) {
        elev.inside_btns[floor] = 1;
    }
}

void scanEmergencyButton(void) {
    char dbg_buf[64];
    static uint8_t emg_btn_last_state = 1;
    uint8_t emg_btn_current = HAL_GPIO_ReadPin(SYS_EMG_STOP_PORT, SYS_EMG_STOP_PIN);

    if (emg_btn_current == GPIO_PIN_RESET && emg_btn_last_state == GPIO_PIN_SET) {
        if (elev.sys_mode == MODE_NORMAL) {
            elev.sys_mode = MODE_EMERGENCY;
            elev.is_moving = 0;
            elev.direction = DIR_STOP;
            stepMotor(8);
            sprintf(dbg_buf, "\r\n[EMG] !!! SYSTEM PAUSED BY EMERGENCY BUTTON !!!\r\n");
            HAL_UART_Transmit(&DEBUGGER_HANDLER, (uint8_t*)dbg_buf, strlen(dbg_buf), 10);
        } else {
            elev.sys_mode = MODE_NORMAL;
            sprintf(dbg_buf, "\r\n[EMG] System RESUMED to NORMAL MODE.\r\n");
            HAL_UART_Transmit(&DEBUGGER_HANDLER, (uint8_t*)dbg_buf, strlen(dbg_buf), 10);
        }
    }

    emg_btn_last_state = emg_btn_current;
}

/* =============================================================================
 * 물리 버튼 스캔 및 목적지 예약
 * ============================================================================= */
void scanPhysicalButtons(TIM_HandleTypeDef *htim) {
    char dbg_buf[64];
    scanEmergencyButton();
    if (elev.sys_mode == MODE_EMERGENCY) return;

    // --- [1] 외부 복도 호출 버튼 스캔 ---
    if (HAL_GPIO_ReadPin(BTN_HALL_UP1_PORT, BTN_HALL_UP1_PIN) == GPIO_PIN_RESET) {
        if (elev.outside_up_btns[1] == 0) { 
            elev.outside_up_btns[1] = 1;
            sprintf(dbg_buf, "[Button] Hall 1F UP Pressed!\r\n");
            HAL_UART_Transmit(&DEBUGGER_HANDLER, (uint8_t*)dbg_buf, strlen(dbg_buf), 10);
        }
    }
    if (HAL_GPIO_ReadPin(BTN_HALL_UP2_PORT, BTN_HALL_UP2_PIN) == GPIO_PIN_RESET) {
        if (elev.outside_up_btns[2] == 0) {
            elev.outside_up_btns[2] = 1;
            sprintf(dbg_buf, "[Button] Hall 2F UP Pressed!\r\n");
            HAL_UART_Transmit(&DEBUGGER_HANDLER, (uint8_t*)dbg_buf, strlen(dbg_buf), 10);
        }
    }
    if (HAL_GPIO_ReadPin(BTN_HALL_DN2_PORT, BTN_HALL_DN2_PIN) == GPIO_PIN_RESET) {
        if (elev.outside_down_btns[2] == 0) {
            elev.outside_down_btns[2] = 1;
            sprintf(dbg_buf, "[Button] Hall 2F DOWN Pressed!\r\n");
            HAL_UART_Transmit(&DEBUGGER_HANDLER, (uint8_t*)dbg_buf, strlen(dbg_buf), 10);
        }
    }
    if (HAL_GPIO_ReadPin(BTN_HALL_DN3_PORT, BTN_HALL_DN3_PIN) == GPIO_PIN_RESET) {
        if (elev.outside_down_btns[3] == 0) {
            elev.outside_down_btns[3] = 1;
            sprintf(dbg_buf, "[Button] Hall 3F DOWN Pressed!\r\n");
            HAL_UART_Transmit(&DEBUGGER_HANDLER, (uint8_t*)dbg_buf, strlen(dbg_buf), 10);
        }
    }

    // --- [2] 내부 카 목적층 버튼 스캔 ---
    if (HAL_GPIO_ReadPin(BTN_CAR_1_PORT, BTN_CAR_1_PIN) == GPIO_PIN_RESET) {
        if (elev.inside_btns[1] == 0) {
            elev.inside_btns[1] = 1;
            sprintf(dbg_buf, "[Button] Car Internal 1F Pressed!\r\n");
            HAL_UART_Transmit(&DEBUGGER_HANDLER, (uint8_t*)dbg_buf, strlen(dbg_buf), 10);
        }
    }
    
    if (HAL_GPIO_ReadPin(BTN_CAR_2_PORT, BTN_CAR_2_PIN) == GPIO_PIN_RESET) {
        if (elev.inside_btns[2] == 0) {
            if (RFID_IsAuthorized() == 1) {
                elev.inside_btns[2] = 1;
                RFID_ConsumeAuth(); 
                sprintf(dbg_buf, "[Button] Car Internal 2F Pressed! (Auth SUCCESS)\r\n");
                HAL_UART_Transmit(&DEBUGGER_HANDLER, (uint8_t*)dbg_buf, strlen(dbg_buf), 10);
            } else {
                sprintf(dbg_buf, "[Button] Car Internal 2F DENIED! (Need RFID)\r\n");
                HAL_UART_Transmit(&DEBUGGER_HANDLER, (uint8_t*)dbg_buf, strlen(dbg_buf), 10);
            }
        }
    }
    
    if (HAL_GPIO_ReadPin(BTN_CAR_3_PORT, BTN_CAR_3_PIN) == GPIO_PIN_RESET) {
        if (elev.inside_btns[3] == 0) {
            elev.inside_btns[3] = 1;
            sprintf(dbg_buf, "[Button] Car Internal 3F Pressed!\r\n");
            HAL_UART_Transmit(&DEBUGGER_HANDLER, (uint8_t*)dbg_buf, strlen(dbg_buf), 10);
        }
    }

    // --- [3] 수동 문 열림/닫힘 버튼 스캔 (PC5, PC6) ---
    // 이동 중이 아닐 때만 요청 플래그를 세워 Door_Process에서 처리합니다.
    if (HAL_GPIO_ReadPin(DOOR_OPEN_PORT, DOOR_OPEN_PIN) == GPIO_PIN_RESET) {
        if (!elev.is_moving) { 
            elev.door_open_request = 1; 
        }
    }
    
    if (HAL_GPIO_ReadPin(DOOR_CLOSE_PORT, DOOR_CLOSE_PIN) == GPIO_PIN_RESET) {
        if (!elev.is_moving) {
            elev.door_close_request = 1;
        }
    }
}

void scheduleNextDestination(TIM_HandleTypeDef *htim) {
    if (elev.is_moving || elev.sys_mode == MODE_EMERGENCY) return;

    for (int f = 1; f <= 3; f++) {
        if (elev.inside_btns[f] || elev.outside_up_btns[f] || elev.outside_down_btns[f]) {
            
            uint8_t current_dist = hultrasonic.distance;
            uint8_t is_already_at_destination = 0;

            if (getFloorFromDistance(current_dist) == f) {
                is_already_at_destination = 1;
            }

            if (is_already_at_destination) {
                elev.inside_btns[f] = 0;
                elev.outside_up_btns[f] = 0;
                elev.outside_down_btns[f] = 0;
                continue; 
            }

            elev.target_floor = f;
            startElevatorIfNeeded(htim);
            break; 
        }
    }
}

void scanButtonsAndSchedule(TIM_HandleTypeDef *htim) {
    static uint32_t last_btn_scan_time = 0;
    uint32_t current_time = HAL_GetTick();

    if (current_time - last_btn_scan_time >= 50) { 
        last_btn_scan_time = current_time;
        scanPhysicalButtons(htim);

        if (!elev.is_moving) {
            scheduleNextDestination(htim);
        }
    }
}
