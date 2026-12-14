#   PAE_Project — Tactical Co-op Heist FPS

> **Escape from Tarkov**의 정밀한 전술·탄도·2D 그리드 인벤토리 시스템과 **PAYDAY 2**의 4인 협동 하이스트·웨이브 공세·인질 교환 루프를 결합한 **Unreal Engine 5.5 (100% C++)** 기반 하드코어 협동 택티컬 슈터 프로젝트입니다.

---

## 📋 프로젝트 개요 (Project Overview)

| 항목 | 명세 |
| :--- | :--- |
| **엔진 및 언어** | Unreal Engine 5.5 / C++20 (로직 100% C++, UMG·에셋 조립만 Blueprint 사용) |
| **네트워크 구조** | 1~4인 협동 리슨 서버 (`60Hz` Server Authority + Client Predictive Visual) |
| **핵심 컨셉** | 잠입(`Stealth`) → 경보(`Loud`) 웨이브 방어 → 전리품 물류 운반(`ThrowBag`) → 탈출 밴 적재 및 3단계 정산 |
| **기획서 저장소** | [`Docs/Planning_Document/`](./Docs/Planning_Document/) |

---

## 🎮 핵심 게임플레이 특징

1. **7부위 건강 & 실제 발사체 탄도 시스템**
   - `Head`, `Thorax`, `Stomach`, `Left/RightArm`, `Left/RightLeg` 독립 체력 및 `0 HP` 손상 부위 초과 데미지(`1/N`) 분산
   - 오브젝트 풀링 기반 실제 발사체(`ABallisticProjectile`), 역방향 트레이스 두께 계산 벽 관통(`Wallbang`), 입사각 `60°` 이상 도탄(`Ricochet`), 방어구 재질·내구도 기반 관통/둔기 피해 연산
2. **2D 그리드 인벤토리 & 전술 물류**
   - `FFastArraySerializer` 1차원 평탄화 네트워크 복제, 빈 가방 접기(`Fold`), 좌상단→우하단 순차 미확인 검색(`LootSearch`)
   - **손이 닿는 범위 원칙:** `R` 재장전, `G` 투척물, `4~8` 퀵슬롯, 케이블타이 결박은 `TacticalRig`과 `Pockets` 내부만 탐색 (`Backpack` 제외)
   - `Z` 더블클릭 가방 투척(`ThrowBag`)을 통한 팀 릴레이 운반 및 탈출 밴 트렁크(`TrunkGridInventory`) 자동 적재
3. **무력화(`Downed`) · 특수 병과 · 인질 맞교환**
   - 일반 무력화(`CurrentDownCount + 1`, 권총 반격 및 추가 피격 시 사격 봉인·AI 타겟 제외)와 클로커 특수 제압(`+0` 다운 카운트·기존 HP 보존) 분리
   - `Surv12` 수술 키트를 통한 다운 횟수 초기화, 아군 업어가기(`CarryAlly`) 중 구금 타이머 정지 및 내려놓기 후 `1.5s` 유예
   - `Break`(휴식) 페이즈 중 결박된 시민 인질을 통한 구금(`Custody`) 아군 비무장 복귀
4. **하이스트 세션 & 3단계 최종 정산**
   - 4단계 공세 사이클(`BuildUp → Assault → Fade → Break`), 배정 병력 `35~75%` 처치 선행 조건 및 조기 전멸 추가 증원 루프
   - **3단계 자산 정산:** ① 트렁크 목표 달성 판정 및 팀 `N`등분(구금·낙오자 보석금 차감) ② 개인 소지 전리품 `100%` 단독 판매 ③ 개인 장비 창고 보존

---

## 🏗️ C++ 다중 모듈 아키텍처 (`Source/`)

상위 레이어는 하위 레이어를 참조할 수 있으나, **하위 모듈(`PAECore`)은 상위 모듈을 절대 `#include`하지 않는 단방향 의존성**을 강제합니다.

```text
PAE_Project/
├── Docs/
│   └── Planning_Document/       # 1~44번 전체 기획 및 시스템 아키텍처 명세서
├── Source/
│   ├── PAECore/                 # [Layer 0~1] 공용 Enum/Struct, GameplayTags, 6대 UInterface, 추상 클래스, DA/DT 스키마
│   ├── PAEInventory/            # [Layer 2]   FFastArray 평탄화 인벤토리, 2D 그리드, SaveGame, 상점·수리 서브시스템
│   ├── PAECombat/               # [Layer 2~3] 7부위 HealthComponent, WeaponComponent, 풀링 발사체, 벽 관통 연산
│   └── PAE_Project/             # [Layer 3~5] GameMode/State, WaveDirector, 9종 경찰 AI, 월드 액터, UMG 위젯, 오디오 차폐
├── .editorconfig
├── .gitattributes               # Unreal 에셋 및 미디어 Git LFS 추적 규칙
└── .gitignore
```

---

## 📚 기획 및 아키텍처 문서 인덱스 (`Docs/Planning_Document/`)

전체 상세 명세서는 [`Docs/Planning_Document`](./Docs/Planning_Document/) 폴더에서 확인할 수 있습니다.

- **Part 0. 코어 컨셉 및 변수 명세 (`07 ~ 16`)**
  - `07` 택티컬 하이스트 FPS 개발 제안서 — 핵심 컨셉 및 차별화 루프
  - `08 ~ 16` 캐릭터 · 무기/탄약 · 방어구/가방 · 의료품/상태이상 · 월드/기믹 · 하이스트 세션/웨이브 디렉터 변수 명세서
- **Part 1. 세부 게임 규칙 명세 (`17 ~ 26`)**
  - `18 ~ 20` 2D 그리드 인벤토리 · 미확인 검색(`LootSearch`) · 퀵슬롯/재장전/수동 삽탄 · 가방 투척 및 트렁크 적재 규칙
  - `21 ~ 23` 탄도 도탄/관통 공식 · 7부위 체력/초과 데미지/의료 우선순위 · 무력화/업어가기/소생 규칙
  - `24 ~ 26` 잠입/페이저/민간인 페널티/금고 드릴 · 웨이브 디렉터/전역 투척물 통제 · 탈출 밴 및 3단계 최종 정산 규칙
- **Part 2. 시스템 파이프라인 및 상태 전이도 (`27 ~ 33`)**
  - `27 ~ 29` 발사체/벽 관통 · 인벤토리/재장전/검색 · 하이스트/웨이브/탈출 알고리즘 흐름도
  - `30 ~ 33` 생존 상태 전이도(`Normal ↔ Downed → Custody`) · 네트워크 동기화/액션 타이밍 · UI/UX 와이어프레임 · VFX/SFX/AI/기믹 명세
- **Part 3. C++ 5-Layer 아키텍처 및 통합 데이터 스키마 (`34 ~ 44`)**
  - `34` SaveGame, 은신처 창고(`Stash`) 및 메타 데이터 명세
  - `35 ~ 37` Layer 0~1(모듈·인터페이스·추상 클래스) / Layer 2~3(컴포넌트·발사체·캐릭터·액터) / Layer 4~5(서브시스템·게임모드·UMG·오디오)
  - `38 ~ 40` 정적 메타 데이터(`UPrimaryDataAsset` & `UDataTable`) · 게임플레이 루프/상점/로비 · Enhanced Input(`IMC`/`IA`) 명세
  - `41 ~ 44` 아이템 · 캐릭터/AI · 월드/정산 통합 구조체 명세서 및 최종 규칙 보완 확정서

---

## 🛠️ 개발 환경 세팅 (Getting Started)

1. **Git LFS 활성화** (최초 1회 실행 필수)
   ```bash
   git lfs install
   ```
2. **프로젝트 파일 생성**
   - `PAE_Project.uproject` 우클릭 → `Generate Visual Studio project files` 실행
   - `PAE_Project.sln` 열기 후 `Development Editor` / `Win64` 빌드