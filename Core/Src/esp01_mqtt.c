#include "main.h"
#include "esp01_mqtt.h"
#include "wifi_config.h"
#include "yl40.h"  // YL-40 구조체 타입을 인식할 수 있도록 헤더 포함
#include <string.h>
#include <stdio.h>

// 문자열 상수 명시적 관리
static const char AT_CMD[]             = "AT\r\n";
static const char AT_MODE_SET[]        = "AT+CWMODE=1\r\n";
static const char AT_AP_CONNECT[]      = "AT+CWJAP=\"" WIFI_SSID "\",\"" WIFI_PASSWORD "\"\r\n";
static const char AT_TCP_CONNECT[]     = "AT+CIPSTART=\"TCP\",\"broker.emqx.io\",1883\r\n";
static const char AT_MUX_SINGLE[]      = "AT+CIPMUX=0\r\n";

static const char AT_SEND_CONN[]       = "AT+CIPSEND=28\r\n";
static const char AT_SEND_SUB[]        = "AT+CIPSEND=28\r\n";

// 정적 MQTT 바이너리 패킷 데이터 정의
static const uint8_t pkt_connect[28] = {
    0x10, 0x1A, 0x00, 0x04, 'M', 'Q', 'T', 'T', 0x04, 0x02, 0x00, 0x3C,
    0x00, 0x0E, 's', 't', 'm', '3', '2', '_', 'e', 'l', 'e', 'v', 'a', 't', 'o', 'r'
};

static const uint8_t pkt_subscribe[28] = {
    0x82, 0x1A, 0x00, 0x01, 0x00, 0x15,
    'e', 'l', 'e', 'v', 'a', 't', 'o', 'r', '/', 'c', 'o', 'n', 't', 'r', 'o', 'l', '/', 'c', 'a', 'l', 'l',
    0x00
};

// 공유기 중복 송신 차단용 로컬 플래그
static uint8_t ap_cmd_sent = 0;
// '>' 기호 포착 상태 공유용 변수
static volatile uint8_t ready_signal_detected = 0;

// 링버퍼 데이터 팝 함수
static uint8_t RingBuffer_Pop(ESP01_HandleTypeDef *hesp, uint8_t *out_data) {
    if (hesp->head == hesp->tail) return 0;
    *out_data = hesp->ring_buffer[hesp->tail];
    hesp->tail = (hesp->tail + 1) % RING_BUFFER_SIZE;
    return 1;
}

static void ESP01_Parse_Control_Json(ESP01_HandleTypeDef *hesp, const char *json) {
    char *floor_ptr = strstr(json, "\"floor\":");
    if (floor_ptr == NULL) {
        return;
    }

    floor_ptr += 8;
    while (*floor_ptr == ' ' || *floor_ptr == '"') {
        floor_ptr++;
    }

    int floor_val = *floor_ptr - '0';
    if (floor_val >= 1 && floor_val <= 3) {
        hesp->target_floor = floor_val;
        hesp->call_requested = 1;
        printf("\r\n[MQTT] Remote Call Parsed: %dF\r\n", floor_val);
    }
}

// 링버퍼 실시간 파싱 및 네트워크 상태 가드/특수 기호 일원화 처리
static void ESP01_Parse_Incoming_Data(ESP01_HandleTypeDef *hesp) {
    uint8_t ch;
    static char parse_buf[128]; // 만약을 위해 버퍼를 128로 넉넉하게 확장
    static uint8_t buf_idx = 0;
    static char json_buf[96];
    static uint8_t json_idx = 0;
    static uint8_t json_collecting = 0;

    while (RingBuffer_Pop(hesp, &ch)) {
        HAL_UART_Transmit(hesp->huart_debug, &ch, 1, 10);

        if (ch == '>') {
            ready_signal_detected = 1;
            continue;
        }

        if (ch == '{') {
            json_collecting = 1;
            json_idx = 0;
            memset(json_buf, 0, sizeof(json_buf));
        }

        if (json_collecting) {
            if (json_idx < sizeof(json_buf) - 1) {
                json_buf[json_idx++] = (char)ch;
            }

            if (ch == '}') {
                json_buf[json_idx] = '\0';
                ESP01_Parse_Control_Json(hesp, json_buf);
                json_collecting = 0;
                json_idx = 0;
            }
        }

        if (ch != '\r' && ch != '\n') {
            if (buf_idx < sizeof(parse_buf) - 1) {
                parse_buf[buf_idx++] = ch;
            }

            if (ch == '}') {
                parse_buf[buf_idx] = '\0';
                
                if (strstr(parse_buf, "elevator/control/call") != NULL) {
                    ESP01_Parse_Control_Json(hesp, parse_buf);
                }
                buf_idx = 0; 
                memset(parse_buf, 0, sizeof(parse_buf));
            }
        } else if (buf_idx > 0) {
            parse_buf[buf_idx] = '\0';

            if (strstr(parse_buf, "WIFI GOT IP") != NULL) {
                hesp->is_wifi_connected = 1;
            } else if (strstr(parse_buf, "WIFI DISCONNECT") != NULL) {
                hesp->is_wifi_connected = 0;
                hesp->is_tcp_connected = 0;
                hesp->is_mqtt_connected = 0;
            } 
            else if (strstr(parse_buf, "CONNECT") != NULL && strstr(parse_buf, "WIFI") == NULL && strstr(parse_buf, "AT+CIPSTART") == NULL) {
                hesp->is_tcp_connected = 1;
            } else if (strstr(parse_buf, "CLOSED") != NULL) {
                hesp->is_tcp_connected = 0;
                hesp->is_mqtt_connected = 0;
            }

            buf_idx = 0; 
            memset(parse_buf, 0, sizeof(parse_buf));
        }
    }
}

void ESP01_Init(ESP01_HandleTypeDef *hesp, UART_HandleTypeDef *huart_esp, UART_HandleTypeDef *huart_debug) {
    memset(hesp, 0, sizeof(ESP01_HandleTypeDef));
    hesp->huart_esp = huart_esp;
    hesp->huart_debug = huart_debug;
    
    hesp->state = ESP_STATE_INIT_AT; 
    hesp->state_timestamp = HAL_GetTick();
    
    hesp->is_wifi_connected = 0;
    hesp->is_tcp_connected = 0;
    hesp->is_mqtt_connected = 0;
    ap_cmd_sent = 0;
    ready_signal_detected = 0;

    HAL_UART_Receive_IT(hesp->huart_esp, &(hesp->rx_tmp_data), 1);
}

void ESP01_Receive_Handler(ESP01_HandleTypeDef *hesp) {
    uint16_t next_head = (hesp->head + 1) % RING_BUFFER_SIZE;
    if (next_head != hesp->tail) {
        hesp->ring_buffer[hesp->head] = hesp->rx_tmp_data;
        hesp->head = next_head;
    }
    HAL_UART_Receive_IT(hesp->huart_esp, &(hesp->rx_tmp_data), 1);
}

void ESP01_Request_State_Change(ESP01_HandleTypeDef *hesp, ESP_State_t target_state) {
    if(hesp->state == ESP_STATE_READY) {
        hesp->state = target_state;
        hesp->state_timestamp = HAL_GetTick();
        ready_signal_detected = 0;
    }
}

// 상태 머신 프로세서
void ESP01_Process(ESP01_HandleTypeDef *hesp) {
    ESP01_Parse_Incoming_Data(hesp);

    switch (hesp->state) {
        case ESP_STATE_IDLE: break;
        case ESP_STATE_INIT_AT:
            if (HAL_GetTick() - hesp->state_timestamp >= 1000) {
                HAL_UART_Transmit(hesp->huart_esp, (uint8_t*)AT_CMD, strlen(AT_CMD), 10);
                hesp->state = ESP_STATE_SET_MODE;
                hesp->state_timestamp = HAL_GetTick();
            }
            break;
        case ESP_STATE_SET_MODE:
            if (HAL_GetTick() - hesp->state_timestamp >= 1000) {
                HAL_UART_Transmit(hesp->huart_esp, (uint8_t*)AT_MODE_SET, strlen(AT_MODE_SET), 10);
                hesp->state = (hesp->is_wifi_connected) ? ESP_STATE_CONNECT_TCP : ESP_STATE_CONNECT_AP;
                hesp->state_timestamp = HAL_GetTick();
            }
            break;
        case ESP_STATE_CONNECT_AP:
            if (!ap_cmd_sent && (HAL_GetTick() - hesp->state_timestamp >= 1000)) {
                HAL_UART_Transmit(hesp->huart_esp, (uint8_t*)AT_AP_CONNECT, strlen(AT_AP_CONNECT), 10);
                ap_cmd_sent = 1; 
                hesp->state_timestamp = HAL_GetTick();
            }
            if (hesp->is_wifi_connected) {
                hesp->state = ESP_STATE_CONNECT_TCP;
                hesp->state_timestamp = HAL_GetTick();
            }
            break;
        case ESP_STATE_CONNECT_TCP:
            if (HAL_GetTick() - hesp->state_timestamp >= 1500) {
                if (hesp->is_tcp_connected) {
                    hesp->state = ESP_STATE_MQTT_CONNECT_SEND;
                } else {
                    HAL_UART_Transmit(hesp->huart_esp, (uint8_t*)AT_MUX_SINGLE, strlen(AT_MUX_SINGLE), 10);
                    hesp->state_timestamp = HAL_GetTick();
                    hesp->state = ESP_STATE_CONNECT_TCP_WAIT;
                }
            }
            break;
        case ESP_STATE_CONNECT_TCP_WAIT:
            if ((HAL_GetTick() - hesp->state_timestamp) >= 200) {
                HAL_UART_Transmit(hesp->huart_esp, (uint8_t*)AT_TCP_CONNECT, strlen(AT_TCP_CONNECT), 10);
                hesp->state = ESP_STATE_MQTT_CONNECT_SEND;
                hesp->state_timestamp = HAL_GetTick(); 
            }
            break;
        case ESP_STATE_MQTT_CONNECT_SEND:
            if (hesp->is_tcp_connected) {
                ready_signal_detected = 0;
                HAL_UART_Transmit(hesp->huart_esp, (uint8_t*)AT_SEND_CONN, strlen(AT_SEND_CONN), 10);
                hesp->state_timestamp = HAL_GetTick();
                hesp->state = ESP_STATE_MQTT_CONNECT_WAIT_READY;
            }
            break;
        case ESP_STATE_MQTT_CONNECT_WAIT_READY:
            if (ready_signal_detected) hesp->state = ESP_STATE_MQTT_CONNECT_PACKET;
            else if ((HAL_GetTick() - hesp->state_timestamp) > 3000) hesp->state = ESP_STATE_ERROR;
            break;
        case ESP_STATE_MQTT_CONNECT_PACKET:
            HAL_UART_Transmit(hesp->huart_esp, (uint8_t*)pkt_connect, sizeof(pkt_connect), 50);
            hesp->state = ESP_STATE_MQTT_SUBSCRIBE_SEND;
            hesp->state_timestamp = HAL_GetTick();
            break;
        case ESP_STATE_MQTT_SUBSCRIBE_SEND:
            if (HAL_GetTick() - hesp->state_timestamp >= 1500) {
                ready_signal_detected = 0;
                HAL_UART_Transmit(hesp->huart_esp, (uint8_t*)AT_SEND_SUB, strlen(AT_SEND_SUB), 10);
                hesp->state_timestamp = HAL_GetTick();
                hesp->state = ESP_STATE_MQTT_SUBSCRIBE_WAIT_READY;
            }
            break;
        case ESP_STATE_MQTT_SUBSCRIBE_WAIT_READY:
            if (ready_signal_detected) hesp->state = ESP_STATE_MQTT_SUBSCRIBE_PACKET;
            else if ((HAL_GetTick() - hesp->state_timestamp) > 3000) hesp->state = ESP_STATE_ERROR;
            break;
        case ESP_STATE_MQTT_SUBSCRIBE_PACKET:
            HAL_UART_Transmit(hesp->huart_esp, (uint8_t*)pkt_subscribe, sizeof(pkt_subscribe), 50);
            hesp->is_mqtt_connected = 1;
            hesp->state = ESP_STATE_READY;
            break;
        case ESP_STATE_READY: break;

        // --- MQTT PUBLISH SEQUENCE (temp 변수명 적용) ---
        case ESP_STATE_MQTT_PUBLISH_SEND:
            ready_signal_detected = 0;
            char json_data[128]; 
            float temp_val = hesp->current_temperature;
            int t_int = (int)temp_val;
            int t_frac = (int)((temp_val - (float)t_int) * 10.0f);
            snprintf(json_data, sizeof(json_data), "{\"temperature\":%d.%d,\"unit\":\"C\",\"current_floor\":%d,\"emergency\":%d}", 
                     t_int, t_frac, elev.current_floor, (elev.sys_mode == MODE_EMERGENCY ? 1 : 0)); 
            
            uint8_t json_len = strlen(json_data);
            uint8_t mqtt_header[19];
            mqtt_header[0] = 0x30; mqtt_header[1] = (uint8_t)(2 + 15 + json_len); mqtt_header[2] = 0x00; mqtt_header[3] = 0x0F;
            memcpy(&mqtt_header[4], "elevator/status", 15);
            
            char at_cipsend_buf[32];
            snprintf(at_cipsend_buf, sizeof(at_cipsend_buf), "AT+CIPSEND=%d\r\n", 19 + json_len);
            HAL_UART_Transmit(hesp->huart_esp, (uint8_t*)at_cipsend_buf, strlen(at_cipsend_buf), 10);
            hesp->state_timestamp = HAL_GetTick();
            hesp->state = ESP_STATE_MQTT_PUBLISH_WAIT_READY;
            break;

        case ESP_STATE_MQTT_PUBLISH_WAIT_READY:
            if (ready_signal_detected) hesp->state = ESP_STATE_MQTT_PUBLISH_PACKET;
            else if ((HAL_GetTick() - hesp->state_timestamp) > 2000) hesp->state = ESP_STATE_ERROR;
            break;

        case ESP_STATE_MQTT_PUBLISH_PACKET:
            {
                char json_data_pack[128]; 
                int t_int = (int)hesp->current_temperature;
                int t_frac = (int)((hesp->current_temperature - (float)t_int) * 10.0f);
                snprintf(json_data_pack, sizeof(json_data_pack), "{\"temperature\":%d.%d,\"unit\":\"C\",\"current_floor\":%d,\"emergency\":%d}", 
                         t_int, t_frac, elev.current_floor, (elev.sys_mode == MODE_EMERGENCY ? 1 : 0));
                
                uint8_t mqtt_header_pack[19];
                mqtt_header_pack[0] = 0x30; mqtt_header_pack[1] = (uint8_t)(2 + 15 + strlen(json_data_pack)); mqtt_header_pack[2] = 0x00; mqtt_header_pack[3] = 0x0F;
                memcpy(&mqtt_header_pack[4], "elevator/status", 15);
                
                HAL_UART_Transmit(hesp->huart_esp, mqtt_header_pack, 19, 50);
                HAL_UART_Transmit(hesp->huart_esp, (uint8_t*)json_data_pack, strlen(json_data_pack), 50);
                printf("\r\n[MQTT TX JSON] %s\r\n", json_data_pack);
                hesp->state = ESP_STATE_READY;
            }
            break;
        case ESP_STATE_ERROR:
            if ((HAL_GetTick() - hesp->state_timestamp) >= 3000) hesp->state = ESP_STATE_INIT_AT;
            break;
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART1) {
        extern ESP01_HandleTypeDef hesp;
        ESP01_Receive_Handler(&hesp);
    }
}
