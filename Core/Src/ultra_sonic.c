#include "ultra_sonic.h"
#include <string.h>

#define FILTER_WINDOW_SIZE 5 

static uint16_t distance_buffer[FILTER_WINDOW_SIZE] = {0};
static uint8_t buffer_index = 0;
static uint8_t buffer_count = 0;
static uint8_t is_first_capture = 1;

void HCSR04_TRIG(void)
{
    if (hultrasonic.trig_state == 0)
    {
        __HAL_TIM_ENABLE_IT(&ULTRASONIC_HANDLER, TIM_IT_CC3);
        HAL_GPIO_WritePin(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN, GPIO_PIN_SET);
        __HAL_TIM_SET_COUNTER(&ULTRASONIC_DELAY_HANDLER, 0);
        hultrasonic.trig_state = 1;
    }
    else if (hultrasonic.trig_state == 1)
    {
        if (__HAL_TIM_GET_COUNTER(&ULTRASONIC_DELAY_HANDLER) >= 10) 
        {
            HAL_GPIO_WritePin(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN, GPIO_PIN_RESET);
            hultrasonic.trig_state = 0; 
        }
    }
}

void handle_Ultrasonic_Capture(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == ULTRASONIC_INSTANCE)
    {
        if (hultrasonic.captureFlag == 0) 
        {
            hultrasonic.IC_Value1 = HAL_TIM_ReadCapturedValue(htim, ULTRASONIC_CHANNEL);
            hultrasonic.captureFlag = 1;
            __HAL_TIM_SET_CAPTUREPOLARITY(htim, ULTRASONIC_CHANNEL, TIM_INPUTCHANNELPOLARITY_FALLING);
        }
        else if (hultrasonic.captureFlag == 1) 
        {
            hultrasonic.IC_Value2 = HAL_TIM_ReadCapturedValue(htim, ULTRASONIC_CHANNEL);
            hultrasonic.echoTime = (uint16_t)(hultrasonic.IC_Value2 - hultrasonic.IC_Value1);

            uint16_t raw_distance = (uint16_t)(((uint32_t)hultrasonic.echoTime * 10) / 58);
            
            if (raw_distance > 0 && raw_distance <= 4000) {
                uint16_t current_median_distance = 0;
                
                if (is_first_capture) {
                    current_median_distance = raw_distance;
                    for (int i = 0; i < FILTER_WINDOW_SIZE; i++) {
                        distance_buffer[i] = raw_distance;
                    }
                    buffer_count = FILTER_WINDOW_SIZE;
                    is_first_capture = 0;
                } else {
                    distance_buffer[buffer_index] = raw_distance;
                    buffer_index = (buffer_index + 1) % FILTER_WINDOW_SIZE;
                    if (buffer_count < FILTER_WINDOW_SIZE) buffer_count++;

                    uint16_t sorted_buffer[FILTER_WINDOW_SIZE];
                    memcpy(sorted_buffer, distance_buffer, sizeof(uint16_t) * buffer_count);

                    for (int i = 0; i < buffer_count - 1; i++) {
                        for (int j = 0; j < buffer_count - 1 - i; j++) {
                            if (sorted_buffer[j] > sorted_buffer[j + 1]) {
                                uint16_t temp = sorted_buffer[j];
                                sorted_buffer[j] = sorted_buffer[j + 1];
                                sorted_buffer[j + 1] = temp;
                            }
                        }
                    }
                    current_median_distance = sorted_buffer[buffer_count / 2];
                }

                hultrasonic.distance = current_median_distance;
            }

            hultrasonic.captureFlag = 0;
            __HAL_TIM_SET_CAPTUREPOLARITY(&ULTRASONIC_HANDLER, ULTRASONIC_CHANNEL, TIM_INPUTCHANNELPOLARITY_RISING);
            __HAL_TIM_DISABLE_IT(&ULTRASONIC_HANDLER, TIM_IT_CC3);
            
            update_Elevator_Floor_And_Human();
        }
    }
}

uint8_t getFloorFromDistance(uint16_t distance) {
    if (distance <= (DIST_3F_TARGET + DIST_MARGIN)) return 3;
    if (distance >= (DIST_2F_TARGET - DIST_MARGIN) && distance <= (DIST_2F_TARGET + DIST_MARGIN)) return 2;
    if (distance >= (DIST_1F_TARGET - DIST_MARGIN)) return 1;
    return 0; 
}

void update_Elevator_Floor_And_Human(void)
{
    uint8_t detected_floor = getFloorFromDistance(hultrasonic.distance);
    
    if (detected_floor != 0) {
        elev.current_floor = detected_floor;
    }
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == ULTRASONIC_INSTANCE) 
    {
        handle_Ultrasonic_Capture(htim);
    }
}