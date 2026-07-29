#include "lcd.h"
#include <stdio.h>
#include <string.h>
#include "rfid.h" 

// I2C 핸들러
extern I2C_HandleTypeDef hi2c1;  
#define SLAVE_ADDRESS_LCD 0x4E 

/* =========================================================
   [1] LCD 하드웨어 제어 함수 (I2C 통신)
   ========================================================= */
void lcd_send_cmd (char cmd) {
    char data_u, data_l;
    uint8_t data_t[4];
    data_u = (cmd & 0xf0);
    data_l = ((cmd << 4) & 0xf0);
    data_t[0] = data_u | 0x0C;  //en=1, rs=0
    data_t[1] = data_u | 0x08;  //en=0, rs=0
    data_t[2] = data_l | 0x0C;  //en=1, rs=0
    data_t[3] = data_l | 0x08;  //en=0, rs=0
    HAL_I2C_Master_Transmit(&hi2c1, SLAVE_ADDRESS_LCD, (uint8_t *) data_t, 4, 100);
}

void lcd_send_data (char data) {
    char data_u, data_l;
    uint8_t data_t[4];
    data_u = (data & 0xf0);
    data_l = ((data << 4) & 0xf0);
    data_t[0] = data_u | 0x0D;  //en=1, rs=1
    data_t[1] = data_u | 0x09;  //en=0, rs=1
    data_t[2] = data_l | 0x0D;  //en=1, rs=1
    data_t[3] = data_l | 0x09;  //en=0, rs=1
    HAL_I2C_Master_Transmit(&hi2c1, SLAVE_ADDRESS_LCD, (uint8_t *) data_t, 4, 100);
}

void lcd_put_cur(int row, int col) {
    switch (row) {
        case 0: col |= 0x80; break;
        case 1: col |= 0xC0; break;
    }
    lcd_send_cmd (col);
}

void lcd_clear (void) {
    lcd_send_cmd (0x01); // 전체 지우기
    HAL_Delay(2);
}

void lcd_send_string (char *str) {
    while (*str) lcd_send_data (*str++);
}

void LCD_Init(void) {
    HAL_Delay(50);
    lcd_send_cmd (0x30); HAL_Delay(5);
    lcd_send_cmd (0x30); HAL_Delay(1);
    lcd_send_cmd (0x30); HAL_Delay(10);
    lcd_send_cmd (0x20); HAL_Delay(10);

    lcd_send_cmd (0x28); HAL_Delay(1);
    lcd_send_cmd (0x08); HAL_Delay(1);
    lcd_send_cmd (0x01); HAL_Delay(2); // 화면 클리어
    lcd_send_cmd (0x06); HAL_Delay(1);
    lcd_send_cmd (0x0C); HAL_Delay(1); // 디스플레이 ON, 커서 OFF
}

/* =========================================================
   [2] 16x2 스마트 UI 상태 업데이트 함수 (. .. ... 애니메이션)
   ========================================================= */
void LCD_UpdateDisplay(void) {
    // 이전 상태 기억용 변수들
    static SystemMode prev_mode = 99;
    static int prev_floor = -1;
    static int prev_target = -1;
    static int prev_moving = -1;
    static uint8_t prev_auth = 99;
    static uint8_t prev_door = 99;

    // 애니메이션(. .. ...) 타이머용 변수들
    static uint32_t last_anim_tick = 0;
    static uint8_t anim_step = 0;
    uint8_t anim_changed = 0;

    uint32_t current_tick = HAL_GetTick();
    
    // 0.5초(500ms)마다 애니메이션 틱 변경 (0 -> 1 -> 2 -> 3 반복)
    if (current_tick - last_anim_tick >= 500) {
        last_anim_tick = current_tick;
        anim_step = (anim_step + 1) % 4; 
        anim_changed = 1;
    }

    uint8_t current_auth = RFID_IsAuthorized();

    // 상태가 변했거나, 0.5초가 지나서 점(.) 개수를 바꿔야 할 때만 I2C 전송 (과부하 방지)
    if (prev_mode != elev.sys_mode || 
        prev_floor != elev.current_floor || 
        prev_target != elev.target_floor ||
        prev_moving != elev.is_moving ||
        prev_door != elev.is_door_opened ||
        prev_auth != current_auth ||
        anim_changed) 
    {
        // 상태 동기화
        prev_mode = elev.sys_mode;
        prev_floor = elev.current_floor;
        prev_target = elev.target_floor;
        prev_moving = elev.is_moving;
        prev_door = elev.is_door_opened;
        prev_auth = current_auth;

        char line1[21] = {0};
        char line2[21] = {0};

        // 점(.) 애니메이션 문자열 세팅
        const char* dots = (anim_step == 0) ? "   " :
                           (anim_step == 1) ? ".  " :
                           (anim_step == 2) ? ".. " : "...";

        // ----------------------------------------------------
        // [1번째 줄 세팅] : 층수 정보 
        // ----------------------------------------------------
        if (elev.sys_mode == MODE_EMERGENCY) {
            sprintf(line1, "!!! DANGER !!!  ");
        } else if (elev.is_moving) {
            // 이동 중일 땐 "출발층 -> 도착층"을 보여줌
            sprintf(line1, "Floor: %dF -> %dF ", elev.current_floor, elev.target_floor);
        } else {
            // 대기 중일 땐 현재 층만 띄움
            sprintf(line1, "Current: %dF      ", elev.current_floor);
        }

        // ----------------------------------------------------
        // [2번째 줄 세팅] : 실시간 동작 및 애니메이션
        // ----------------------------------------------------
        if (elev.sys_mode == MODE_EMERGENCY) {
            sprintf(line2, "!! EMERGENCY !! ");
        } else if (current_auth == 1) {
            sprintf(line2, "ACCESS GRANTED!!");
        } else if (elev.is_door_opened) {
            sprintf(line2, "Door Opened %s ", dots);
        } else if (elev.is_moving) {
            if (elev.direction == DIR_UP) {
                sprintf(line2, "Going UP %s    ", dots);
            } else {
                sprintf(line2, "Going DOWN %s  ", dots);
            }
        } else {
            sprintf(line2, "Standby %s     ", dots);
        }

        // 완성된 1줄과 2줄을 LCD로 전송
        lcd_put_cur(0, 0);
        lcd_send_string(line1);
        
        lcd_put_cur(1, 0);
        lcd_send_string(line2);
    }
}