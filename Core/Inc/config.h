#ifndef _CONFIG_H_
#define _CONFIG_H_

#include "config.h"
#include <stdint.h>

// 1. 엘리베이터 시스템 제어 상태 열거형(Enum)
typedef enum { DIR_STOP = 0, DIR_UP = 2, DIR_DOWN = 1 } ElevDirection;
typedef enum { DOOR_CLOSED = 0, DOOR_OPENING = 1, DOOR_OPEN = 2, DOOR_CLOSING = 3 } DoorState;
typedef enum { MODE_NORMAL = 0, MODE_EMERGENCY = 1 } SystemMode;

// 2. 전역 상태 제어 구조체
// - 시스템 내 모든 하드웨어 모듈은 이 구조체를 통해서만 상태를 공유해야 합니다.
typedef struct {
    /* ==========================================
       [1] 주행 로직 및 공통 구동 상태
       ========================================== */
    int current_floor;          // 물리적 현재 층 (1, 2, 3) - 전원 인가 시 리밋 스위치로 영점(1층) 초기화 필수
    int target_floor;           // 스텝모터가 이동해야 할 최종 목표 층
    ElevDirection direction;    // 엘리베이터의 현재 이동 방향 (정지/상승/하강)
    int is_moving;              // 스텝모터 동작 플래그 (0: 대기, 1: 구동 중)
    DoorState door_state;       // 엘리베이터 도어 개폐 상태 (모터 제어 및 끼임 방지용)


    uint8_t inside_btns[4];       // 내부에서 누른 목적지 층 (예: 3층 버튼 -> inside_btns[3])
    uint8_t outside_up_btns[4];   // 외부 탑승 대기 - 상향 호출 (1층, 2층에서만 사용)
    uint8_t outside_down_btns[4]; // 외부 탑승 대기 - 하향 호출 (2층, 3층에서만 사용)


    // 제어 및 보안 파트 (RFID, LCD, 부저) 
    uint8_t is_authorized_2F;   // 2층 이동 권한 상태 (0: 접근 불가, 1: 인증 완료)
    uint32_t auth_timer;        // 권한 유지 타이머 (ms 단위, 기준 시간 초과 시 is_authorized_2F = 0 복귀)
    uint8_t arrival_bell;       // 목적 층 도착 부저 트리거 (1 세팅 시 1회 동작 후 0으로 초기화됨)


    // 환경 센서 및 조명 파트 (초음파, LED) 
    uint8_t human_detected;     // 내부 초음파 인체 감지 상태 (0: 미감지, 1: 물체 감지됨)
    uint8_t light_level;        // 내부 조도 제어용 퍼센트 (기본 절전 모드 10, 인체 감지 시 100)

    // 재난 대응 및 IoT 앱 파트
    SystemMode sys_mode;        // 비상 모드 플래그 (MODE_EMERGENCY 발생 시 모든 모터 제어 강제 중단)

    float current_temp;         // 온습도 측정값 - 온도 (화재 감지 기준값 및 앱 모니터링용)

    uint8_t app_connected;      // 스마트폰 원격 제어 앱 연결 상태 (0: 연결 해제, 1: 연결됨)

    // 도어 파트[문 상태]
    uint8_t door_open_request;  // 1: 열림 버튼 눌림
    uint8_t door_close_request; // 1: 닫힘 버튼 눌림
    uint8_t is_door_opened;     // 0: 닫힘, 1: 열림

} ElevatorState;


/* ==========================================
   [3] 층별 물리적 거리 기준점 (초음파 cm 단위)
   ========================================== */
#define DIST_1F_TARGET 165  // 1층 정위치 목표 거리
#define DIST_2F_TARGET 82   // 2층 정위치 목표 거리
#define DIST_3F_TARGET 45   // 3층 정위치 목표 거리

#define DIST_MARGIN    5   // 정차 허용 오차 범위 (±10mm)

// 공통 층수 판별 함수 프로토타입 선언
uint8_t getFloorFromDistance(uint16_t distance);


/* =============================================================================
 * 🛗 전역 변수 일괄 관리 매크로 (중복 정의 방지 기법)
 * ============================================================================= */
#ifdef MAIN_C_OWNER
    // main.c에서 include할 때는 실제 메모리에 할당(정의)합니다.
    volatile ElevatorState elev;
#else
    // 다른 일반 소스 파일에서 include할 때는 extern 선언으로 취급합니다.
    extern volatile ElevatorState elev;
#endif

#endif