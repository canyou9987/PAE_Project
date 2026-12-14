# 34.SaveGame, 은신처 창고(Stash) 및 메타 데이터 명세

> **📌 시스템 요약 (Callout)**
> 
> - **핵심 역할:** 플레이어의 영구 자산(`USaveGame`), 은신처 창고(`Stash`) 2D 그리드, 무기 프리셋, 상점·내구도 수리 경제, 출격 전 로드아웃 스냅샷 검증, 그리고 하이스트 종료 후 3단계 정산 결과의 영구 저장 및 정적 메타 데이터(`UPrimaryDataAsset` / `UDataTable`) 구조 정의
> - **담당 클래스:** `UHeistSaveGame`, `UHeistPersistenceSubsystem` (`UGameInstanceSubsystem`), `UItemDataAsset`, `UDataTable` (`DT_Items`, `DT_Ammo`, `DT_Contracts`)
> - **데이터 분리 및 동기화 원칙:** 변하지 않는 아이템 원본 스탯은 정적 메타 데이터(`DataAsset` / `DataTable`)에 두고, 세이브 파일(`FItemInstanceData`)에는 **고유 `InstanceID`, 좌표, 현재 내구도, 장전된 탄약 배열, 부착 파츠 트리**만 저장하여 용량을 최소화하고 밸런스 패치 호환성을 보장

### 1. 정적 메타 데이터 계층 (`UPrimaryDataAsset` & `UDataTable`)

인게임과 은신처 창고가 공통으로 참조하는 읽기 전용(Read-Only) 마스터 데이터베이스 구조입니다.

| **데이터 테이블 / 에셋** | **핵심 식별자 (RowName)** | **포함되는 정적 메타 필드** | **활용 위치** |
| --- | --- | --- | --- |
| **`UItemDataAsset`**

*(아이템 공통 마스터)* | `ItemID` (`FName`) | • 기본 표시 이름, 설명, 카테고리(`Weapon`, `Armor`, `Ammo`, `Medical`, `Loot`, `Key`)

• 기본 그리드 크기(`BaseGridSize`), 접힘 크기(`FoldedGridSize`), 최대 스택(`MaxStackCount`)

• 단위 무게(`BaseWeight`), 기본 상점 구매가 / 판매가, 식별 소요 시간(`IdentifyDuration`)

• 3D 스태틱/스켈레탈 메쉬 및 인벤토리 아이콘 텍스처 | 인벤토리 2D 배치, 재귀 무게 연산, `WBP_ItemInspect` 3D 프리뷰, 상점 거래 |
| **`DT_WeaponSpecs`**

*(총기 세부 스펙)* | `WeaponID` (`FName`) | • 발사 모드(`Semi`, `Burst`, `Auto`), 분당 발사수(`RPM`), 기본 총구 속도(`MuzzleVelocity`)

• 기본 에르고노믹스(`BaseErgonomics`), 수직/수평 반동 계수, 총기 길이(`WeaponLength`)

• 장착 가능한 파츠 소켓 목록(`Muzzle`, `Optic`, `Grip`, `Magazine`, `Stock`) 및 호환 탄창 `ItemID` 목록 | 격발·반동 연산, 근접 벽 충돌(`Weapon Obstruction`), 무기 모딩 및 탄창 호환 체크 |
| **`DT_AmmoBallistics`**

*(탄약 탄도·관통)* | `AmmoID` (`FName`) | • 구경(`Caliber`), 살상 데미지(`FleshDamage`), 관통력(`PenetrationPower`), 방어구 파괴율(`ArmorDamageRatio`)

• 둔기 충격 투과율(`BluntThroughput`), 도탄 확률 보정치, 출혈·골절 유발 확률, 탄두 중량 | `ABallisticProjectile` 관통·도탄·7부위 피해 파이프라인 |
| **`DT_ArmorAndContainer`**

*(방어구·조끼·가방)* | `GearID` (`FName`) | • 방호 클래스(`ArmorClass: 1~6`), 최대 내구도(`MaxDurability`), 방탄 재질(`MaterialType`: 아라미드/세라믹/강철)

• 보호 부위 배열(`ProtectedBodyParts`), 이동 속도·에르고노믹스 페널티

• 내부 컨테이너 그리드 크기(`ContainerGridWidth × Height`) 및 특수 슬롯 구조 | 피격 방어 연산, 내구도 수리 비용 산출, `TacticalRig` / `Backpack` 그리드 생성 |
| **`DT_HeistContracts`**

*(하이스트 계약·맵)* | `ContractID` (`FName`) | • 맵 레벨 에셋 경로, 목표 전리품 최소 금액(`RequiredLootValue`), 기본 웨이브 난이도 배율

• 허용 페이저 응답 한도(`MaxPagerResponses`), 탈출 밴 기본 대기 시간, 사전계획 옵션 목록 | 로비 계약 브리핑, `AHeistGameMode` 초기화, `UWaveDirectorSubsystem` 난이도 스케일링 |

### 2. 영구 저장 스키마 (`UHeistSaveGame`) 구조

로컬 슬롯(`SaveGames/HeistProfile_01.sav`)에 직렬화되는 동적 세이브 데이터 구조입니다.

```mermaid
classDiagram
    class UHeistSaveGame {
        +FProfileMeta ProfileMeta
        +int64 CashBalance
        +FStashStorage StashStorage
        +TMap~EEquipmentSlot, FItemInstanceData~ EquippedGearMap
        +TArray~FWeaponBuildPreset~ SavedWeaponPresets
    }

    class FProfileMeta {
        +int32 SaveVersion
        +FString PlayerNickname
        +FCareerStats CareerStats
    }

    class FCareerStats {
        +int32 TotalExtractions
        +int32 TotalFailedRaids
        +int64 TotalEarnings
        +int32 TotalKills
        +int32 CivilianKills
    }

    class FStashStorage {
        +FIntPoint StashGridSize
        +TArray~FItemInstanceData~ StashItems
        +TArray~FItemInstanceData~ OverflowClaimBox
    }

    class FItemInstanceData {
        +FGuid InstanceID
        +FName ItemID
        +FIntPoint GridPosition
        +bool bIsRotated
        +int32 StackCount
        +float CurrentDurability
        +bool bIsFolded
        +TArray~FName~ LoadedAmmoStack
        +TMap~EPartSlot, FItemInstanceData~ AttachedParts
        +TArray~FItemInstanceData~ NestedContainerItems
    }

    class FWeaponBuildPreset {
        +FString PresetName
        +FName BaseWeaponItemID
        +TMap~EPartSlot, FName~ PartItemIDMap
    }

    UHeistSaveGame *-- "1" FProfileMeta : 포함
    FProfileMeta *-- "1" FCareerStats : 포함
    UHeistSaveGame *-- "1" FStashStorage : 창고 데이터
    UHeistSaveGame *-- "0..7" FItemInstanceData : 장착 장비(ActiveLoadout)
    UHeistSaveGame *-- "0..*" FWeaponBuildPreset : 무기 프리셋

    FStashStorage *-- "0..*" FItemInstanceData : 보관 아이템
    FItemInstanceData *-- "0..*" FItemInstanceData : 부착 파츠 / 중첩 가방(재귀)
```

### 3. 은신처 창고(`Stash`), 상점·수리 및 출격/정산 연동 규칙 표

| **시스템 영역** | **작동 규칙 및 연산 공식** | **예외 및 데이터 무결성 처리** |
| --- | --- | --- |
| **은신처 창고 & 로드아웃 편성** | • 로비에서 `StashItems`(우측)와 `EquippedGearMap`(좌측) 간 2D 그리드 드래그 & 드롭으로 출격 장비를 자유롭게 세팅

• 장비 장착·탄창 삽탄 시 **출격 예상 총 중량(`TotalCarriedWeight`)과 과적 경고 임계치**를 실시간 미리보기 출력 | • 창고 내 빈 가방 수납 시에도 동일하게 `bIsFolded = true` 축소 크기 적용

• 출격 버튼 확정 시 창고에서 `EquippedGearMap`으로 이동한 장비는 출격 스냅샷으로 잠금 처리 |
| **상점 거래 (구매 / 판매)** | • **구매:** `CashBalance >= ItemPrice` 검증 후 차감 및 `StashGridInventory` 빈칸 자동 배치

• **판매:** 창고 아이템을 상점 판매 영역에 드롭 시 내구도 비율이 반영된 가격만큼 `CashBalance` 즉시 가산 | • 창고에 빈 그리드 공간이 부족하면 구매 버튼을 비활성화하고 공간 부족 안내 출력

• 전리품(`Loot`) 카테고리는 상점 일괄 판매 지원 |
| **장비 수리 (`Repair`)** | • 손상된 총기·방탄복·헬멧 수리 시 내구도를 복구하되, **수리량에 비례해 최대 내구도(`MaxDurability`) 상한이 소폭 영구 감소** (방탄 재질별 감소율 차등: 세라믹 > 강철 > 아라미드) | • 수리 비용은 복구되는 내구도 포인트와 장비 기본 가치에 비례해 산출 |
| **출격 스냅샷 & 귀환 정산 반영** | • **출격 시:** 클라이언트가 `ActiveLoadout` 스냅샷을 리슨 서버에 전송해 세션 캐릭터 생성

• **탈출 성공 시:** 서버가 확정한 3단계 정산 결과(`트렁크 배당 + 개인 전리품 판매금 + 보존된 개인 장비·가방`)를 `UHeistSaveGame`에 반영

• **구금(`Custody`) / 이탈 시:** 출격 시 지참했던 `ActiveLoadout`은 영구 소실(창고 미반환) | • **창고 공간 부족 예외:** 탈출 후 가져온 보존 장비·가방을 넣을 창고 빈칸이 부족할 경우, 사라지지 않고 임시 수령 보관함(`OverflowClaimBox`)에 보관되어 창고 정리 후 수령 가능 |
| **저장 시점 및 백업 로테이션** | • 자동 저장 트리거: ① 상점 구매·판매·수리 직후 ② 출격 시작 직전(지참 장비 차감 확정) ③ 하이스트 종료 정산 완료 직후 | • 크래시·강제 종료로 인한 세이브 파손을 막기 위해 저장 시 기존 `.sav`를 `_backup.sav`로 먼저 복사한 뒤 신규 파일 기록 |

### 4. 단계별 개발 체크리스트

- [ ]  **1단계 (메타 DB 및 세이브 코어):** `UItemDataAsset` 및 `DT_WeaponSpecs`·`DT_AmmoBallistics` 테이블 정의, `UHeistSaveGame` 창고 2D 그리드 직렬화, 로비 장비 장착·해제 루프
- [ ]  **2단계 (상점·수리 및 재귀 직렬화):** 상점 구매·판매 트랜잭션, 최대 내구도 상한 차감형 수리 시스템, 탄창 `LoadedAmmoStack`·파츠 트리·중첩 컨테이너 재귀 저장
- [ ]  **3단계 (멀티 세션 연동 및 안전장치):** 출격 로드아웃 스냅샷 서버 검증, 하이스트 종료 후 3단계 정산 결과 자동 반영 및 공간 부족 시 임시 수령 보관함(`OverflowClaimBox`), 백업 세이브 로테이션