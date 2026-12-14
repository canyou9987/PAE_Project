# 41.아이템 데이터 구조체 통합 명세서 (정적 DA/DT & 동적 인스턴스)

> **📌 설계 요약 (Callout)**
> 
> - **핵심 구조:** 아이템 데이터는 크게 **3단계 계층**으로 분리됩니다.
>     1. **정적 마스터 (`UItemDataAsset` + `DT_*`):** 변하지 않는 원본 스탯·메시·가격 (읽기 전용)
>     2. **네트워크 동기화 엔트리 (`FInventoryItemEntry` / `FFastArraySerializer`):** 인게임 중 1차원으로 평탄화되어 실시간 델타 복제되는 런타임 구조체
>     3. **저장·월드 트리 구조체 (`FItemInstanceData`):** 세이브 파일(`UHeistSaveGame`), 바닥 드랍(`AWorldItemActor`), 3D 검사 스튜디오에서 사용하는 계층형 구조체
> - **추가 보완:** 기존 명세에서 빠졌던 **투척물(`DT_GrenadeSpecs`)**, **열쇠·전리품(`DT_KeyAndLootSpecs`)**, **상인·상점 재고(`DT_Merchants`, `DT_MerchantStock`)** 구조체 필드를 모두 포함했습니다.

### 1. 아이템 정적(DA/DT) ↔ 동적(Net/Save) 구조체 전체 UML (`classDiagram`)

노션 `/mermaid` 블록에 그대로 붙여넣어 확인하실 수 있는 코드입니다.

```mermaid
classDiagram
    direction TB

    %% 1. 정적 마스터 (DA & DT)
    class UItemDataAsset {
        <<PrimaryDataAsset - Static>>
        +FName ItemID
        +FText DisplayName
        +FGameplayTag CategoryTag
        +FIntPoint BaseGridSize
        +FIntPoint FoldedGridSize
        +int32 MaxStackCount
        +float BaseWeight
        +int64 BaseBuyPrice
        +int64 BaseSellPrice
        +float IdentifyDuration
        +TSoftObjectPtr~UTexture2D~ StaticIcon
        +TSoftObjectPtr~UStaticMesh~ WorldMesh
        +FDataTableRowHandle DetailSpecRowHandle
    }

    class FGrenadeSpecRow {
        <<TableRowBase - Static>>
        +EGrenadeType GrenadeType
        +float FuseDuration
        +float ExplosionRadius
        +float MaxDamage
        +int32 ShrapnelCount
        +float FlashBlindDuration
        +float SmokeDuration
    }

    class FKeyAndLootSpecRow {
        <<TableRowBase - Static>>
        +int32 MaxKeyUses
        +FGameplayTag TargetLockTag
        +ELootRarity RarityTier
        +bool bRequireTrunkForMissionGoal
    }

    class FMerchantStockRow {
        <<TableRowBase - Static>>
        +FName MerchantID
        +FName ItemID
        +int32 StockLimitPerReset
        +float BuyPriceMultiplier
        +float SellPriceMultiplier
    }

    %% 2. 동적 런타임 네트워크 구조체 (1D 평탄화)
    class FInventoryItemEntry {
        <<FFastArraySerializerItem - Net>>
        +FGuid InstanceID
        +FGuid ParentContainerID
        +FName ItemID
        +FIntPoint GridPosition
        +bool bIsRotated
        +int32 StackCount
        +float CurrentDurability
        +float CurrentMaxDurability
        +bool bIsFolded
        +bool bIsIdentified
        +TArray~FName~ LoadedAmmoStack
        +EPartSlot AttachedToPartSlot
    }

    %% 3. 동적 세이브 & 월드 트리 구조체 (계층형)
    class FItemInstanceData {
        <<USTRUCT - Save & World>>
        +FGuid InstanceID
        +FName ItemID
        +FIntPoint GridPosition
        +bool bIsRotated
        +int32 StackCount
        +float CurrentDurability
        +float CurrentMaxDurability
        +bool bIsFolded
        +TArray~FName~ LoadedAmmoStack
        +TMap~EPartSlot, FItemInstanceData~ AttachedParts
        +TArray~FItemInstanceData~ NestedContainerItems
    }

    UItemDataAsset --> FGrenadeSpecRow : DetailSpecRowHandle
    UItemDataAsset --> FKeyAndLootSpecRow : DetailSpecRowHandle
    FMerchantStockRow --> UItemDataAsset : ItemID 참조

    FInventoryItemEntry ..> UItemDataAsset : ItemID로 정적 스탯 조회
    FItemInstanceData ..> UItemDataAsset : ItemID로 정적 스탯 조회
    FItemInstanceData <--> FInventoryItemEntry : 출격·루팅 시 트리 ↔ 평탄화 변환
```

### 2. 보완된 정적 `UDataTable` 행 구조체 (`FTableRowBase`) 명세

기존 명세서의 5종(`무기`, `파츠`, `탄약`, `방어구·가방`, `의료품`)에 더해, 아이템 체계를 완성하는 **4종의 추가 테이블 구조체**입니다.

#### ① `FGrenadeSpecRow` (`DT_GrenadeSpecs` — 파편탄·연막탄·섬광탄)

| **필드 타입 및 변수명** | **설명 및 밸런싱 용도** |
| --- | --- |
| `EGrenadeType GrenadeType` | 투척물 유형 (`Frag` 파편수류탄, `Smoke` 연막탄, `Flashbang` 섬광탄) |
| `float FuseDuration` | 안전손잡이 해제(`R` 또는 투척) 후 기폭까지 걸리는 신관 시간 (`3.5s ~ 4.0s`) |
| `float ExplosionRadius` | 최대 유효 반경 (`cm`) |
| `float MaxDamage` / `int32 ShrapnelCount` | 파편탄 중심 폭발 데미지 및 방사형 파편 라인트레이스 개수 (`30 ~ 50개`) |
| `float FlashBlindDuration` | 섬광탄 시선 각도 내 피격 시 화이트아웃 및 잔상 지속 시간 (`초`) |
| `float SmokeDuration` / `float SmokeRadius` | 연막탄 전개 후 AI 시야(`UAISense_Sight`) 차단 콜리전 유지 시간 및 반경 |

#### ② `FKeyAndLootSpecRow` (`DT_KeyAndLootSpecs` — 열쇠·열쇠카드·하이스트 전리품)

| **필드 타입 및 변수명** | **설명 및 밸런싱 용도** |
| --- | --- |
| `int32 MaxKeyUses` | 열쇠/카드 최대 사용 횟수 (`-1`이면 무한 사용, `1`이면 일회용 키카드) |
| `FGameplayTag TargetLockTag` | 이 열쇠가 해제할 수 있는 문·금고 태그 (예: `Lock.Bank.SecurityRoom`, `Lock.Vault.InnerGate`) |
| `ELootRarity RarityTier` | 전리품 희귀도 (`Common`, `Rare`, `Valuable`, `HighValueTarget`) — 스폰 테이블 가중치 연동 |
| `bool bRequireTrunkForMissionGoal` | 탈출 밴 `TrunkGridInventory`에 적재해야 미션 목표 금액(`RequiredLootValue`)에 합산되는 대형 전리품 여부 |

#### ③ `FMerchantSpecRow` (`DT_Merchants` — 상인 마스터)

| **필드 타입 및 변수명** | **설명 및 밸런싱 용도** |
| --- | --- |
| `FName MerchantID` | 상인 고유 키 (`ArmsDealer`, `Quartermaster`, `FixerAndMedic`) |
| `FText MerchantName` | UI 탭에 표시될 상인 이름 및 소개 |
| `TArray<FGameplayTag> AcceptedSellCategories` | 이 상인이 매입하는 아이템 카테고리 태그 목록 |
| `bool bCanRepairWeapons` / `bool bCanRepairArmor` | 무기 수리 가능 여부 / 방어구 수리 가능 여부 |
| `float StandardRepairCostRatio` / `float PremiumRepairCostRatio` | 일반 현장 수리 vs 정밀 공방 수리 비용 배율 (`1.0x` vs `2.5x`) |
| `float StandardMaxDurabilityLoss` / `float PremiumMaxDurabilityLoss` | 수리 시 최대 내구도(`CurrentMaxDurability`) 영구 차감 계수 (`0.15f` vs `0.04f`) |

#### ④ `FMerchantStockRow` (`DT_MerchantStock` — 상인별 판매 품목)

| **필드 타입 및 변수명** | **설명 및 밸런싱 용도** |
| --- | --- |
| `FName MerchantID` | 판매 주체 상인 ID (`DT_Merchants` 참조) |
| `FName ItemID` | 판매할 아이템 ID (`UItemDataAsset` 참조) |
| `int32 StockLimitPerReset` | 1회 정비 주기당 최대 구매 가능 수량 (`-1`이면 무제한 판매) |
| `float BuyPriceMultiplier` | `UItemDataAsset::BaseBuyPrice`에 곱해지는 상인별 가격 보정 배율 |

### 3. 동적 아이템 구조체 (`FInventoryItemEntry` & `FItemInstanceData`) 상세 명세

실제 플레이어가 소지하고, 바닥에 떨어뜨리고, 네트워크로 동기화하며, 세이브 파일에 기록하는 **런타임 아이템 객체**의 구조체입니다.

#### ① `FInventoryItemEntry` (`FFastArraySerializerItem` — 네트워크 복제용 평탄화 구조체)

언리얼 5의 `FFastArraySerializer`는 중첩 배열 내부 수정을 감지하지 못하므로, **모든 아이템을 1차원 배열(`FInventoryFastArray`)에 넣고 `ParentContainerID`로 계층을 연결**합니다.

| **필드 타입 및 변수명** | **설명 및 네트워크 동기화 규칙** |
| --- | --- |
| `FGuid InstanceID` | 전 세계 유일 아이템 식별자 (`FGuid::NewGuid()`) |
| `FGuid ParentContainerID` | 이 아이템이 속한 부모 컨테이너의 `InstanceID` (최상위 슬롯·주머니·금고 루트일 경우 `Invalid Guid`) |
| `FName ItemID` | `UItemDataAsset` 조회 키 |
| `FIntPoint GridPosition` | 부모 그리드 내 좌상단 기준 `(X, Y)` 좌표 |
| `bool bIsRotated` | `R`키로 90도 회전 배치되었는지 여부 (`true`면 `Size.Y × Size.X`로 판정) |
| `int32 StackCount` | 현재 중첩 수량 (탄약, 현금 다발, 소모품 등) |
| `float CurrentDurability` | 현재 내구도 또는 잔여 의료 포인트 (탄창·전리품 등 내구도 없는 아이템은 `-1.0f`) |
| `float CurrentMaxDurability` | 수리로 인해 영구 차감된 **현재 최대 내구도 상한** (`UItemDataAsset`의 초기 최대값 이하) |
| `bool bIsFolded` | 빈 가방 접기 상태 여부 (`true`일 때 `FoldedGridSize` 적용, 내용물 수납 시 `false` 강제) |
| `bool bIsIdentified` | 컨테이너 미확인 검색(`LootSearch`) 완료 여부 (`false`면 클라 UI에서 `?` 돋보기 표시) |
| `TArray<FName> LoadedAmmoStack` | 탄창 내부에 장전된 탄약의 `AmmoID` 1발 단위 LIFO 스택 (예: 철갑탄+일반탄 혼합 삽탄 지원) |
| `FName ChamberedAmmoID` | 총기 약실(`Chamber`)에 장전되어 있는 1발의 `AmmoID` (비어 있으면 `NAME_None`) |
| `EPartSlot AttachedToPartSlot` | 총기 본체(`ParentContainerID`)에 파츠로 장착된 경우, 해당 파츠가 꽂힌 슬롯 (`Muzzle`, `Optic` 등) |

#### ② `FItemInstanceData` (`USTRUCT` — 세이브 파일 · 월드 드랍 · 3D 스튜디오용 트리 구조체)

`UHeistSaveGame`, `AWorldItemActor`(바닥 드랍), `AItemInspectStudio`(3D 회전 프리뷰)에서는 네트워크 복제 제약이 없으므로 **파츠(`AttachedParts`)와 가방 내부 아이템(`NestedContainerItems`)을 직관적인 트리 구조**로 다룹니다.

```
USTRUCT(BlueprintType)
struct PAECORE_API FItemInstanceData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FGuid InstanceID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName ItemID = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FIntPoint GridPosition = FIntPoint::ZeroValue;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bIsRotated = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 StackCount = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float CurrentDurability = -1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float CurrentMaxDurability = -1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bIsFolded = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FName> LoadedAmmoStack;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName ChamberedAmmoID = NAME_None;

    // 총기 본체일 경우 부착된 파츠 트리 (슬롯 -> 파츠 인스턴스)
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TMap<EPartSlot, FItemInstanceData> AttachedParts;

    // 전술 조끼 또는 배낭일 경우 내부에 수납된 아이템 배열
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FItemInstanceData> NestedContainerItems;
};
```

### 4. 두 동적 구조체 간 상호 변환 유틸리티 (`FInventorySerializationHelper`)

`PAEInventory` 모듈에 정적 헬퍼 함수를 두어 두 구조체 간 변환을 단일화합니다.

- **`FlattenTreeToFastArray(const FItemInstanceData& RootItem, TArray<FInventoryItemEntry>& OutEntries)`:**
    - 출격 시작 시 창고의 `EquippedGearMap`을 인게임 `UInventoryComponent`로 옮길 때, 또는 바닥 가방(`AWorldItemActor`)을 주울 때 재귀 순회하여 `ParentContainerID`를 부여한 1차원 배열로 펼칩니다.
- **`BuildTreeFromFastArray(const FGuid& RootInstanceID, const TArray<FInventoryItemEntry>& Entries)`:**
    - 플레이어가 가방을 바닥에 던질 때(`ThrowBackpack`), `Custody` 상태로 장비를 드랍할 때, 또는 탈출 성공 후 `UHeistSaveGame`에 영구 저장할 때 `ParentContainerID`를 역추적하여 계층형 `FItemInstanceData` 트리로 재조립합니다.