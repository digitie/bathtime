# 빌드와 설치

Ubuntu-26.04 WSL2에서 소스, 의존성, 빌드 캐시와 출력 디렉터리를 ext4에 둔다. 검증한 도구 버전은 ESPHome 2026.11.1이다. Windows 작업 공간을 복사할 때는 소스 디렉터리만 ext4로 옮긴다. RP2040 빌드는 고정된 Bosch BME68x 및 BSEC2 라이브러리 버전을 내려받는다. BSEC2 바이너리는 [Bosch 라이선스](https://github.com/boschsensortec/Bosch-BSEC2-Library/blob/1.10.2610/LICENSE.md)를 따르며 저장소에는 포함되지 않는다. 공기질 지표를 표시하려면 D1의 ESP32-S3와 RP2040 펌웨어를 함께 업데이트한다.

```bash
mkdir -p ~/dev/wsl-builds/bathtime
git clone https://github.com/digitie/bathtime.git ~/dev/wsl-builds/bathtime/checkout
cd ~/dev/wsl-builds/bathtime/checkout
findmnt -n -o FSTYPE -T .
uv venv --python 3.13 .venv
uv pip install --python .venv/bin/python esphome==2026.11.1
```

`app/secrets.example.yaml`을 `app/secrets.yaml`로 복사하고 Wi-Fi, API/OTA 인증 및 HA 엔티티를 설정한다. API 키는 `openssl rand -base64 32`로 생성한다. HA의 `secrets.yaml`에는 `bathtime_weather_entity`와 `bathtime_calendar_entity`를 넣고, `interface/home-assistant-package.yaml`을 기존 패키지 디렉터리에 배치한다. HA와 화면은 `Asia/Seoul`을 기준으로 날짜를 맞춘다. 화면에 연결하는 기온, 풍속, 강수량 엔티티의 단위는 각각 °C, m/s, mm/h다.

네이버 날씨 통합 버전에서 **주간예보에 오늘날씨 포함**을 제공하면 이 옵션을 켠다. 통합 응답에서 오늘 낮·밤 정보가 빠진 경우 `interface/home-assistant-naver-today.yaml`을 선택적으로 배치한다. HA의 `secrets.yaml`에서 `bathtime_naver_today_url`에 같은 지역의 네이버 날씨 검색 URL을 설정하면 오늘 행만 보완된다. 기존 Bathtime 패키지가 있다면 날짜별 예보를 담은 `weekly_preview` 속성이 포함된 최신 파일로 교체한다.

현재 체감온도 데이터는 ESPHome의 `weather_feels_like` 엔티티에 연결한다.

`bathroom_illuminance`는 화면을 설치할 화장실에 있는 HA 조도 센서의 엔티티 ID를 사용한다. 단위는 `lx`다. 조명과 재실 엔티티도 같은 화장실의 것으로 지정한다.

예보 미세먼지는 `interface/home-assistant-air-quality.yaml`을 HA 패키지로 추가하고 HA의 `secrets.yaml`에 `bathtime_air_quality_url`을 설정하면 표시된다. URL은 지역 단위 위·경도와 `hourly=pm10,pm2_5`, `timezone=Asia/Seoul`을 지정하는 [Open-Meteo Air Quality API](https://open-meteo.com/en/docs/air-quality-api) 주소다.

```bash
.venv/bin/esphome compile app/bathtime-env.yaml
.venv/bin/esphome compile app/bathtime.yaml
.venv/bin/esphome run tools/preview.yaml
```

RP2040은 하단 부트 핀홀 버튼을 누른 채 USB를 연결해 부트 드라이브에 빌드의 `firmware.factory.uf2`를 복사한다. ESP32-S3는 D1 USB 직렬 포트로 처음 설치할 수 있다. WSL 터미널에서 플래시한다면 USB 직렬 장치를 연결한 뒤 `esphome upload app/bathtime.yaml --device <serial-port>`를 이용한다. Home Assistant에 ESPHome 장치를 등록하고 기기 설정에서 HA 액션 실행을 허용하면 화면의 조명 버튼이 작동한다.

## 화장실별 OTA

공용화장실과 안방화장실은 각각 별도 작업 복제본에 둔다. 각 복제본의 `app/secrets.yaml`에 해당 화장실의 HA 엔티티, 기기별 API 암호화 키와 OTA 암호를 넣는다.

| 화면 이름 | OTA 호스트 | 빌드 설정 |
| --- | --- | --- |
| 공용화장실 | `bathtime-common.local` | 기본 설정 |
| 안방화장실 | `bathtime-master.local` | `-s device_name bathtime-master -s bathroom_name 안방화장실` |

```bash
# 공용화장실 복제본
.venv/bin/esphome run app/bathtime.yaml --device bathtime-common.local --no-logs

# 안방화장실 복제본
.venv/bin/esphome -s device_name bathtime-master -s bathroom_name 안방화장실 run app/bathtime.yaml --device bathtime-master.local --no-logs
```

기존 `bathtime`에서 `bathtime-common`으로 처음 이름을 바꿀 때는 같은 기기의 기존 IP나 USB 직렬 포트를 대상으로 업데이트한다. 재부팅 후에는 새 호스트 이름을 사용한다.

## 화면 미리보기

호스트 프리뷰는 `tools/.esphome/snapshots/bathtime-preview/`에 기본 네 화면, 연결 끊김 및 재실·조명 꺼짐 예시를 BMP로 저장한다. 날짜, 날씨, 일정, 실내 환경은 예시 값이다. ESPHome은 기존 BMP를 덮어쓰지 않으므로 다시 캡처할 때는 해당 디렉터리를 먼저 옮겨 둔다.

[Home Assistant 패키지](https://www.home-assistant.io/docs/configuration/packages/) · [ESPHome HA 액션](https://esphome.io/components/api/#homeassistantaction-action) · [Seeed 플래시 안내](https://wiki.seeedstudio.com/SenseCAP_Indicator_How_To_Flash_The_Default_Firmware/)
