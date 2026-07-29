#include "yl40.h"
#include <math.h>

/**
 * @brief PCF8591 내부 로직 전용 ADC Read 함수 (정적 함수 제한)
 */
static uint8_t PCF8591_ReadADC(I2C_HandleTypeDef *hi2c, uint8_t channel_ctrl)
{
    uint8_t buf[2] = {0,};

    // 1. 읽고자 하는 채널 설정 전송
    if (HAL_I2C_Master_Transmit(hi2c, PCF8591_ADDR, &channel_ctrl, 1, 10) != HAL_OK)
    {
        return 0;
    }
    // 2. 데이터 읽기 (첫 바이트 Dummy Read 자동 처리 및 연속 수신)
    if (HAL_I2C_Master_Receive(hi2c, PCF8591_ADDR, buf, 2, 10) != HAL_OK)
    {
        return 0;
    }

    return buf[1]; 
}

/**
 * @brief NTC 써미스터 ADC 값을 섭씨 온도로 환산 처리 (정적 함수 제한)
 */
static float Convert_To_Temperature(uint8_t adc_raw)
{
    // 로그 연산 시 분모 분자 0 방지 예외 처리
    if (adc_raw <= 0) adc_raw = 1;
    if (adc_raw >= 255) adc_raw = 254;

    // 회로 분배 법칙 역산 연산 수행
    // R_thermistor = (ADC * R_FIXED) / (255 - ADC)
    float r_thermistor = ((float)adc_raw * R_FIXED) / (255.0f - (float)adc_raw);

    // B-parameter 물리 법칙 공식 연산 (math.h의 logf 활용)
    float k_temp = 1.0f / ((1.0f / T_25) + (1.0f / B_COEFFICIENT) * logf(r_thermistor / R_25));

    // 절대 온도 -> 섭씨 변환
    return (k_temp - 273.15f);
}

/**
 * @brief YL-40 구조체 데이터 초기화 함수
 */
void YL40_Init(YL40_HandleTypeDef *hyl40, I2C_HandleTypeDef *hi2c, uint32_t interval_ms)
{
    hyl40->hi2c = hi2c;
    hyl40->interval_ms = interval_ms;
    hyl40->last_tick = HAL_GetTick();
    hyl40->sensor_state = 0;
    hyl40->light_intensity = 0;
    hyl40->celsius_temp = 0.0f;
}

/**
 * @brief 논블로킹 방식으로 메인 룹에서 지속 호출되는 상태 제어 함수
 */
void YL40_Process(YL40_HandleTypeDef *hyl40)
{
    uint32_t current_tick = HAL_GetTick();

    // 사용자가 정의한 interval_ms(예: 500ms)가 지났는지 체크 (논블로킹 핵심)
    if (current_tick - hyl40->last_tick >= hyl40->interval_ms)
    {
        hyl40->last_tick = current_tick;

        // State Machine 방식을 이용하여 채널 변경 시 생길 수 있는 I2C 간섭 예방 및 순차 처리
        if (hyl40->sensor_state == 0)
        {
            // 1. 조도 읽기 수행
            uint8_t raw_light = PCF8591_ReadADC(hyl40->hi2c, PCF8591_CTRL_AIN0);
            hyl40->light_intensity = 255 - raw_light;
            
            // 다음 실행 주기에는 온도 채널을 읽도록 상태 스위칭
            hyl40->sensor_state = 1;
        }
        else
        {
            // 2. 온도 읽기 및 변환 수행
            uint8_t raw_temp = PCF8591_ReadADC(hyl40->hi2c, PCF8591_CTRL_AIN1);
            hyl40->celsius_temp = Convert_To_Temperature(raw_temp);
            
            // 다음 실행 주기에는 다시 조도 채널을 읽도록 복귀
            hyl40->sensor_state = 0;
        }
    }
}