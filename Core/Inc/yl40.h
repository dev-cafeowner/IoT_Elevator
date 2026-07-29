#ifndef __YL40_H
#define __YL40_H

#include "stm32f4xx_hal.h"
#include "pinmap.h"


/* PCF8591 I2C 정의 */
#define PCF8591_ADDR        (0x48 << 1) // 0x90
#define PCF8591_CTRL_AIN0   0x00        // 조도 센서 채널
#define PCF8591_CTRL_AIN1   0x01        // 써미스터 채널

/* 하드웨어 조건 상수 정의 */
#define R_FIXED             1000.0f     // 상단 고정 저항: 1000 Ohm
#define R_25                9200.0f     // 25도일 때 역산된 써미스터 저항: 9200 Ohm
#define B_COEFFICIENT       3950.0f     // NTC 써미스터 B-계수
#define T_25                298.15f     // 25℃ 절대 온도 (273.15 + 25.0)

/**
 * @brief YL-40 센서 데이터 수집 구조체
 */
typedef struct {
    I2C_HandleTypeDef *hi2c; // 사용할 I2C 핸들러 포인터
    uint32_t last_tick;      // 논블로킹 타이머용 타임스탬프
    uint32_t interval_ms;    // 센서 갱신 주기 (ms)
    uint8_t sensor_state;    // 0: 조도 측정 단계, 1: 온도 측정 단계
    
    // 최종 결과 출력 데이터 저장소
    uint8_t light_intensity; 
    float celsius_temp;      
} YL40_HandleTypeDef;

/* 함수 프로토타입 선언 */
void YL40_Init(YL40_HandleTypeDef *hyl40, I2C_HandleTypeDef *hi2c, uint32_t interval_ms);
void YL40_Process(YL40_HandleTypeDef *hyl40);

#endif /* __YL40_H */