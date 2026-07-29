#ifndef RC522_H_
#define RC522_H_

#include "main.h"
#include "pinmap.h"

// RC522 상태 코드
#define MI_OK       0
#define MI_NOTAGERR 1
#define MI_ERR      2

// RC522 명령어
#define PCD_IDLE       0x00
#define PCD_AUTHENT    0x0E
#define PCD_RECEIVE    0x08
#define PCD_TRANSMIT   0x04
#define PCD_TRANSCEIVE 0x0C
#define PCD_RESETPHASE 0x0F
#define PCD_CALCCRC    0x03

// Mifare_One 카드 명령어
#define PICC_REQIDL    0x26
#define PICC_REQALL    0x52
#define PICC_ANTICOLL  0x93
#define PICC_SELECTTAG 0x93
#define PICC_AUTHENT1A 0x60
#define PICC_AUTHENT1B 0x61
#define PICC_READ      0x30
#define PICC_WRITE     0xA0
#define PICC_DECREMENT 0xC0
#define PICC_INCREMENT 0xC1
#define PICC_RESTORE   0xC2
#define PICC_TRANSFER  0xB0
#define PICC_HALT      0x50

// RC522 레지스터 주소
#define CommandReg     0x01 << 1
#define ComIEnReg      0x02 << 1
#define DivlEnReg      0x03 << 1
#define ComIrqReg      0x04 << 1
#define DivIrqReg      0x05 << 1
#define ErrorReg       0x06 << 1
#define Status1Reg     0x07 << 1
#define Status2Reg     0x08 << 1
#define FIFODataReg    0x09 << 1
#define FIFOLevelReg   0x0A << 1
#define WaterLevelReg  0x0B << 1
#define ControlReg     0x0C << 1
#define BitFramingReg  0x0D << 1
#define CollReg        0x0E << 1

#define ModeReg        0x11 << 1
#define TxModeReg      0x12 << 1
#define RxModeReg      0x13 << 1
#define TxControlReg   0x14 << 1
#define TxAutoReg      0x15 << 1
#define TxSelReg       0x16 << 1
#define RxSelReg       0x17 << 1
#define RxThresholdReg 0x18 << 1
#define DemodReg       0x19 << 1
#define MifareReg      0x1C << 1
#define SerialSpeedReg 0x1F << 1

#define CRCResultRegM  0x21 << 1
#define CRCResultRegL  0x22 << 1
#define ModWidthReg    0x24 << 1
#define TModeReg       0x2A << 1
#define TPrescalerReg  0x2B << 1
#define TReloadRegH    0x2C << 1
#define TReloadRegL    0x2D << 1
#define TCounterValueRegH 0x2E << 1
#define TCounterValueRegL 0x2F << 1

// 함수 프로토타입
void MFRC522_Init(void);
uint8_t MFRC522_Request(uint8_t reqMode, uint8_t *TagType);
uint8_t MFRC522_Anticoll(uint8_t *serNum);
uint8_t MFRC522_Check(uint8_t* id);
uint8_t MFRC522_Compare(uint8_t* CardID, uint8_t* CompareID);

#endif /* RC522_H_ */