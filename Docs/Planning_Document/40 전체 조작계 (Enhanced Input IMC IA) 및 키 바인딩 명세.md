# 40.전체 조작계 (Enhanced Input IMC/IA) 및 키 바인딩 명세

> **📌 시스템 요약 (Callout)**
> 
> - **핵심 역할:** 상태별 입력 충돌을 원천 차단하는 **`UInputMappingContext (IMC)` 우선순위 스택 전환**, `WBP_Settings`의 **홀드/토글(Hold/Toggle) 사용자 옵션 연동**, 그리고 중복 키(`Z`, `R`, `F`, `Alt+T`)의 트리거 분리 규칙 정의
> - **담당 클래스:** `AHeistPlayerController`, `UPAEInputConfig` (`UDataAsset`), `UTacticalMovementComponent`, `UWeaponComponent`, `UInteractionComponent`
> - **설계 원칙:** ① `Pawn`이 아닌 **`APlayerController`에서 IMC 스택을 중앙 관리**하여 빙의(Possess)·무력화·관전 전환 시 입력 유실 방지 ② 복합 키(`Alt + T`)는 Enhanced Input의 `Chorded Action`으로 구현

### 1. 상태별 `InputMappingContext (IMC)` 우선순위 전환 구조 (Notion `/mermaid` 블록용)

플레이어의 현재 생명 상태(`ELifeState`)와 UI 열람 여부에 따라 4개의 IMC가 우선순위(Priority) 기반으로 동적 추가·제거됩니다.

```mermaid
stateDiagram-v2
    direction LR

    state "IMC_Normal (Priority: 0)<br/>기본 전투 · 이동 · 상호작용" as Normal
    state "IMC_Downed (Priority: 10)<br/>무력화 · 권총 반격 · 시점 ±90°" as Downed
    state "IMC_InventoryOpen (Priority: 20)<br/>2D 그리드 · 회전 · 검색 중단" as Inv
    state "IMC_Spectating (Priority: 30)<br/>구금(Custody) · 팀원 카메라 전환" as Spec

    [*] --> Normal : 하이스트 스폰

    Normal --> Inv : Tab 또는 컨테이너 열기 (이동 입력 차단)
    Inv --> Normal : Tab 또는 ESC 닫기

    Normal --> Downed : 무력화 진입 (치명 부위 0 HP / 클로커 제압)
    Downed --> Normal : 아군 소생 완료 (ReviveAlly)

    Downed --> Spec : 구금 타이머 0 도달 (Custody)
    Spec --> Normal : 휴식(Break) 페이즈 인질 맞교환 복귀
```

### 2. 전체 `InputAction (IA)` 및 기본 키 바인딩 마스터 표

모든 액션 에셋은 `UPAEInputConfig` 데이터 에셋에 매핑되어 C++ `AHeistPlayerController`에서 네이티브 `FGameplayTag` 또는 멤버 포인터로 바인딩됩니다.

#### A. 이동 및 자세 제어 (`IMC_Normal` — Priority 0)

| **C++ UInputAction** | **기능명** | **기본 키** | **트리거 방식 (Trigger)** | **설정 연동 (WBP_Settings)** | **제한 및 예외 규칙** |
| --- | --- | --- | --- | --- | --- |
| **`IA_Move`** | 전후좌우 이동 | `W A S D` | `Down` (2D Axis) | — | `Hold F` 상호작용 중, 테이저 감전 중 완전 잠금    |
| **`IA_Look`** | 시점 회전 | `Mouse XY` | `Down` (2D Axis) | 일반 / 배율별 ADS 감도 분리 | `Hold F` 상호작용 중 좌우 **`±70°`** 클램프 제한 |
| **`IA_Sprint`** | 전력질주 | `Left Shift` | `Down` / `Pressed` | **Hold / Toggle 선택** | 다리 골절(진통제 미복용), 중량 과적(`HeavyOverweight`), 아군 업어가기 중 차단    |
| **`IA_Jump`** | 점프 / 넘기 | `Space` | `Pressed` | — | 중량 과적(`HeavyOverweight`), 다리 손상, 아군 업어가기 중 불가    |
| **`IA_Crouch`** | 앉기 | `C` | `Down` / `Pressed` | **Hold / Toggle 선택** | 앉기 상태 시 잠입 발각(`DetectionGauge`) 거리·속도 감소    |
| **`IA_Prone`** | 엎드리기 | `Z` (단타) | `Tap` (Max 0.2s) | **Hold / Toggle 선택** | `Z` 더블클릭(`ThrowBag`)과 트리거 분리. 아군 업어가기 중 불가 |
| **`IA_LeanLeft`** | 좌측 기울이기 | `Q` | `Down` / `Pressed` | **Hold / Toggle 선택** | 엎드리기(`Prone`) 및 전력질주 중 불가 |
| **`IA_LeanRight`** | 우측 기울이기 | `E` | `Down` / `Pressed` | **Hold / Toggle 선택** | 엎드리기(`Prone`) 및 전력질주 중 불가 |

#### B. 무기, 탄도 및 전투 액션 (`IMC_Normal` — Priority 0)

| **C++ UInputAction** | **기능명** | **기본 키** | **트리거 방식 (Trigger)** | **설정 연동 (WBP_Settings)** | **제한 및 예외 규칙** |
| --- | --- | --- | --- | --- | --- |
| **`IA_Fire`** | 격발 / 수류탄 투척 | `Left Mouse` | `Down` (연사) / `Pressed` | — | 전력질주 후 `Sprint-to-Fire` 지연 경과 후 발사. 탄걸림 시 공이치기 큐 출력 |
| **`IA_AimDownSights`** | 정조준 (`ADS`) | `Right Mouse` | `Down` / `Pressed` | **Hold / Toggle 선택** | 조준경 배율(`1x/2x/4x/8x`)에 따라 개별 마우스 감도 자동 적용 |
| **`IA_Reload`** | 탄창 재장전 | `R` (단타) | `Tap` | — | `TacticalRig`·`Pockets` 내 최고 잔탄 호환 탄창 탐색. **수류탄 들고 있을 시 안전손잡이 해제(쿠킹 시작)**    |
| **`IA_EmergencyReload`** | 긴급 재장전 | `R` (더블클릭) | `MultiTap (2)` | — | 빈 탄창을 인벤토리에 넣지 않고 바닥에 즉시 드랍하며 빠른 재장전 수행 |
| **`IA_CheckMagazine`** | 탄창 잔탄 확인 | `Left Alt + T` | `Chorded Action` | — | 애니메이션 중 사격·질주 제한. 숫자 대신 근사 텍스트(`가득 참`, `절반 이상` 등) 출력    |
| **`IA_InspectOrFix`** | 무기 검사 / 탄걸림 해제 | `L` | `Pressed` | — | 정상 상태 시 무기 외관 3D 검사, 탄걸림(`Malfunction`) 상태 시 노리쇠 후퇴·탄피 제거 수행    |
| **`IA_SwitchFireMode`** | 조정간(발사 모드) 변경 | `B` | `Pressed` | — | `FWeaponSpecRow::SupportedFireModes`(`Semi` ↔ `Burst` ↔ `Auto`) 순환 |
| **`IA_EquipPrimary`** | 주무기 선택 | `1` | `Pressed` | — | `EquippedGearMap[PrimaryWeapon]` 장착 (빈 손·의료품·수류탄 사용 취소 수납 포함) |
| **`IA_EquipSidearm`** | 보조무기(권총) 선택 | `2` | `Pressed` | — | `EquippedGearMap[Sidearm]` 장착 (권총은 근접 벽 충돌 회피 각도가 짧음) |
| **`IA_EquipMelee`** | 근접 무기 선택 | `3` | `Pressed` | — | 근접 무기 슬롯 전환 |
| **`IA_QuickSlot`** | 퀵슬롯 단축키 (`4~8`) | `4`, `5`, `6`, `7`, `8` | `Pressed` | — | `TacticalRig`·`Pockets` 등록 아이템 즉시 사용. 사용 완료 시 동일 `ItemID` 자동 승계    |
| **`IA_EquipGrenade`** | 수류탄 꺼내기 | `G` | `Pressed` | — | `TacticalRig`·`Pockets` 내 수류탄 장착. 안전손잡이 해제 전에는 무기 교체로 수납 가능    |
| **`IA_MeleeBash`** | 근접 개머리판 타격 | `V` | `Pressed` | — | 유리창 즉시 파괴, 적 뒤에서 타격 시 기절 보너스(불도저 제외), **고장 난 금고 드릴 타격 수리**    |

#### C. 상호작용, 물류 및 HUD 제어 (`IMC_Normal` — Priority 0)

| **C++ UInputAction** | **기능명** | **기본 키** | **트리거 방식 (Trigger)** | **비고 및 예외 규칙** |
| --- | --- | --- | --- | --- |
| **`IA_Interact`** | 상호작용 실행 / 홀드 | `F` | `Pressed` + `Hold` | 단일 옵션은 즉시/홀드 실행, 복수 옵션은 드롭다운 선택 항목 실행. 원거리 결박 인질 호출(`F` 단타) 겸용    |
| **`IA_ScrollDropdown`** | 상호작용 드롭다운 선택 | `Mouse Wheel` | `Down` (1D Axis) | 복수 옵션(`문`, `바닥 가방`, `결박 인질`) 조준 시 선택 커서 위아래 이동    |
| **`IA_ThrowBackpack`** | 착용 배낭 던지기 | `Z` (더블클릭) | `MultiTap (2)` | `EquippedGearMap[Backpack]`을 전방으로 물리 투척 (`AWorldItemActor` 스폰)    |
| **`IA_ToggleInventory`** | 개인 인벤토리 열기/닫기 | `Tab` | `Pressed` | 입력 시 `IMC_InventoryOpen` 활성화 및 좌측 고정 인벤토리 UI 출력 |
| **`IA_ToggleObjective`** | 현재 미션 목표 창 토글 | `O` | `Pressed` | 평소 숨겨진 좌측 상단 하이스트 목표 안내 위젯 일시 표시 |
| **`IA_TacticalPing`** *(후순위)* | 전술 핑 마커 찍기 | `Middle Mouse` | `Pressed` | 시선 대상(적·금고·지원 가방·밴) 위치에 3D 핑 마커 생성 (아군 투시 제외) |

#### D. 특수 상태 전용 컨텍스트 (`IMC_Downed` · `IMC_InventoryOpen` · `IMC_Spectating`)

| **소속 IMC (Priority)** | **C++ UInputAction** | **기능명** | **기본 키** | **제한 및 예외 규칙** |
| --- | --- | --- | --- | --- |
| **`IMC_Downed` (10)** | **`IA_DownedLook`** | 무력화 제한 시점 회전 | `Mouse XY` | 바닥 기댄 자세 고정, 시점 좌우 **`±90°`** 클램프 제한 |
| **`IMC_Downed` (10)** | **`IA_DownedFire`** / **`ADS`** / **`Reload`** | 다운 중 권총 반격 | `LMB` / `RMB` / `R` | `bIsDownedFireDisabled == true` 또는 `CloakerPinned` 상태 시 입력 자동 무시 |
| **`IMC_InventoryOpen` (20)** | **`IA_RotateGridItem`** | 드래그 아이템 90° 회전 | `R` | 아이템 드래그 중에만 가로↔세로(`FIntPoint(Y, X)`) 회전 전환 |
| **`IMC_InventoryOpen` (20)** | **`IA_QuickTransfer`** | 빠른 이동 / 빠른 장착 | `Ctrl+LMB` / `Alt+LMB` | `Ctrl+클릭`: 컨테이너↔인벤토리 즉시 이동 / `Alt+클릭`: 빈 장비 슬롯 즉시 장착 |
| **`IMC_InventoryOpen` (20)** | **`IA_SplitStack`** | 스택 아이템 수량 분할 | `Ctrl + Drag` | 탄약·현금 등 `StackCount > 1` 아이템을 빈칸으로 드래그 시 분할 수량 팝업 출력 |
| **`IMC_InventoryOpen` (20)** | **`IA_CloseInventory`** | 인벤토리 닫기 / 검색 중단 | `Tab` / `ESC` | 미확인 검색(`LootSearch`) 진행 중 `ESC` 입력 시 1차로 자동 검색만 중단, 재입력 시 창 닫기 |
| **`IMC_Spectating` (30)** | **`IA_SpectateNextPrev`** | 관전 대상 팀원 전환 | `LMB` / `RMB` | 생존 중인 팀원 간 관전 카메라 순환 |
| **`IMC_Spectating` (30)** | **`IA_SpectateViewMode`** | 관전 시점(1인칭/3인칭) 전환 | `Space` | 관전 대상 팀원의 1인칭 시점과 3인칭 숄더뷰 전환 |

### 3. 중복 키(`Z`, `R`, `F`, `Alt+T`) 충돌 방지 설계 규칙

동일한 물리 키가 여러 상황에서 쓰일 때 오작동이 나지 않도록 Enhanced Input 레벨에서 명확히 분리합니다.

1. **`Z`키 (`엎드리기` vs `가방 던지기`):**
    - `IA_Prone`에는 **`Tap` (최대 홀드 0.2초)** 트리거를, `IA_ThrowBackpack`에는 **`MultiTap (2회 연속 탭)`** 트리거를 부여합니다. `Z`를 한 번만 누르면 즉시 엎드리고, 빠르게 두 번 누르면 엎드리기 대신 등에 멘 배낭을 전방으로 던집니다.
2. **`R`키 (`재장전` vs `수류탄 안전손잡이 해제` vs `아이템 회전`):**
    - 인벤토리 UI가 열리면 `IMC_InventoryOpen` (Priority 20)이 `IMC_Normal` (Priority 0)의 `IA_Reload`를 덮어쓰므로 재장전과 회전이 절대 겹치지 않습니다.
    - 전투 중 `IA_Reload` 콜백 진입 시 현재 장착 무기가 `AThrowableWeaponBase`(수류탄)인지 먼저 검사하여, 수류탄이면 `ReleaseSpoonAndStartFuse()`(쿠킹 시작)를 호출하고 총기면 `ReloadFromRigOrPockets()`를 호출합니다.
3. **`Alt + T` (`잔탄 확인`):**
    - 별도의 보조 액션 `IA_ModifierAlt`(`Left Alt`)를 만들고, `IA_CheckMagazine`(`T`)에 **`Chorded Action (IA_ModifierAlt)`** 트리거를 연결해 `Alt`를 누른 상태에서만 `T` 입력이 발동되도록 보장합니다.

### 4. 단계별 개발 체크리스트

- [ ]  **1단계 (`PAECore` & `IMC_Normal` 코어):** `UPAEInputConfig` 데이터 에셋 구조체 생성, `IA_Move`·`IA_Look`·`IA_Sprint`·`IA_Crouch`·`IA_Prone`·`IA_Lean` 및 사격·재장전·상호작용 바인딩
- [ ]  **2단계 (트리거 분리 및 옵션 연동):** `Z` 더블클릭(`MultiTap`) 가방 투척, `Alt + T`(`Chorded Action`) 잔탄 확인, `WBP_Settings` 홀드/토글 및 배율별 감도 실시간 반영
- [ ]  **3단계 (상태별 IMC 스위칭):** `IMC_Downed`(±90° 시점 클램프), `IMC_InventoryOpen`(회전·분할·검색 중단), `IMC_Spectating` 자동 전환 파이프라인 완성