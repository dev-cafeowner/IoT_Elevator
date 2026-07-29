#ifndef BUZZER_H
#define BUZZER_H

#include "main.h"   // HAL 라이브러리 및 GPIO 핀 정의 포함
#include "config.h" // elev 구조체 사용
#include "pinmap.h"


// 메인 루프에서 호출할 부저 업데이트 함수
void Buzzer_Update(void);

// [추가] RFID 인식 시 짧게 한 번 울리는 트리거 함수
void Buzzer_Beep_RFID(void);

#endif /* BUZZER_H */