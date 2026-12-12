# Bathtime

Seeed Studio SenseCAP Indicator D1 기본형용 ESPHome 화장실 모니터. 삼성 스마트 모니터의 마이 콘텐츠와 데일리 보드를 참고해, 480×480 화면에 큰 시계와 필요한 정보를 배치했다.

- 상단 상태줄에는 날짜·요일·시간과 Wi-Fi 신호 및 Home Assistant 연결 아이콘을 표시한다.
- 기본 화면에는 날짜·요일·시간, 현재 기온·체감온도·강수·풍속과 PM10·PM2.5 실측값을 표시한다. 아래에는 오늘·내일 날씨와 PM10·PM2.5 예보가 표시된다.
- 좌우 스와이프로 **시계 ↔ 날씨 예보 ↔ 오늘 일정 ↔ 화장실** 화면을 넘긴다. 자동 순환은 시계 화면을 20초씩, 나머지 화면을 시계 사이에 각각 4초씩 표시한다. 마지막 터치에서 5분 뒤 시계로 돌아가 자동 순환을 재개한다.
- 날씨 화면은 내일부터 5일을 하루에 한 줄씩 표시한다. 각 줄에 최저·최고 기온과 낮·밤 날씨 아이콘이 나오고, 각 아이콘 옆에 우산 기호와 강수확률을 표시한다.
- 일정 화면의 제목에 날짜와 요일을 넣고, 그날의 일정 최대 네 건을 표시한다.
- 화장실 상세에는 ENV Pro의 온도·습도·기압과 Bosch BSEC2의 IAQ·eCO₂·bVOC, Home Assistant의 재실 아이콘과 조도가 나온다. 조명은 HA 상태를 반영하는 토글로 제어한다.

## 구성과 설치

| 경로 | 역할 |
| --- | --- |
| [app/bathtime.yaml](app/bathtime.yaml) | ESP32-S3 화면, 네트워크, 시계 |
| [app/bathtime-env.yaml](app/bathtime-env.yaml) | RP2040 센서 읽기와 UART 전송 |
| [app/dashboard.yaml](app/dashboard.yaml) | LVGL 화면과 전환 |
| [interface/home-assistant-package.yaml](interface/home-assistant-package.yaml) | Home Assistant 예보와 일정 속성 |
| [interface/home-assistant-air-quality.yaml](interface/home-assistant-air-quality.yaml) | 대기질 예보를 위한 선택적 REST 패키지 |
| [tools/preview.yaml](tools/preview.yaml) | 동일한 LVGL 화면을 예시 데이터로 렌더링 |

[빌드와 설치](docs/Build.md) · [하드웨어](docs/Hardware.md) · [데이터 흐름](docs/Architecture.md)

[삼성 스마트 모니터 마이 콘텐츠](https://news.samsung.com/us/samsung-introduces-2023-smart-monitor-line-with-new-enhancements-for-work-learning-and-entertainment-at-home/) · [삼성 데일리 보드](https://www.samsung.com/us/support/answer/ANS10005279/) · [ESPHome D1 기기 문서](https://devices.esphome.io/devices/seeed-sensecap/)

소스는 [GPL-3.0](LICENSE)으로 배포한다. 빌드 시 사용하는 글꼴은 SIL Open Font License를 따른다. [IBM Plex](https://github.com/IBM/plex) · [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) · [Noto Sans CJK KR](https://github.com/notofonts/noto-cjk/tree/main/Sans)

날씨 및 재실 기호에 [Material Design Icons](https://github.com/Templarian/MaterialDesign-Webfont/tree/v7.4.47)를 사용한다.
