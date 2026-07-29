#include "buzzer.h"
#include "config.h"

// 타이머 핸들러 연결 (기존에 TIM2 채널2 사용)
extern TIM_HandleTypeDef htim2;

// 듀티비(Duty Cycle) 조절을 통한 볼륨 감소
void Buzzer_Play(uint16_t freq) {
    static uint8_t is_pwm_started = 0;
    
    // 타이머 PWM은 시스템 켜질 때 '딱 한 번만' 켭니다!
    if (!is_pwm_started) {
        HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
        is_pwm_started = 1;
    }

    if (freq == 0) {
        // 소리 끄기 (볼륨 0%)
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0); 
    } else {
        uint32_t pclk1 = HAL_RCC_GetPCLK1Freq() * 2;
        uint32_t prescaler = htim2.Init.Prescaler + 1;
        uint32_t timer_clock = pclk1 / prescaler;
        uint32_t arr = timer_clock / freq - 1;

        __HAL_TIM_SET_AUTORELOAD(&htim2, arr);
        
        // 🔈 [볼륨 조절 포인트]
        // 기존: arr / 2 (50% 듀티비 = 최대 볼륨, 매우 시끄러움)
        // 수정: arr / 20 (5% 듀티비 = 부드럽고 작은 볼륨)
        // 만약 이것도 크면 arr / 50, 작으면 arr / 10 으로 숫자를 조절하세요!
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, arr / 20); 
        __HAL_TIM_SET_COUNTER(&htim2, 0);
    }
}

// RFID 카드 인식 시 '삑!' 소리를 내는 함수
void Buzzer_Beep_RFID(void) {
    Buzzer_Play(2000); // 2000Hz 고음으로 '삑'
    HAL_Delay(100);    // 0.1초 유지
    Buzzer_Play(0);    // 소리 끄기
}

// 부저 멜로디 및 비상음 업데이트 함수 (main에서 루프마다 호출됨)
void Buzzer_Update(void) {
    static uint8_t last_sys_mode = 255; 
    static uint32_t emg_start_time = 0;
    uint32_t current_tick = HAL_GetTick();

    // 비상 상태 진입 순간 캐치 (1.8초 타이머 리셋용)
    if (elev.sys_mode == MODE_EMERGENCY && last_sys_mode != MODE_EMERGENCY) {
        emg_start_time = current_tick;
    }
    last_sys_mode = elev.sys_mode;

    // 1. 비상 모드 동작 (딱 1.8초간 삐뽀 울리고 꺼짐)
    if (elev.sys_mode == MODE_EMERGENCY) {
        uint32_t elapsed = current_tick - emg_start_time;

        if (elapsed < 1800) { // 1.8초 동안만 동작
            if ((elapsed / 300) % 2 == 0) {
                Buzzer_Play(800); // 삐 (고음)
            } else {
                Buzzer_Play(600); // 뽀 (저음)
            }
        } else {
            Buzzer_Play(0); // 1.8초 넘어가면 침묵 유지
        }
    } 
    // 2. 정상 모드 동작 (도착음 등)
    else {
        // 층 도착 시 '띵동' 소리 출력 로직
        if (elev.arrival_bell) {
            static uint32_t bell_start = 0;
            if (bell_start == 0) bell_start = current_tick;

            uint32_t t = current_tick - bell_start;
            if (t < 300) {
                Buzzer_Play(1046); // 띵 (도)
            } else if (t < 600) {
                Buzzer_Play(1318); // 동 (미)
            } else {
                Buzzer_Play(0);      // 노래 끝
                elev.arrival_bell = 0; // 도착 플래그 초기화
                bell_start = 0;
            }
        } else {
            // 평상시에는 듀티비 0%로 무한 침묵 유지
            Buzzer_Play(0);
        }
    }
}