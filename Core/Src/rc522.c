#include "rc522.h"
#include "spi.h" // HAL SPI 핸들을 가져오기 위해 포함

// SPI 데이터 송수신 함수
uint8_t SPI_Transfer(uint8_t data) {
    uint8_t rxData = 0;
    HAL_SPI_TransmitReceive(&RFID_HANDLER, &data, &rxData, 1, 100);
    return rxData;
}

// RC522 레지스터 쓰기 (더블 쉬프트 버그 수정 완료)
void Write_MFRC522(uint8_t addr, uint8_t val) {
    HAL_GPIO_WritePin(RFID_CS_PORT, RFID_CS_PIN, GPIO_PIN_RESET);
    SPI_Transfer(addr & 0x7E);
    SPI_Transfer(val);
    HAL_GPIO_WritePin(RFID_CS_PORT, RFID_CS_PIN, GPIO_PIN_SET);
}

// RC522 레지스터 읽기 (더블 쉬프트 버그 수정 완료)
uint8_t Read_MFRC522(uint8_t addr) {
    uint8_t val;
    HAL_GPIO_WritePin(RFID_CS_PORT, RFID_CS_PIN, GPIO_PIN_RESET);
    SPI_Transfer((addr & 0x7E) | 0x80);
    val = SPI_Transfer(0x00);
    HAL_GPIO_WritePin(RFID_CS_PORT, RFID_CS_PIN, GPIO_PIN_SET);
    return val;
}

// 안테나 켜기
void SetBitMask(uint8_t reg, uint8_t mask) {
    uint8_t tmp = Read_MFRC522(reg);
    Write_MFRC522(reg, tmp | mask);
}
void ClearBitMask(uint8_t reg, uint8_t mask) {
    uint8_t tmp = Read_MFRC522(reg);
    Write_MFRC522(reg, tmp & (~mask));
}
void AntennaOn(void) {
    uint8_t temp = Read_MFRC522(TxControlReg);
    if (!(temp & 0x03)) {
        SetBitMask(TxControlReg, 0x03);
    }
}

// RC522 내부 초기화
void MFRC522_Init(void) {
    HAL_GPIO_WritePin(RFID_RST_PORT, RFID_RST_PIN, GPIO_PIN_SET);
    HAL_Delay(50);
    
    Write_MFRC522(CommandReg, PCD_RESETPHASE);
    HAL_Delay(50);
    
    Write_MFRC522(TModeReg, 0x8D);      // Tauto=1
    Write_MFRC522(TPrescalerReg, 0x3E); // TModeReg[3..0] + TPrescalerReg
    Write_MFRC522(TReloadRegL, 30);     // 시간 설정
    Write_MFRC522(TReloadRegH, 0);
    Write_MFRC522(TxAutoReg, 0x40);     // 100% ASK
    Write_MFRC522(ModeReg, 0x3D);       // CRC 초깃값 0x6363
    
    AntennaOn(); // 안테나 전원 공급
}

// RC522와 카드 통신 함수 (핵심 로직)
uint8_t MFRC522_ToCard(uint8_t command, uint8_t *sendData, uint8_t sendLen, uint8_t *backData, uint16_t *backLen) {
    uint8_t status = MI_ERR;
    uint8_t irqEn = 0x00;
    uint8_t waitIRq = 0x00;
    uint8_t lastBits;
    uint8_t n;
    uint16_t i;

    switch (command) {
        case PCD_AUTHENT:
            irqEn = 0x12;
            waitIRq = 0x10;
            break;
        case PCD_TRANSCEIVE:
            irqEn = 0x77;
            waitIRq = 0x30;
            break;
        default:
            break;
    }

    Write_MFRC522(ComIEnReg, irqEn | 0x80);
    ClearBitMask(ComIrqReg, 0x80);
    SetBitMask(FIFOLevelReg, 0x80);

    Write_MFRC522(CommandReg, PCD_IDLE);

    for (i = 0; i < sendLen; i++) {
        Write_MFRC522(FIFODataReg, sendData[i]);
    }

    Write_MFRC522(CommandReg, command);
    if (command == PCD_TRANSCEIVE) {
        SetBitMask(BitFramingReg, 0x80);
    }

    i = 2000;
    do {
        n = Read_MFRC522(ComIrqReg);
        i--;
    } while ((i != 0) && !(n & 0x01) && !(n & waitIRq));

    ClearBitMask(BitFramingReg, 0x80);

    if (i != 0) {
        if (!(Read_MFRC522(ErrorReg) & 0x1B)) {
            status = MI_OK;
            if (n & irqEn & 0x01) {
                status = MI_NOTAGERR;
            }
            if (command == PCD_TRANSCEIVE) {
                n = Read_MFRC522(FIFOLevelReg);
                lastBits = Read_MFRC522(ControlReg) & 0x07;
                if (lastBits) {
                    *backLen = (n - 1) * 8 + lastBits;
                } else {
                    *backLen = n * 8;
                }
                if (n == 0) n = 1;
                if (n > 16) n = 16;
                for (i = 0; i < n; i++) {
                    backData[i] = Read_MFRC522(FIFODataReg);
                }
            }
        } else {
            status = MI_ERR;
        }
    }
    return status;
}

// 카드 감지
uint8_t MFRC522_Request(uint8_t reqMode, uint8_t *TagType) {
    uint8_t status;
    uint16_t backBits;
    Write_MFRC522(BitFramingReg, 0x07);
    TagType[0] = reqMode;
    status = MFRC522_ToCard(PCD_TRANSCEIVE, TagType, 1, TagType, &backBits);
    if ((status != MI_OK) || (backBits != 0x10)) {
        status = MI_ERR;
    }
    return status;
}

// 카드 UID 읽기 (충돌 방지)
uint8_t MFRC522_Anticoll(uint8_t *serNum) {
    uint8_t status;
    uint8_t i;
    uint8_t serNumCheck = 0;
    uint16_t unLen;

    Write_MFRC522(BitFramingReg, 0x00);
    serNum[0] = PICC_ANTICOLL;
    serNum[1] = 0x20;
    status = MFRC522_ToCard(PCD_TRANSCEIVE, serNum, 2, serNum, &unLen);

    if (status == MI_OK) {
        for (i = 0; i < 4; i++) {
            serNumCheck ^= serNum[i];
        }
        if (serNumCheck != serNum[4]) {
            status = MI_ERR;
        }
    }
    return status;
}

// 최종적으로 main.c에서 사용할 카드 스캔 함수
uint8_t MFRC522_Check(uint8_t* id) {
    uint8_t status;
    status = MFRC522_Request(PICC_REQIDL, id);
    if (status == MI_OK) {
        status = MFRC522_Anticoll(id);
    }
    return status;
}

// 카드 UID 비교 함수
uint8_t MFRC522_Compare(uint8_t* CardID, uint8_t* CompareID) {
    uint8_t i;
    for (i = 0; i < 5; i++) {
        if (CardID[i] != CompareID[i]) return 0; // 틀리면 0 반환
    }
    return 1; // 5바이트 모두 같으면 1 반환
}