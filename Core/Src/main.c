/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <stdio.h>
#include <string.h>

#define MAIN_C_OWNER // config.h에서 elev 전역 인스턴스를 실제 메모리에 할당

#include "pinmap.h"
#include "config.h"
#include "rc522.h"
#include "lcd.h"
#include "buzzer.h"
#include "rfid.h"
#include "door.h"
#include "led.h"
#include "yl40.h"
#include "esp01_mqtt.h"
#include "ultra_sonic.h"
#include "stepper.h"
#include "button.h"
#include "fnd.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

// 전역 상태 및 주변장치 핸들 인스턴스
ESP01_HandleTypeDef hesp;
YL40_HandleTypeDef hyl40;
uint32_t last_pub_tick = 0;
uint32_t last_trig_time = 0;
uint32_t last_debug_time = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

// 타이머 인터럽트 콜백: 버튼 스캔과 스텝 모터 구동 처리
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == MOTOR_TIMER_INSTANCE) // TIM11
  {
    if (!elev.is_moving) {
      scanButtonsAndSchedule(htim); // 전체 버튼을 스캔하고 다음 목적지를 예약
    } else {
      scanEmergencyButton();
      moveStepperNonBlocking(); // 주행 중 1스텝씩 비동기 이동
    }
  }
}

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

int _write(int file, char *ptr, int len) {
  HAL_UART_Transmit(&DEBUGGER_HANDLER, (uint8_t *)ptr, len, 10);
  return len;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  MX_TIM10_Init();
  MX_I2C2_Init();
  MX_TIM11_Init();
  MX_USART1_UART_Init();
  MX_TIM3_Init();
  MX_TIM5_Init();
  /* USER CODE BEGIN 2 */

  setbuf(stdout, NULL); // printf 즉시 출력 설정
  printf("=================================\r\n");
  printf(" 003_Elevator System Integrated \r\n");
  printf("=================================\r\n");

  // 1. 엘리베이터 기본 상태 초기화
  elev.current_floor = 1;
  elev.sys_mode = MODE_NORMAL;
  
  // 2. 사용자 모듈 초기화
  MFRC522_Init();
  LCD_Init();
  YL40_Init(&hyl40, &YL40_HANDLER, 500); 
  ESP01_Init(&hesp, &ESP01_HANDLER, &DEBUGGER_HANDLER);
  Door_Init(&DOOR_HANDLER);


  // 3. 타이머 및 센서 동작 시작
  HAL_TIM_Base_Start(&ULTRASONIC_DELAY_HANDLER); // TIM10
  HAL_TIM_IC_Start_IT(&ULTRASONIC_HANDLER, ULTRASONIC_CHANNEL); // TIM3
  HAL_TIM_Base_Start_IT(&MOTOR_TIMER_HANDLER); // TIM11

  last_pub_tick = HAL_GetTick();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    
    uint32_t current_tick = HAL_GetTick();

    /* --- [1] 센서 데이터 수집 및 통신 처리 --- */
    YL40_Process(&hyl40);
    static uint8_t temp_emergency_active = 0;
    if (hyl40.celsius_temp >= 50.0f && temp_emergency_active == 0) {
      temp_emergency_active = 1;
      elev.sys_mode = MODE_EMERGENCY;
      elev.is_moving = 0;
      elev.direction = DIR_STOP;
      stepMotor(8);
      printf("\r\n[EMG] Temperature threshold exceeded: %.1fC\r\n", hyl40.celsius_temp);
    } else if (hyl40.celsius_temp < 50.0f && temp_emergency_active == 1) {
      temp_emergency_active = 0;
      if (elev.sys_mode == MODE_EMERGENCY) {
        elev.sys_mode = MODE_NORMAL;
        printf("\r\n[EMG] Temperature recovered: %.1fC\r\n", hyl40.celsius_temp);
      }
    }
  
    ESP01_Process(&hesp);

    // 60ms 간격으로 초음파 트리거 발사
    if (current_tick - last_trig_time >= 60) {
      last_trig_time = current_tick;
      HCSR04_TRIG();
    }

    /* --- [2] 엘리베이터 제어 로직 갱신 --- */
    Door_Process(&DOOR_HANDLER); // 도어 상태 처리
    processEcoMode();
    Buzzer_Update();             // 부저 멜로디 갱신
    RFID_Logic_Process();        // RFID 인증 관리
    LCD_UpdateDisplay();         // UI 갱신
    FND_Display_Floor(elev.current_floor); // 현재 층 FND 표시

    /* --- [3] 시스템 통합 연동 및 데이터 처리 --- */
      hesp.current_temperature = hyl40.celsius_temp;
    // 3-1. MQTT 서버에 주기적으로 환경 데이터 Publish
    if (current_tick - last_pub_tick >= 1000) {
      last_pub_tick = current_tick;
      if(hesp.state == ESP_STATE_READY && hesp.is_mqtt_connected) {
        ESP01_Request_State_Change(&hesp, ESP_STATE_MQTT_PUBLISH_SEND);
      }
    }

    // 3-2. MQTT 원격 호출 명령 처리
    if (hesp.call_requested) {
      hesp.call_requested = 0; 
      if (hesp.target_floor >= 1 && hesp.target_floor <= 3) {
        requestCarCall(hesp.target_floor); // 내부 호출과 동일하게 이동 예약
      }
    }

    // 3-3. 시리얼 모니터링 디버그 출력
    if (current_tick - last_debug_time >= 1000) {
      last_debug_time = current_tick;
      printf("[Status] Cur: %dF | Tar: %dF | Moving: %s | Dist: %d mm | Temp: %.1fC\r\n",
        elev.current_floor, elev.target_floor,
        (elev.is_moving ? (elev.direction == DIR_UP ? "UP" : "DOWN") : "STOP"),
        hultrasonic.distance, hyl40.celsius_temp);
    }

    HAL_Delay(1); // 루프 안정화
    
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 100;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
