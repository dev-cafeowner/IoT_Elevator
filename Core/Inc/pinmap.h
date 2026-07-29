#ifndef __PINMAP_H
#define __PINMAP_H

#include "stm32f4xx_hal.h"

/* ==============================================================================
 * 1. 주변장치 채널 할당 (PERIPHERAL CHANNELS)
 * ============================================================================== */

//  ESP01(WiFi) 채널
#define ESP01_INSTANCE         USART1
#define ESP01_HANDLER          huart1
 
// 시리얼모니터 디버깅 채널
#define DEBUGGER_INSTANCE         USART2
#define DEBUGGER_HANDLER          huart2

// 부저 채널
#define BUZZER_INSTANCE         TIM2
#define BUZZER_HANDLER          htim2
#define BUZZER_CHANNEL          TIM_CHANNEL_2

// 도어 채널
#define DOOR_INSTANCE         TIM3
#define DOOR_HANDLER          htim3
#define DOOR_CHANNEL          TIM_CHANNEL_3

// 초음파 센서 인풋 캡쳐 채널 (PA0)
#define ULTRASONIC_INSTANCE         TIM5
#define ULTRASONIC_HANDLER          htim5
#define ULTRASONIC_CHANNEL          TIM_CHANNEL_1

// 초음파 센서 딜레이 채널
#define ULTRASONIC_DELAY_INSTANCE   TIM10
#define ULTRASONIC_DELAY_HANDLER    htim10

// 스태퍼 모터 및 버튼 스캔 타이머
#define MOTOR_TIMER_INSTANCE        TIM11
#define MOTOR_TIMER_HANDLER         htim11

// RFID SPI 채널
#define RFID_INSTANCE        SPI1
#define RFID_HANDLER        hspi1

// LCD I2C 채널
#define LCD_INSTANCE      I2C1
#define LCD_HANDLER      hi2c1

// YL40 I2C 채널
#define YL40_INSTANCE      I2C2
#define YL40_HANDLER      hi2c2


/* ==============================================================================
 * 2. GPIO 핀 맵 정의 (GPIO PIN MAPPING)
 * ============================================================================== */

// 스탭 모터 구동 핀
#define MOTOR_IN1_PORT           GPIOB
#define MOTOR_IN1_PIN            GPIO_PIN_2

#define MOTOR_IN2_PORT           GPIOB
#define MOTOR_IN2_PIN            GPIO_PIN_1

#define MOTOR_IN3_PORT           GPIOB
#define MOTOR_IN3_PIN            GPIO_PIN_15

#define MOTOR_IN4_PORT           GPIOB
#define MOTOR_IN4_PIN            GPIO_PIN_14


// ECO LED
#define ECO_LED_PORT        GPIOA
#define ECO_LED_PIN         GPIO_PIN_8


// 비상벨 스위치
#define SYS_EMG_STOP_PORT        GPIOC
#define SYS_EMG_STOP_PIN         GPIO_PIN_8


// 외부 복도 승강기 호출 버튼 (Hall Buttons)
#define BTN_HALL_UP1_PORT        GPIOC
#define BTN_HALL_UP1_PIN         GPIO_PIN_10

#define BTN_HALL_UP2_PORT        GPIOC
#define BTN_HALL_UP2_PIN         GPIO_PIN_11

#define BTN_HALL_DN2_PORT        GPIOC
#define BTN_HALL_DN2_PIN         GPIO_PIN_12

#define BTN_HALL_DN3_PORT        GPIOD
#define BTN_HALL_DN3_PIN         GPIO_PIN_2


// 내부 카 타겟 층 버튼 (Car Buttons)
#define BTN_CAR_1_PORT           GPIOC
#define BTN_CAR_1_PIN            GPIO_PIN_9

#define BTN_CAR_2_PORT           GPIOB
#define BTN_CAR_2_PIN            GPIO_PIN_8

#define BTN_CAR_3_PORT           GPIOB
#define BTN_CAR_3_PIN            GPIO_PIN_9


// 문 열림 닫힘 버튼
#define DOOR_OPEN_PORT           GPIOC
#define DOOR_OPEN_PIN            GPIO_PIN_5

#define DOOR_CLOSE_PORT           GPIOC
#define DOOR_CLOSE_PIN            GPIO_PIN_6


// 초음파 센서 (HC-SR04)
#define HCSR04_TRIG_PORT         GPIOC
#define HCSR04_TRIG_PIN          GPIO_PIN_7


// RFID 모듈
#define RFID_RST_PORT            GPIOB
#define RFID_RST_PIN             GPIO_PIN_12

#define RFID_CS_PORT             GPIOB
#define RFID_CS_PIN              GPIO_PIN_13

// FND (7-Segment) 핀 맵
#define FND_A_PORT               GPIOC
#define FND_A_PIN                GPIO_PIN_0
#define FND_B_PORT               GPIOC
#define FND_B_PIN                GPIO_PIN_1
#define FND_C_PORT               GPIOC
#define FND_C_PIN                GPIO_PIN_2
#define FND_D_PORT               GPIOC
#define FND_D_PIN                GPIO_PIN_3
#define FND_E_PORT               GPIOC
#define FND_E_PIN                GPIO_PIN_4
#define FND_F_PORT               GPIOA
#define FND_F_PIN                GPIO_PIN_11
#define FND_G_PORT               GPIOA
#define FND_G_PIN                GPIO_PIN_12



#endif /* __PINMAP_H */