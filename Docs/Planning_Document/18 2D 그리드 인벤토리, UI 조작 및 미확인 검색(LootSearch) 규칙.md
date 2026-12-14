# 18.2D 그리드 인벤토리, UI 조작 및 미확인 검색(LootSearch) 규칙

`UInventoryComponent`와 UI 위젯(`WBP_InventoryMain`)이 공유하는 **2D 좌표 점유 판정, 컨테이너 중첩·접기, 스택 연산, 무게 재귀 합산, 그리고 파밍 검색(`LootSearch`) 파이프라인**에 대한 상세 규칙입니다.

### 1. 2D 그리드 좌표계 및 점유 판정 규칙

#### A. 그리드 좌표계 정의

- 모든 컨테이너(`TacticalRig`, `Backpack`, `Pockets`, `TrunkGridInventory`, 월드 파밍 상자 등)는 좌측 상단을 원점 `(0, 0)`으로 하는 2차원 정수 격자(`FIntPoint InternalGridSize`, `Width × Height`)를 가집니다.
- 아이템의 `GridPosition`은 해당 아이템이 차지하는 영역의 가장 좌측 상단 셀 좌표 `(StartX, StartY)`를 가리킵니다.

#### B. 실효 점유 크기 및 회전 (`GetEffectiveGridSize` & `RotateItem`)

1. **기본 크기 및 회전 변환:**
    - `bIsRotated == false`일 때 점유 크기는 `(BaseGridSize.X, BaseGridSize.Y)`입니다.
    - 드래그 중 `R`키 입력 시 `bIsRotated`가 토글되며, `bIsRotated == true`일 때 점유 크기는 `(BaseGridSize.Y, BaseGridSize.X)`로 가로·세로가 반전됩니다.
    - 가로와 세로 길이가 같은 **정사각형 아이템(`BaseGridSize.X == BaseGridSize.Y`)은 `R`키 회전 입력을 무시**하여 불필요한 상태 변화를 방지합니다.
2. **가방/리그 접기 (`FoldContainer`) 규칙:**
    - 컨테이너 속성을 가진 아이템(`TacticalRig`, `Backpack`)을 다른 컨테이너 내부 그리드로 드래그할 때, 다음 **두 가지 조건을 모두 만족**하면 자동으로 접힌 상태(`bIsFolded = true`)로 전환됩니다.
        - **조건 1:** 해당 컨테이너의 `NestedContainerItems` 배열이 완전히 비어 있을 것 (`Num() == 0`).
        - **조건 2:** 목표가 장비 착용 슬롯(`EquippedGearMap`)이 아닌 **2D 그리드 내부 공간**일 것.
    - `bIsFolded == true`인 아이템은 실효 점유 크기가 `BaseGridSize` 대신 `FoldedGridSize`로 계산됩니다.
    - 접힌 상태의 가방은 더블클릭해도 내부 그리드 창이 열리지 않으며, 장착 슬롯으로 옮기거나 바닥에 드랍할 때 자동으로 `bIsFolded = false`로 펼쳐집니다.

#### C. 칸 충돌 검사 알고리즘 (`CanPlaceItemAt`)

아이템 인스턴스 `ItemA`를 목표 컨테이너 `TargetContainer`의 `(StartX, StartY)`에 배치할 때, 아래 순서대로 검증합니다.

1. **경계 이탈 검사:**
    - `StartX >= 0` 및 `StartY >= 0`이어야 합니다.
    - `StartX + EffectiveSize.X <= TargetContainer.InternalGridSize.X` 및 `StartY + EffectiveSize.Y <= TargetContainer.InternalGridSize.Y`를 만족해야 합니다.
2. **자기 자신 제외 및 셀 점유 중복 검사:**
    - `TargetContainer` 내부에 이미 배치된 모든 아이템의 점유 셀 맵(`TMap<FIntPoint, FGuid> CellOccupancyMap`)을 조회합니다.
    - `(StartX, StartY)`부터 `(StartX + EffectiveSize.X - 1, StartY + EffectiveSize.Y - 1)`까지의 모든 셀 `(X, Y)`를 순회하며, 해당 셀에 등록된 `FGuid`가 존재하고 그 값이 `ItemA.InstanceID`와 다르면 배치 불가(`false`)를 반환합니다.
3. **컨테이너 자기 포함(무한 루프) 방지:**
    - `ItemA`가 컨테이너 아이템인 경우, `TargetContainer`가 `ItemA` 자신 또는 `ItemA`의 하위 자식 컨테이너인지 계층을 역추적하여 동일 `InstanceID`가 발견되면 배치를 거부합니다.

### 2. 스택 분할(`SplitStack`) 및 병합(`MergeStack`) 규칙

| **연산 유형** | **발동 조건** | **세부 처리 로직 및 예외 규칙** |
| --- | --- | --- |
| **스택 병합**

(`MergeStack`) | 드래그 중인 아이템 `Source`를 동일한 `ItemID`를 가진 `Target` 위에 드롭 | • `Target.MaxStackCount <= 1`이면 병합하지 않고 일반 위치 교환/배치 불가 판정으로 넘어갑니다.

• `Sum = Target.CurrentStackCount + Source.CurrentStackCount`를 계산합니다.

• **`Sum <= MaxStackCount`:** `Target.CurrentStackCount = Sum`으로 갱신하고 `Source` 인스턴스를 삭제합니다.

• **`Sum > MaxStackCount`:** `Target`을 `MaxStackCount`까지 채우고, `Source.CurrentStackCount = Sum - MaxStackCount`로 남긴 채 원래 위치로 복귀시킵니다. |
| **스택 분할**

(`SplitStack`) | `Ctrl`키를 누른 상태로 `CurrentStackCount >= 2`인 아이템을 빈칸으로 드래그 | • 분할 수량 입력 UI(기본값: 절반 `Floor(Count / 2)`)를 띄워 확정합니다.

• 드롭 대상 좌표에 `CanPlaceItemAt`이 실패하면 분할을 즉시 취소합니다.

• 성공 시 원본의 수량을 차감하고, 새로운 `FGuid`를 발급받은 신규 `FItemInstanceData` 인스턴스를 목표 좌표에 생성합니다. |

### 3. 동적 무게 재계산 파이프라인 (`RecalculateTotalWeight`)

인벤토리 내 아이템 이동, 획득, 버리기, 탄약 삽탄/발사, 파츠 탈부착 이벤트가 발생할 때마다 서버 권한으로 무게를 즉시 재계산합니다.

1. **재귀 합산 구조:**
    - `CalculateItemRecursiveWeight(Item)` 함수는 다음 순서로 무게를 합산합니다.
        1. 아이템 자체 기본 무게: `StaticData.BaseWeight * Item.CurrentStackCount`
        2. 총기 부착 파츠(`AttachedParts`)가 있을 경우 각 파츠의 무게 합산
        3. 탄창(`Magazine`)이거나 총기에 탄창이 장착된 경우, `LoadedAmmoStack`에 들어있는 개별 탄약(`AmmoID`)의 무게 합산
        4. 컨테이너 아이템일 경우 `NestedContainerItems` 내 모든 자식 아이템에 대해 `CalculateItemRecursiveWeight` 재귀 호출
2. **플레이어 과적 상태 갱신:**
    - `EquippedGearMap`의 모든 슬롯(총기, 방탄복, 헬멧, 조끼, 배낭, 주머니, 지원 가방)의 재귀 무게를 합산하여 `APlayerCharacter::TotalCarriedWeight`를 갱신합니다.
    - `TotalCarriedWeight > OverweightThreshold`가 되면 이동 속도 감속 및 스태미나 소모 배율 증가 디버프가 즉시 적용됩니다.

### 4. 인벤토리 및 루팅 UI 열람 중 캐릭터 행동 규칙

- **UI 오픈 트리거:**
    - `Tab`키: 개인 장비창(`EquippedGearMap`) 및 소지 컨테이너(`TacticalRig`, `Backpack`, `Pockets`)만 열람합니다.
    - `F`키(월드 컨테이너/시체/금고/밴 트렁크 상호작용): 좌측: 내 인벤토리 / 우측: 대상 컨테이너가 나란히 열립니다.
- **조작 제한 (타르코프 방식):**
    - UI가 열린 상태(`bIsInventoryOpen == true`)에서도 **`WASD` 키보드 이동(걷기·앉기)은 정상 작동**합니다.
    - 단, 마우스 커서가 UI 조작에 할당되므로 **시점 회전(마우스 룩), 좌클릭 사격, 우클릭 정조준(ADS), 무기 교체 입력은 모두 잠깁니다**.
- **강제 종료 조건:**
    - 월드 컨테이너 파밍 중 `WASD` 이동으로 대상 액터와의 상호작용 최대 거리(예: `2.5m`)를 벗어나거나, 플레이어가 피격되어 `Downed` 상태가 되면 파밍 UI와 진행 중인 검색 상태가 즉시 강제 종료됩니다.

### 5. 미확인 아이템 검색(`LootSearch`) 및 멀티플레이 동기화 규칙

#### A. 검색 상태(`LootSearch`) 진입 및 순차 자동 검색

1. **초기 생성 상태:**
    - 맵의 금고, 서랍, 무기 상자 등에 스폰되는 전리품 및 장비는 초기 생성 시 `bIsIdentified = false` (미확인 실루엣 상태)로 생성됩니다. (플레이어가 직접 바닥에 버린 아이템이나 초기 지참 장비는 `bIsIdentified = true`입니다.)
2. **자동 순차 검색 순서 (`Y` 우선 오름차순):**
    - 플레이어가 컨테이너를 열었을 때 내부에 `bIsIdentified == false`인 아이템이 1개 이상 존재하면 캐릭터의 상호작용 상태가 `PlayerInteractType = LootSearch`로 자동 전환됩니다.
    - 검색 우선순위는 컨테이너 그리드의 **좌측 상단 `(0, 0)`에서 시작하여 가로 방향(`X` 증가)으로 훑은 뒤 다음 줄(`Y` 증가)로 내려가는 우측 하단 방향 순서**입니다.
    - 현재 검색 대상 아이템의 `IdentifyDuration`(예: `1.0초 ~ 2.5초`)만큼 진행률(`InteractProgress`)이 차오르면 `bIsIdentified = true`로 전환되고 아이콘·이름이 공개되며, 즉시 다음 미확인 아이템 검색으로 자동 이행됩니다.

#### B. 수동 클릭 검색 및 검색 중단 예외 처리

1. **개별 아이템 수동 검색 (우선순위 지정):**
    - 자동 검색이 진행 중이거나 중단된 상태에서 플레이어가 특정 미확인 아이템을 마우스 좌클릭 또는 우클릭 → `[검색]`을 선택하면, 기존 순서를 건너뛰고 **클릭한 해당 아이템을 최우선 검색 대상**으로 즉시 전환합니다.
2. **검색 중단(`ESC` / UI 중단 버튼):**
    - 컨테이너 UI 상단의 검색 진행 표시줄 옆 **`[X]` 중단 버튼**을 클릭하거나 `ESC`키를 누르면 진행 중인 `LootSearch` 상태만 즉시 취소됩니다.
    - 검색이 중단된 후에도 컨테이너 UI 창 자체는 닫히지 않고 유지되며, 플레이어가 원하는 미확인 아이템을 우클릭하여 개별 검색을 다시 시작할 수 있습니다.

#### C. 멀티플레이어 검색 결과 동기화 (`Replication`)

- `bIsIdentified` 플래그는 월드 컨테이너 내부 `FItemInstanceData` 구조체의 서버 복제(Replicated) 변수로 관리됩니다.
- **플레이어 A**가 금고의 아이템을 검색하여 `bIsIdentified = true`로 밝히면, **플레이어 B**가 같은 금고를 열거나 동시에 보고 있을 때 별도의 재검색 시간 없이 **이미 확인된 아이템으로 즉시 표시**됩니다.
- 만약 플레이어 A가 특정 아이템을 검색하는 도중 플레이어 B가 같은 컨테이너를 열면, 플레이어 B의 UI에는 플레이어 A가 이미 밝힌 아이템은 공개 상태로 보이고, 아직 `bIsIdentified == false`인 다음 미확인 아이템부터 검색이 이어집니다.