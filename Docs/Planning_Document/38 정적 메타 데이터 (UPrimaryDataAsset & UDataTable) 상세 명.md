# 38.정적 메타 데이터 (UPrimaryDataAsset & UDataTable) 상세 명세서

> **📌 설계 요약 (Callout)**
> 
> - **설계 원칙:** `PAECore` 모듈(`PAEDataTypes.h`)에 정의되는 읽기 전용(Read-Only) 정적 데이터 스키마
> - **하이브리드 구조:** ① 에디터 에셋 번들 로딩과 아이콘·메시 참조가 편리한 `UItemDataAsset` (`UPrimaryDataAsset`)을 모든 아이템의 최상위 마스터로 두고 ② 카테고리별 세부 수치(총기·파츠·탄약·방어구·의료품)는 엑셀/CSV 임포트와 일괄 밸런싱이 쉬운 `UDataTable` (`FTableRowBase`)로 분리 연결
> - **하드코딩 0% 보장:** 탄도 관통 저항치, 병과별 스폰 예산, 수리 내구도 손실률, 사운드 차폐 주파수까지 전부 테이블 행(Row)으로 제어

### 1. DA & DT 데이터 참조 구조 UML (`classDiagram`)

```mermaid
classDiagram
    direction TB

    class UItemDataAsset {
        <<PrimaryDataAsset>>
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

    class FWeaponSpecRow {
        <<TableRowBase>>
        +TArray~EFireMode~ SupportedFireModes
        +float RPM
        +float MuzzleVelocity
        +float BaseErgonomics
        +FVector2D BaseRecoil
        +float WeaponLength
        +TArray~EPartSlot~ AvailablePartSlots
        +TArray~FName~ CompatibleMagazineIDs
        +float BaseMalfunctionChance
    }

    class FWeaponPartSpecRow {
        <<TableRowBase>>
        +EPartSlot TargetSlot
        +float ErgonomicsDelta
        +float RecoilMultiplier
        +float WeightDelta
        +float LengthDelta
        +float NoiseRangeMultiplier
        +float OpticMagnification
        +TSoftObjectPtr~UStaticMesh~ PartMesh
    }

    class FAmmoBallisticRow {
        <<TableRowBase>>
        +FGameplayTag CaliberTag
        +float FleshDamage
        +float PenetrationPower
        +float ArmorDamageRatio
        +float BluntThroughput
        +float RicochetAngleThreshold
        +float BleedChance
        +float FractureChance
    }

    class FArmorAndContainerRow {
        <<TableRowBase>>
        +int32 ArmorClass
        +float MaxDurability
        +EArmorMaterial MaterialType
        +TArray~EBodyPart~ ProtectedParts
        +float MoveSpeedPenaltyRatio
        +FIntPoint InnerGridSize
        +bool bAllowQuickSlotUse
    }

    class FMedicalItemRow {
        <<TableRowBase>>
        +int32 MaxResourcePoints
        +float UseDuration
        +float UseMoveSpeedMultiplier
        +float HealAmount
        +bool bCuresLightBleed
        +bool bCuresHeavyBleed
        +bool bCuresFracture
        +float PainkillerDuration
        +bool bResetsDownCount
    }

    class FPoliceUnitSpecRow {
        <<TableRowBase>>
        +EPoliceUnitType UnitType
        +int32 SpawnBudgetCost
        +TMap~EBodyPart, float~ PartMaxHPMap
        +FName DefaultWeaponID
        +FName DefaultArmorID
        +float RiotShieldDurability
        +float VisorLayer1Durability
        +float VisorLayer2Durability
    }

    class FSurfaceBallisticRow {
        <<TableRowBase>>
        +FGameplayTag SurfaceTag
        +float PenetrationCostPerCm
        +float DamageRetentionPerCm
        +float RicochetChanceMultiplier
        +float OcclusionLowPassFreq
        +float FootstepVolumeMultiplier
    }

    class FHeistContractRow {
        <<TableRowBase>>
        +TSoftObjectPtr~UWorld~ LevelAsset
        +int64 RequiredLootValue
        +int32 MaxPagerResponses
        +float BaseWaveBudget
        +float EscapeVanWaitTime
        +float EscapeVanCooldown
        +int64 CivilianKillPenalty
    }

    UItemDataAsset --> FWeaponSpecRow : DetailSpecRowHandle (총기)
    UItemDataAsset --> FWeaponPartSpecRow : DetailSpecRowHandle (파츠)
    UItemDataAsset --> FAmmoBallisticRow : DetailSpecRowHandle (탄약)
    UItemDataAsset --> FArmorAndContainerRow : DetailSpecRowHandle (방어구·가방)
    UItemDataAsset --> FMedicalItemRow : DetailSpecRowHandle (의료품)
```

### 2. 최상위 마스터 에셋: `UItemDataAsset` (`UPrimaryDataAsset`)

모든 인벤토리 아이템(총기, 파츠, 탄창, 탄약, 방탄복, 헬멧, 헤드셋, 가방, 의료품, 전리품, 열쇠)이 공통으로 가지는 메타 데이터입니다.

| **C++ 필드 타입 및 변수명** | **에디터 노출 및 설명** | **활용 시스템** |
| --- | --- | --- |
| `FName ItemID` | 아이템 고유 키 (예: `WPN_M4A1`, `MED_Surv12`, `LOOT_GoldBar`) | 세이브 파일(`FItemInstanceData`), 상점, 스폰 테이블 |
| `FText DisplayName` / `FText Description` | 다국어 지원 아이템 이름 및 상세 설명 | `WBP_ItemInspect`, 툴팁 |
| `FGameplayTag CategoryTag` | `Item.Weapon`, `Item.Part`, `Item.Ammo`, `Item.Gear`, `Item.Medical`, `Item.Loot`, `Item.Key` | 인벤토리 필터, 상점 일괄 판매, 열쇠 자동 인식 |
| `FIntPoint BaseGridSize` | 기본 2D 격자 점유 크기 (예: 소총 `5x2`, 금괴 `2x2`) | `UInventoryComponent::CanPlaceItemAt` |
| `FIntPoint FoldedGridSize` | 빈 가방(`NestedItems == 0`) 접기 시 축소 크기 (예: `4x4 → 2x2`) | `bIsFolded` 판정 |
| `int32 MaxStackCount` | 최대 중첩 수량 (탄약 `60`, 현금 `50000`, 일반 장비 `1`) | 스택 병합(`Stack`) 및 분할(`Ctrl+Drag`) |
| `float BaseWeight` | 개당 기본 무게 (`kg`) | 재귀 총 중량 및 과적 2단계 판정 |
| `int64 BaseBuyPrice` / `int64 BaseSellPrice` | 상점 구매가 및 기본 판매가 (내구도 비율 곱연산 적용) | 상점 거래, 3단계 최종 정산 영수증 |
| `float IdentifyDuration` | 미확인(`bIsIdentified == false`) 상태에서 검색 완료까지 걸리는 시간(초) | `LootSearch` 순차/우선 검색 타이머 |
| `TSoftObjectPtr<UTexture2D> StaticIcon` | 비무기 아이템용 정적 2D 아이콘 (무기는 `AItemInspectStudio` 동적 캡처 사용) | 2D 그리드 슬롯 렌더링 |
| `TSoftObjectPtr<UStaticMesh> WorldMesh` | 바닥 드랍(`AWorldItemActor`) 및 3D 상세 검사(`WBP_ItemInspect`)용 메시 | 월드 드랍 물리, 3D 프리뷰 스튜디오 |
| `FDataTableRowHandle DetailSpecRowHandle` | 카테고리별 세부 스펙 테이블(`DT_WeaponSpecs` 등)의 특정 행(Row) 포인터 | 데이터 하드코딩 방지 및 타입 안전 조회 |

### 3. 8대 `UDataTable` 행 구조체 (`FTableRowBase`) 상세 필드 명세

기획자가 엑셀/CSV 또는 언리얼 데이터 테이블 에디터에서 직접 수치를 조정할 수 있도록 분리한 8개 구조체입니다.

#### ① `FWeaponSpecRow` (`DT_WeaponSpecs` — 총기 스펙)

- `TArray<EFireMode> SupportedFireModes`: 지원 발사 모드 (`Semi`, `Burst`, `Auto`)
- `float RPM`: 분당 발사수 (발사 간격 `60.0f / RPM` 자동 산출)
- `float MuzzleVelocity`: 기본 총구 속도 (`cm/s`, 예: `88000.0f` = `880m/s`)
- `float BaseErgonomics`: 기본 에르고노믹스 (`0 ~ 100`, 정조준 `ADS` 및 `Sprint-to-Fire` 속도 결정)
- `FVector2D BaseRecoil`: 기본 수직(`X`) / 수평(`Y`) 반동 계수
- `float WeaponLength`: 기본 총기 길이 (`cm`, 근접 벽 충돌 `Weapon Obstruction` 트레이스 거리)
- `TArray<EPartSlot> AvailablePartSlots`: 장착 가능한 파츠 슬롯 목록 (`Muzzle`, `Optic`, `Grip`, `Stock`, `Tactical`, `Magazine`)
- `TArray<FName> CompatibleMagazineIDs`: 호환되는 탄창 `ItemID` 목록 (`R`키 재장전 시 조끼·주머니 탐색 기준)
- `float BaseMalfunctionChance`: 내구도 하락에 따른 불발(`Misfire`) 및 탄피 끼임(`FailureToEject`) 기본 확률 계수

#### ② `FWeaponPartSpecRow` (`DT_WeaponPartSpecs` — 총기 부착 파츠)

- `EPartSlot TargetSlot`: 장착되는 소켓 슬롯 (`Muzzle`, `Optic`, `Grip`, `Stock`, `Magazine` 등)
- `float ErgonomicsDelta`: 에르고노믹스 증감치 (예: `-12.0f`, `+8.0f`)
- `float RecoilMultiplier`: 반동 보정 배율 (예: 소염기/손잡이 장착 시 `0.85f`)
- `float WeightDelta` / `float LengthDelta`: 파츠 장착 시 추가되는 무게(`kg`)와 총기 길이(`cm`, 소음기 장착 시 벽 충돌 범위 증가)
- `float NoiseRangeMultiplier`: 총성 AI 청각 감지 반경 배율 (소음기 장착 시 `0.25f`로 축소)
- `float OpticMagnification`: 조준경 배율 (`1.0f` 무배율, `4.0f` 이상 시 `SceneCapture2D` PiP 렌더타겟 활성화)
- `int32 MagazineCapacity`: 탄창 파츠일 경우 최대 삽탄 수량 (예: `30`, `60`)
- `TSoftObjectPtr<UStaticMesh> PartMesh`: 총기 본체 소켓에 조립될 파츠 3D 메시

#### ③ `FAmmoBallisticRow` (`DT_AmmoBallistics` — 탄약 탄도·관통)

- `FGameplayTag CaliberTag`: 탄약 구경 태그 (`Caliber.556x45`, `Caliber.762x39`, `Caliber.9x19` 등)
- `float FleshDamage`: 맨살·관통 후 살상 기본 데미지
- `float PenetrationPower`: 방탄복 및 벽 관통력 수치 (예: `10 ~ 65`)
- `float ArmorDamageRatio`: 방탄복 내구도를 깎는 효율 비율 (`0.3 ~ 0.9`)
- `float BluntThroughput`: 방탄복에 막혔을 때(비관통) 방호구 너머로 전달되는 둔기 충격량 비율
- `float RicochetAngleThreshold` / `float BaseRicochetChance`: 도탄 발생 입사각 임계치(기본 `60°`) 및 기본 도탄 확률
- `float BleedChance` / `float FractureChance`: 피격 부위 출혈(`Light`/`Heavy`) 및 골절 유발 확률

#### ④ `FArmorAndContainerRow` (`DT_ArmorAndContainer` — 방어구·전술조끼·배낭·헤드셋)

- `int32 ArmorClass`: 방호 등급 (`1 ~ 6` 클래스, 방탄복·헬멧 전용)
- `float MaxDurability`: 최대 방탄 내구도
- `EArmorMaterial MaterialType`: 방탄 재질 (`Aramid`, `UHMWPE`, `Steel`, `Ceramic` — 수리 시 최대 내구도 영구 차감률 결정)
- `TArray<EBodyPart> ProtectedParts`: 방호 부위 목록 (`Thorax`, `Stomach`, `Head` 등)
- `float MoveSpeedPenaltyRatio` / `float ErgoPenalty`: 중장갑 착용 시 이동속도·에르고노믹스 페널티
- `FIntPoint InnerGridSize`: 전술 조끼(`TacticalRig`) 및 배낭(`Backpack`)의 내부 2D 그리드 크기
- `bool bAllowQuickSlotUse`: 내부 아이템의 `R`키 재장전·`G`키 수류탄·`4~8` 퀵슬롯 사용 허용 여부 (`TacticalRig`=`true`, `Backpack`=`false`)
- `bool bHasTacticalHeadsetEQ`: 헤드셋 장비일 경우 `SoundSubmix` 컴프레서·EQ 필터 활성화 여부

#### ⑤ `FMedicalItemRow` (`DT_MedicalItems` — 의료품·주사기·수술키트)

- `int32 MaxResourcePoints`: 총 사용 가능 횟수 또는 내구도 포인트 (붕대 `2`, 구급상자 `400`, 수술키트 `5`)
- `float UseDuration`: 처치 소요 시간 (주사기 `1.5s`, 붕대/부목 `3.0s`, 구급상자 `4.5s`, 수술키트 `8.0s`)
- `float UseMoveSpeedMultiplier`: 사용 중 이동 속도 배율 (주사기 `1.0f`, 일반 의료품 `0.4f`)
- `float HealAmount`: 1회 사용 시 부위 HP 회복량 (손상된 `0 HP` 부위도 치료 가능)
- `bool bCuresLightBleed` / `bool bCuresHeavyBleed` / `bool bCuresFracture`: 상태이상 치료 가능 여부
- `float PainkillerDuration`: 진통제 버프 지속 시간(초) — 지속 중 다리·팔 손상 패널티 무시
- `bool bResetsDownCount`: `Surv12` 수술 키트 전용 플래그 — 사용 완료 시 `CurrentDownCount`를 `0`으로 초기화

#### ⑥ `FPoliceUnitSpecRow` (`DT_PoliceUnitSpecs` — 경찰 AI 9종 스펙)

- `EPoliceUnitType UnitType`: 병과 구분 (`Guard`, `LightSWAT`, `HeavySWAT`, `Shield`, `Taser`, `Cloaker`, `Bulldozer`, `Sniper`, `Medic`)
- `int32 SpawnBudgetCost`: `UWaveDirectorSubsystem` 스폰 예산 차감 비용
- `TMap<EBodyPart, float> PartMaxHPMap`: 병과별 7부위 체력 세팅 (불도저는 일반 병과 대비 높은 체력 설정)
- `FName DefaultWeaponID` / `FName DefaultArmorID`: 기본 무장 총기 및 방어구 `ItemID` (사망 시 낮은 내구도로 주무기 1정 드랍)
- `float RiotShieldDurability`: 방패병(`Shield`) 전면 방탄 방패 내구도 (`0` 도달 시 방패 파괴)
- `float VisorLayer1Durability` / `float VisorLayer2Durability`: 불도저(`Bulldozer`) 안면 1단계 외장 바이저 및 2단계 방탄 유리 내구도
- `float HealAllyAmountPerSec`: 의무병(`Medic`)의 주변 부상 경찰 AI 치료 속도

#### ⑦ `FSurfaceBallisticRow` (`DT_SurfaceBallistics` — 재질별 탄도 관통·음향 차폐)

- `FGameplayTag SurfaceTag`: `UPhysicalMaterial`에 매핑된 표면 재질 태그 (`Surface.Wood`, `Surface.Metal`, `Surface.Concrete` 등)
- `float PenetrationCostPerCm`: 역방향 트레이스로 측정된 **벽 두께 `1cm`당 차감되는 탄환 관통력** (나무 탁자와 두꺼운 원목 기둥을 물리 두께로 구분)
- `float DamageRetentionPerCm`: 관통 시 `1cm`당 유지되는 데미지 비율 (`0.0 ~ 1.0`)
- `float OcclusionLowPassFreq`: 커스텀 라인트레이스 사운드 차폐 시 해당 재질 벽 `1겹`당 적용되는 `LowPassFilter` 주파수 감쇠치(`Hz`)
- `float FootstepVolumeMultiplier`: 해당 바닥 재질 위를 걸을 때 발생하는 발소리 볼륨 배율

#### ⑧ `FHeistContractRow` (`DT_HeistContracts` — 하이스트 계약·맵 설정)

- `FText ContractName` / `TSoftObjectPtr<UWorld> LevelAsset`: 하이스트 작전명 및 로드할 레벨 에셋
- `int64 RequiredLootValue`: 미션 성공 판정을 위한 탈출 밴 트렁크 최소 전리품 금액
- `int32 MaxPagerResponses`: 잠입(`Stealth`) 중 허용되는 경비원 페이저 최대 응답 한도 (기본 `4회`)
- `float BaseWaveBudget` / `float WaveDifficultyScale`: 웨이브 디렉터 초기 병력 예산 및 `WaveIndex`별 증가 배율
- `float EscapeVanWaitTime` / `float EscapeVanCooldown`: 탈출 밴 대기 제한 시간(`60~90s`) 및 후퇴 시 재호출 쿨타임(`40s`)
- `int64 CivilianKillPenalty`: 비무장 시민 1명 사살 시 정산 보상에서 차감되는 페널티 금액