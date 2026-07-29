<div align="center">

# IoT Elevator

### NUCLEO-F411RE 기반 3층 IoT 엘리베이터 모형 제어 시스템

<p>
  <img src="https://img.shields.io/badge/MCU-STM32F411RE-03234B?style=flat-square&logo=stmicroelectronics&logoColor=white" alt="STM32F411RE">
  <img src="https://img.shields.io/badge/Language-C-A8B9CC?style=flat-square&logo=c&logoColor=white" alt="C">
  <img src="https://img.shields.io/badge/Build-CMake-064F8C?style=flat-square&logo=cmake&logoColor=white" alt="CMake">
  <img src="https://img.shields.io/badge/IoT-MQTT-660066?style=flat-square" alt="MQTT">
</p>

[![IoT Elevator demonstration capture](assets/demo_capture.png)](https://www.youtube.com/watch?v=fbZYLyKDU1s)

**내·외부 호출, RFID 인증, 초음파 기반 위치 판정, 온도 비상 정지, MQTT 원격 호출을 하나의 상태 관리 체계로 통합한 3층 엘리베이터 모형입니다.**

[▶ YouTube 시연 영상 보기](https://www.youtube.com/watch?v=fbZYLyKDU1s)

</div>

---

## 프로젝트 개요

일반적인 버튼 기반 엘리베이터 모형에 원격 제어와 안전·보안 조건을 더했습니다. 여러 입력원에서 발생하는 층 호출을 공통 상태로 관리하고, 고온 또는 비상 버튼 입력은 모든 이동 요청보다 우선하도록 설계했습니다.

| 항목 | 내용 |
| --- | --- |
| 플랫폼 | NUCLEO-F411RE / STM32F411RE |
| 언어·빌드 | C / CMake + Arm GNU Toolchain |
| 설정 도구 | STM32CubeMX (`IoT_Elevator.ioc`) |
| 통신 | ESP-01, MQTT over TCP |
| 위치 판정 | HC-SR04 초음파 센서 |
| 보안·안전 | RC522 RFID, 온도 감시, 비상 정지 |
| 시연 | [YouTube](https://www.youtube.com/watch?v=fbZYLyKDU1s) |

> 이 저장소는 교육용 엘리베이터 모형 제어 프로젝트입니다. 실제 승강기 안전 제어에 사용하면 안 됩니다.

## 핵심 기능

| 기능 | 구현 내용 |
| --- | --- |
| 다중 호출 처리 | 내부 층 버튼, 외부 상·하행 버튼, MQTT 호출을 목적 층 요청으로 통합 |
| 2층 접근 제어 | RFID 인증 후 유효 시간 내에만 2층 내부 호출 허용 |
| 위치·이동 제어 | HC-SR04 거리값으로 현재 층을 판정하고 28BYJ-48 스텝 모터를 비동기 구동 |
| 문 제어 | PWM 기반 도어 구동, 열림 버튼 및 일정 시간 후 자동 닫힘 처리 |
| 안전 우선 | 온도 50 °C 이상 또는 비상 버튼 입력 시 비상 모드로 전환하고 이동 중단 |
| 상태 표시 | LCD, FND, 부저, ECO LED로 층·이동·경보 상태 표시 |
| 원격 모니터링 | MQTT 상태 publish 및 JSON 형식의 원격 층 호출 처리 |

## 시스템 흐름

```mermaid
flowchart LR
    I["내·외부 버튼 / MQTT / RFID"] --> V["호출 검증"]
    T["온도 센서 / 비상 버튼"] --> E{"비상 상태?"}
    E -->|예| S["이동 중단 · 경보 · 상태 전송"]
    E -->|아니오| V
    V --> Q["목적 층 요청 등록"]
    Q --> U["초음파 위치 판정"]
    U --> M["스텝 모터 이동"]
    M --> A["도착 · 문 제어"]
    A --> D["LCD / FND / 부저 / MQTT 상태 갱신"]
```

펌웨어는 `config.h`의 단일 `ElevatorState` 구조체로 층·호출·문·인증·비상 상태를 공유합니다. 각 모듈은 `HAL_GetTick()`을 기준으로 필요한 시점에만 실행되어, 모터·센서·통신 처리 중에도 입력을 계속 확인합니다.

## 안전 및 보안 정책

| 조건 | 동작 |
| --- | --- |
| 비상 버튼 또는 온도 50 °C 이상 | `MODE_EMERGENCY` 진입, 이동 요청보다 우선하여 모터 동작 중단 |
| 2층 내부 호출 | 등록 RFID 카드 인증 후에만 허용하며 인증은 일정 시간 후 만료 |
| 원격 호출 | `floor` 값 1~3만 처리하고 비상 모드에서는 호출을 무시 |
| 도어 열림 | 이동 중에는 열림 요청을 허용하지 않고, 열림 뒤에는 자동 닫힘 타이머 적용 |

## 하드웨어 구성

| 구분 | 모듈/장치 | 인터페이스 |
| --- | --- | --- |
| MCU | NUCLEO-F411RE | STM32F411RE |
| 통신 | ESP-01 | USART1 |
| 보안 | MFRC522 / RC522 | SPI1, CS `PB13`, RST `PB12` |
| 위치 감지 | HC-SR04 | Trigger `PC7`, Echo `TIM5 CH1` (`PA0`) |
| 환경 감지 | YL-40 + PCF8591 | I2C2, 조도 AIN0·온도 AIN1 |
| 표시 | I2C LCD, 7-Segment FND | I2C1, GPIO |
| 구동 | 28BYJ-48 스텝 모터, 도어 PWM | `PB1`, `PB2`, `PB14`, `PB15`, TIM3 CH3 |
| 알림 | 부저, ECO LED | TIM2 CH2, `PA8` |

상세 핀 연결·전원 구성·CubeMX 확인 항목은 [하드웨어 설정 문서](docs/hardware_setup.md)를 참고하세요.

## MQTT 인터페이스

### 상태 전송 (Publish)

- **Topic:** `elevator/status`
- **동작:** 온도, 현재 층, 비상 상태를 전송합니다.

```json
{
  "temperature": 25.3,
  "unit": "C",
  "current_floor": 1,
  "emergency": 0
}
```

### 원격 호출 (Subscribe)

- **Topic:** `elevator/control/call`
- **동작:** `floor` 값 1~3의 원격 호출을 등록합니다.

```json
{
  "floor": 3
}
```

ESP-01은 MQTT 연결·구독·전송 상태를 순차 처리합니다. Wi-Fi 자격 증명은 공개 저장소에 넣지 않고 아래 개인 설정 파일로 분리합니다.

## 시작하기

### 1. Wi-Fi 개인 설정

```powershell
Copy-Item Core/Inc/wifi_config_private.example.h Core/Inc/wifi_config_private.h
```

복사한 `wifi_config_private.h`에서 `WIFI_SSID`, `WIFI_PASSWORD`를 설정합니다. 이 파일은 `.gitignore`로 제외되어 GitHub에 올라가지 않습니다.

### 2. 빌드

필요 도구: CMake 3.22 이상, Ninja, Arm GNU Toolchain, STM32CubeMX 또는 STM32CubeIDE.

```powershell
cmake --preset Debug
cmake --build --preset Debug
```

Release 빌드는 `Debug`를 `Release`로 바꾸어 실행합니다. 이전 위치에서 생성한 CMake 캐시가 남아 있을 경우에는 새 빌드 디렉터리에서 다시 구성하세요.

### 3. 보드 확인

1. `IoT_Elevator.ioc`를 STM32CubeMX에서 열어 주변장치와 핀을 확인합니다.
2. 모듈을 [핀맵](Core/Inc/pinmap.h)에 맞춰 연결합니다.
3. 생성된 펌웨어를 보드에 플래시하고 USART2 로그로 초기화·온도·층 상태를 확인합니다.

## 소프트웨어 구조

```text
Core/
├── Inc/
│   ├── config.h                       # 공통 ElevatorState와 튜닝 상수
│   ├── pinmap.h                       # 주변장치·GPIO 단일 핀맵
│   ├── wifi_config.h                  # 공개용 Wi-Fi 기본값
│   └── wifi_config_private.example.h  # 개인 Wi-Fi 설정 예시
└── Src/
    ├── main.c                         # 초기화와 통합 주기 처리
    ├── button.c / stepper.c / door.c  # 호출·이동·문 제어
    ├── ultra_sonic.c                  # 거리 측정과 층 판정
    ├── rfid.c / rc522.c               # RFID 접근 인증
    ├── esp01_mqtt.c                   # ESP-01 및 MQTT 상태 처리
    ├── yl40.c                         # PCF8591 기반 온도·조도 처리
    └── lcd.c / fnd.c / buzzer.c       # 사용자 상태 표시
```

## 실제 트러블슈팅

통합 중 발생한 전원 강하와 온도 센서 입력 포화 문제를 계측·배선 점검으로 해결했습니다. 문제 현상, 원인, 조치 및 재검증은 [트러블슈팅 기록](docs/troubleshooting.md)에 정리했습니다.

## 문서

- [하드웨어 설정 및 검증](docs/hardware_setup.md)
- [트러블슈팅 기록](docs/troubleshooting.md)
- [시연 영상](https://www.youtube.com/watch?v=fbZYLyKDU1s)

## 라이선스

STM32 HAL 및 CMSIS 파일은 STMicroelectronics의 해당 라이선스를 따릅니다. 사용자 작성 코드의 공개 라이선스는 별도 `LICENSE` 파일을 추가해 명시할 수 있습니다.
