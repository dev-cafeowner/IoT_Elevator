#ifndef RFID_H_
#define RFID_H_

#include "main.h"
#include "pinmap.h"


// RFID 인증 관련 함수
void RFID_Logic_Process(void);
uint8_t RFID_IsAuthorized(void);
void RFID_ConsumeAuth(void);



// RFID 디버그 프린트 매크로
#define rfid_printf(fmt, ...) printf("[RFID] " fmt, ##__VA_ARGS__)

#endif /* RFID_H_ */