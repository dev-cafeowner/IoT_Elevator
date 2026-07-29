#include "stepper.h"
#include "ultra_sonic.h"

static const uint8_t HALF_STEP_SEQ[8][4] = {
    {1, 0, 0, 0}, {1, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 1, 0},
    {0, 0, 1, 0}, {0, 0, 1, 1}, {0, 0, 0, 1}, {1, 0, 0, 1}
};
static uint32_t step_sequence_counter = 0;
static uint8_t arrival_debounce_counter = 0;
#define REQUIRED_STABLE_COUNT  5  

void stepMotor(uint8_t step) {
    if (step < 8) {
        HAL_GPIO_WritePin(MOTOR_IN1_PORT, MOTOR_IN1_PIN, HALF_STEP_SEQ[step][0]);
        HAL_GPIO_WritePin(MOTOR_IN2_PORT, MOTOR_IN2_PIN, HALF_STEP_SEQ[step][1]);
        HAL_GPIO_WritePin(MOTOR_IN3_PORT, MOTOR_IN3_PIN, HALF_STEP_SEQ[step][2]);
        HAL_GPIO_WritePin(MOTOR_IN4_PORT, MOTOR_IN4_PIN, HALF_STEP_SEQ[step][3]);
    } else {
        // 전력 차단 및 발열 방지
        HAL_GPIO_WritePin(MOTOR_IN1_PORT, MOTOR_IN1_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(MOTOR_IN2_PORT, MOTOR_IN2_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(MOTOR_IN3_PORT, MOTOR_IN3_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(MOTOR_IN4_PORT, MOTOR_IN4_PIN, GPIO_PIN_RESET);
    }
}

void moveStepperNonBlocking(void) {
    if (!elev.is_moving) return;

    if (elev.direction == DIR_UP) {
        step_sequence_counter++;
    } else if (elev.direction == DIR_DOWN) {
        step_sequence_counter--;
    }

    // 언더플로우 방지를 위한 비트 연산 적용
    hstepper.current_step_index = step_sequence_counter & 0x07;
    stepMotor(hstepper.current_step_index);

    // 매 스텝 주행 시마다 도착 검증 실행
    checkMotorArrival(&MOTOR_TIMER_HANDLER);
}

/**
 * @brief [핵심 변경] 지정된 목표 층의 특정 타겟 거리에 도달했는지 검사하는 함수
 */
void checkMotorArrival(TIM_HandleTypeDef *htim) {
    if (!elev.is_moving) {
        arrival_debounce_counter = 0;
        return;
    }

    uint8_t is_in_target_zone = 0;
    uint16_t current_dist = hultrasonic.distance; 

    // 1. 층별 특성을 고려한 타겟 도달 판별 (하이브리드 방식)
    if (elev.target_floor == 1) {
        // 1층 (하향 단방향): 바닥 충돌 방지를 위해 타겟 거리 도달 직전(마진 진입 시) 정지
        if (current_dist >= (DIST_1F_TARGET - DIST_MARGIN)) {
            is_in_target_zone = 1;
        }
    } 
    else if (elev.target_floor == 3) {
        // 3층 (상향 단방향): 천장 충돌 방지를 위해 타겟 거리 도달 직전(마진 진입 시) 정지
        if (current_dist <= (DIST_3F_TARGET + DIST_MARGIN)) {
            is_in_target_zone = 1;
        }
    }
    else if (elev.target_floor == 2) {
        // 2층 (양방향): 위치 불일치 방지를 위해 중심점 정확히 돌파 시 정지
        if (elev.direction == DIR_UP && current_dist <= DIST_2F_TARGET) {
            is_in_target_zone = 1;
        } 
        else if (elev.direction == DIR_DOWN && current_dist >= DIST_2F_TARGET) {
            is_in_target_zone = 1;
        }
    }

    // 2. 디바운스 및 최종 모터 정지 처리
    if (is_in_target_zone) {
        arrival_debounce_counter++;
    } else {
        arrival_debounce_counter = 0;
    }

    if (arrival_debounce_counter >= REQUIRED_STABLE_COUNT) {
        stepMotor(8); // 전력 차단
        elev.is_moving = 0;
        elev.direction = DIR_STOP;
        elev.current_floor = elev.target_floor; 
        arrival_debounce_counter = 0;          
        
        elev.inside_btns[elev.current_floor] = 0;
        elev.outside_up_btns[elev.current_floor] = 0;
        elev.outside_down_btns[elev.current_floor] = 0;

        elev.arrival_bell = 1;
    }
}
/**
 * @brief [핵심 변경] 층수가 아닌 물리 거리를 대조하여 방향을 결정하고 타이머를 깨우는 함수
 */
void startElevatorIfNeeded(TIM_HandleTypeDef *htim) {
    if (elev.is_moving) return;

    uint8_t target_dist = 0;

    // [수정됨] config.h의 매크로 상수 사용
    if (elev.target_floor == 1) target_dist = DIST_1F_TARGET; 
    else if (elev.target_floor == 2) target_dist = DIST_2F_TARGET;  
    else if (elev.target_floor == 3) target_dist = DIST_3F_TARGET;  
    else return; 

    // [수정됨] 출발 마진 기준도 오차율 상수를 반영하여 명확히 분리
    if (hultrasonic.distance < (target_dist - DIST_MARGIN)) {
        elev.direction = DIR_DOWN;
        elev.is_moving = 1;
    } 
    else if (hultrasonic.distance > (target_dist + DIST_MARGIN)) { 
        elev.direction = DIR_UP;
        elev.is_moving = 1;
    }
}