# 하드웨어

| MCU | 리소스 | 핀·주소 | 용도 |
| --- | --- | --- | --- |
| ESP32-S3 | RGB, SPI | Seeed D1 프로필, SPI GPIO41/48 | ST7701S 480×480 LCD |
| ESP32-S3 | I²C | GPIO39/40 | FT5x06 터치, PCA9535 (0x20) |
| ESP32-S3 | PCA9535 | 출력 4/5 | LCD 칩 선택/리셋 |
| ESP32-S3 | PWM | GPIO45 | LCD 백라이트 |
| ESP32-S3 | UART | TX GPIO20, RX GPIO19 | RP2040 센서 수신 |
| RP2040 | UART | TX GPIO17, RX GPIO16 | ESP32-S3로 센서 전송, 115200 baud |
| RP2040 | Grove 전원 | GPIO18, active high | 부팅 시 ENV Pro 전원 활성화 |
| RP2040 | Grove IIC | SDA GPIO20, SCL GPIO21, 100 kHz | M5Stack ENV Pro BME688 (0x77) |

ENV Pro의 데이터선은 D1의 **Grove IIC** 포트를 사용한다. Seeed 배선도에는 이 포트 전원이 3.3 V로, M5Stack U169 핀맵에는 모듈 전원 입력이 5 V로 표기되어 있다. 직결 동작은 실기에서 확인이 필요하다. 별도 5 V 전원을 사용할 경우 D1의 Grove 전원선과 분리하고, 접지를 공유하며, SDA·SCL은 3.3 V 신호 레벨을 유지한다. [Seeed 하드웨어 매뉴얼](https://files.seeedstudio.com/products/SenseCAP/SenseCAP_Indicator/SenseCAP%20Indicator%20User%20Manual_2023.4.21.pdf) · [M5Stack U169 핀맵](https://docs.m5stack.com/en/unit/Unit_ENV-Pro#pinmap)

SD·부저 등 RP2040의 기본 기능 복원에 대비해 Seeed 기본 UF2를 보관한다. USB 부트로더 플래시 방법은 Seeed 문서를 따른다.

ENV Pro의 3.3 V BME688과 통신하는 RP2040 펌웨어에 Bosch의 Cortex-M0+ BSEC2 바이너리를 링크한다. BSEC2 저전력 프로필이 온도·습도 보정, IAQ, CO₂ 환산 농도와 bVOC 환산 농도를 제공한다. 공기질 지표는 보정 단계와 함께 표시한다.

[Seeed Grove IIC](https://wiki.seeedstudio.com/SenseCAP_Indicator_RP2040_Grove_IIC/) · [M5Stack ENV Pro](https://docs.m5stack.com/en/unit/Unit_ENV-Pro) · [Bosch BSEC2 라이브러리](https://github.com/boschsensortec/Bosch-BSEC2-Library/tree/1.10.2610) · [M5Stack ENV Pro 계산 지표](https://docs.m5stack.com/en/homeassistant/components/sensor/unit_env_pro) · [Seeed 기본 펌웨어 복원](https://wiki.seeedstudio.com/SenseCAP_Indicator_How_To_Flash_The_Default_Firmware/)
