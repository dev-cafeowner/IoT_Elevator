#include "fnd.h"

// 숫자별 세그먼트 배열 (Common Cathode: 1이면 켜짐, 0이면 꺼짐)
// 인덱스: {A, B, C, D, E, F, G}
static const uint8_t fnd_num[4][7] = {
    {0, 0, 0, 0, 0, 0, 0}, // 0 : 에러나 비상시 다 끄기용
    {0, 1, 1, 0, 0, 0, 0}, // 1 : 1층 (B, C 켜짐)
    {1, 1, 0, 1, 1, 0, 1}, // 2 : 2층 (A, B, D, E, G 켜짐)
    {1, 1, 1, 1, 0, 0, 1}  // 3 : 3층 (A, B, C, D, G 켜짐)
};

void FND_Display_Floor(uint8_t floor) {
    // 1, 2, 3층이 아니면 그냥 전부 꺼버립니다.
    if (floor < 1 || floor > 3) {
        floor = 0; 
    }
    
    // 배열 값을 각 핀으로 송출
    HAL_GPIO_WritePin(FND_A_PORT, FND_A_PIN, fnd_num[floor][0]);
    HAL_GPIO_WritePin(FND_B_PORT, FND_B_PIN, fnd_num[floor][1]);
    HAL_GPIO_WritePin(FND_C_PORT, FND_C_PIN, fnd_num[floor][2]);
    HAL_GPIO_WritePin(FND_D_PORT, FND_D_PIN, fnd_num[floor][3]);
    HAL_GPIO_WritePin(FND_E_PORT, FND_E_PIN, fnd_num[floor][4]);
    HAL_GPIO_WritePin(FND_F_PORT, FND_F_PIN, fnd_num[floor][5]);
    HAL_GPIO_WritePin(FND_G_PORT, FND_G_PIN, fnd_num[floor][6]);
}