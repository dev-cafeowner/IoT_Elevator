#ifndef __ESP01_MQTT_H__
#define __ESP01_MQTT_H__

#include "config.h"
#include "main.h"
#include "pinmap.h"


#define RING_BUFFER_SIZE 256

typedef enum {
    ESP_STATE_IDLE = 0,
    ESP_STATE_INIT_AT,
    ESP_STATE_SET_MODE,
    ESP_STATE_CONNECT_AP,
    
    ESP_STATE_CONNECT_TCP,
    ESP_STATE_CONNECT_TCP_WAIT,
    
    ESP_STATE_MQTT_CONNECT_SEND,
    ESP_STATE_MQTT_CONNECT_WAIT_READY,
    ESP_STATE_MQTT_CONNECT_PACKET,
    ESP_STATE_MQTT_SUBSCRIBE_SEND,
    ESP_STATE_MQTT_SUBSCRIBE_WAIT_READY,
    ESP_STATE_MQTT_SUBSCRIBE_PACKET,
    
    ESP_STATE_READY, 
    
    ESP_STATE_MQTT_PUBLISH_SEND,
    ESP_STATE_MQTT_PUBLISH_WAIT_READY,
    ESP_STATE_MQTT_PUBLISH_PACKET,
    
    ESP_STATE_ERROR
} ESP_State_t;

typedef struct {
    UART_HandleTypeDef *huart_esp;   
    UART_HandleTypeDef *huart_debug; 
    
    uint8_t ring_buffer[RING_BUFFER_SIZE];
    volatile uint16_t head;
    volatile uint16_t tail;
    uint8_t rx_tmp_data;             
    uint8_t debug_rx_tmp;            

    ESP_State_t state;               
    uint32_t state_timestamp;        
    
    uint8_t is_wifi_connected;       
    uint8_t is_tcp_connected;        
    uint8_t is_mqtt_connected;       

    // [추가 및 보완] 엘리베이터 제어 및 센서 연동 데이터
    float current_temperature;       // YL-40 연동 온도 데이터
    uint8_t target_floor;            // 수신된 호출 목표 층
    uint8_t call_requested;          // 호출 명령 수신 플래그 (1: 처리 필요)
} ESP01_HandleTypeDef;

void ESP01_Init(ESP01_HandleTypeDef *hesp, UART_HandleTypeDef *huart_esp, UART_HandleTypeDef *huart_debug);
void ESP01_Process(ESP01_HandleTypeDef *hesp);
void ESP01_Receive_Handler(ESP01_HandleTypeDef *hesp);
void ESP01_Request_State_Change(ESP01_HandleTypeDef *hesp, ESP_State_t target_state);

// [추가] 외부 센서 데이터를 가득 담아 Publish를 요청하는 함수
void ESP01_Send_Temperature(ESP01_HandleTypeDef *hesp, float temp);

// ESP-01 WiFi 디버그 프린트 매크로
#define esp_printf(fmt, ...) printf("[WiFi] " fmt, ##__VA_ARGS__)

#endif /* __ESP01_MQTT_H__ */