#ifndef INC_LED_H_
#define INC_LED_H_

#include "main.h"
#include "pinmap.h"
#include "config.h"

void Eco_LED_On(void);
void Eco_LED_Off(void);
void Eco_LED_Toggle(void);

// 메인 루프에서 호출할 에코모드 감시 함수
void processEcoMode(void); 

#endif /* INC_LED_H_ */