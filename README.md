# 우주주차 일반형 주차센서 펌웨어 (woojoosensor_nonBLE)

STM32WB55 + RAK3172(LoRaWAN) + Acconeer A121(60GHz 레이더) 기반 주차 점유 센서.
**일반형(V01.031)**: 레이더 점유 감지 + LoRaWAN 보고 (BLE 차량인식 제외).

## 빌드 변형
- `PRODUCT_BLE_VEHICLE_ID = 0` → **V01.031 (일반형)** ← 이 저장소
- `PRODUCT_BLE_VEHICLE_ID = 1` → V03.001 (BLE형) — `woojoosensor_BLE` 저장소

`user/driver/inc/user_common.h` 에서 전환. (BLE형과 동일 코드베이스, BLE 스캔/비콘만 #if로 제외)

## 주요 기능
- A121 레이더 점유 감지 (GROUND preset)
- 온도 급상승 기반 화재 감지
- LoRaWAN(ChirpStack OTAA) 업링크

## 출차 지연 근본 해결 (BLE형과 동일하게 적용 — 공유코드)
- LoRa 비확인형 송신(CFM=0): 확인형 ACK 대기 15~40초 → 3초
- 송신 중 센서 freeze 제거 (센서·송신 분리)
- 송신 타임아웃 25초 + 재전송 cascade시 3연속 실패에만 모뎀리셋
- DR5(SF7): 전파시간 축소로 듀티사이클 충돌 제거
- 결과: 실주차 출차 120초+/WDT 고착 → **4초**

## 빌드
STM32CubeIDE 또는 `Debug/` 에서 `make all`. 플래시: `STM32_Programmer_CLI -c port=SWD mode=UR -w LowpowerBLESensHub.hex -v -rst`
