#include "rfid.h"
#include "rc522.h"
#include <stdio.h>
#include "buzzer.h"

static uint8_t rfid_auth_flag = 0;
static uint32_t auth_timeout = 0;
static uint8_t card_id[5];

void RFID_Logic_Process(void) {
    // 1. 카드 인식 시도
    if (MFRC522_Check(card_id) == MI_OK) {
        rfid_printf("Card Detected! Access Granted for 5s.\r\n");
        rfid_auth_flag = 1;
        auth_timeout = HAL_GetTick();
        
        // ★ [여기가 방아쇠!] 카드가 인식되는 순간 LED(부저) 1초 켜기 함수 호출!
        Buzzer_Beep_RFID(); 
    }

    // 2. 5초 타임아웃 검사
    if (rfid_auth_flag && (HAL_GetTick() - auth_timeout > 5000)) {
        rfid_printf("Access Expired.\r\n");
        rfid_auth_flag = 0;
    }
}

// 다른 파일에서 인증 여부를 물어볼 때 사용
uint8_t RFID_IsAuthorized(void) {
    return rfid_auth_flag;
}

// 2층 버튼 눌러서 성공했을 때 권한 소모
void RFID_ConsumeAuth(void) {
    rfid_auth_flag = 0;
}