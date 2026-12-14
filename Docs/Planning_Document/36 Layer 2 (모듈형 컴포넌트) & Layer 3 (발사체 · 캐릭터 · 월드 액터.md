# 36.Layer 2 (모듈형 컴포넌트) & Layer 3 (발사체 · 캐릭터 · 월드 액터)

> **📌 설계 요약 (Callout)**
> 
> - **모듈 배치:** `PAEInventory` (`UInventoryComponent`), `PAECombat` (`UHealthComponent`, `UWeaponComponent`, `ABallisticProjectile`, `AGrenadeProjectile`), `PAE_Project` (캐릭터, 이동·상호작용·피드백 컴포넌트, 월드 액터)
> - **핵심 최적화:** ① 중첩 인벤토리 리플리케이션 문제를 막기 위한 **1차원 평탄화 `FFastArraySerializer`** ② 서버 충돌 전용 + 클라이언트 로컬 풀링 더미 탄환 분리 ③ 바닥 드랍 병합 시 상시 오버랩 대신 **드랍 순간 1회성 `SphereOverlap` 쿼리** 적용

## Layer 2. 모듈형 컴포넌트 아키텍처 (`Modular Components`)

### 1. Layer 2 컴포넌트 관계도 UML (`classDiagram`)

```mermaid
classDiagram
    direction TB

    class UHeistActorComponentBase {
        <<Abstract>>
        #TWeakObjectPtr~AHeistCharacterBase~ CachedCharacterOwner
        +GetHeistCharacterOwner() AHeistCharacterBase*
        +IsServerAuthority() bool
    }

    class UHealthComponent {
        +TArray~FBodyPartStatus~ BodyParts
        +int32 CurrentDownCount
        +EDownedCause LastDownedCause
        +FOnHealthChanged OnHealthChanged
        +ApplyPartDamage(Part, Damage, DamageType)
        +ApplyMedicalItem(ItemData)
        +ReviveFromDowned()
    }

    class UInventoryComponent {
        +FInventoryFastArray FlatItemList
        +TMap~EEquipmentSlot, FGuid~ EquippedGearMap
        +float TotalCarriedWeight
        +EOverweightTier OverweightTier
        +FOnInventoryUpdated OnInventoryUpdated
        +TryMoveOrRotateItem(InstanceID, TargetContainer, Pos, bRotate) bool
        +FindBestMagazineInRigOrPockets(WeaponID) FGuid
        +HasKeyInEntireInventory(KeyID) bool
    }

    class UWeaponComponent {
        +FGuid EquippedPrimaryID
        +FGuid EquippedSidearmID
        +FCachedWeaponStats CachedStats
        +EMalfunctionType CurrentMalfunction
        +FireWeapon()
        +ReloadFromRigOrPockets()
        +CheckMagazineApproximate() FText
        +ClearMalfunction()
    }

    class UTacticalMovementComponent {
        +EStanceMode CurrentStance
        +float CurrentLeanRatio
        +TWeakObjectPtr~AHeistPlayerCharacter~ CarriedAlly
        +SetLeanDirection(Direction)
        +StartCarryAlly(TargetAlly)
    }

    class UInteractionComponent {
        +TScriptInterface~IInteractableInterface~ FocusedTarget
        +int32 SelectedOptionIndex
        +float CurrentHoldProgress
        +ScrollDropdownOption(Delta)
        +BeginInteract()
        +CancelInteract()
    }

    class UPlayerFeedbackComponent {
        +TriggerExplosionTinnitus(Duration)
        +TriggerFlashbangAfterimage(Intensity)
        +UpdateInjuryAndPainkillerPostProcess()
    }

    UHeistActorComponentBase <|-- UHealthComponent
    UHeistActorComponentBase <|-- UInventoryComponent
    UHeistActorComponentBase <|-- UWeaponComponent
    UHeistActorComponentBase <|-- UInteractionComponent
    UHeistActorComponentBase <|-- UPlayerFeedbackComponent
    UCharacterMovementComponent <|-- UTacticalMovementComponent

    UWeaponComponent --> UInventoryComponent : 탄창·헤드셋 EQ 조회
    UTacticalMovementComponent --> UInventoryComponent : 과적 2단계 감속 조회
    UTacticalMovementComponent --> UHealthComponent : 다리 골절·진통제 조회
```

### 2. Layer 2 컴포넌트별 상세 C++ 명세

#### ① `UHealthComponent` (`PAECombat` 모듈)

- **역할:** 7부위(`Head` 단일 부위, `Thorax`, `Stomach`, `Left/RightArm`, `Left/RightLeg`) 체력, 출혈·골절 상태이상, 일반 무력화 vs 클로커 제압 분리 판정 담당.
- **핵심 멤버 및 복제:**
    - `UPROPERTY(ReplicatedUsing=OnRep_BodyParts) TArray<FBodyPartStatus> BodyParts` (7부위 배열)
    - `UPROPERTY(Replicated) int32 CurrentDownCount` (누적 다운 횟수, `3회` 도달 시 즉시 `Custody`)
    - `UPROPERTY(Replicated) EDownedCause LastDownedCause` (`BallisticOrBleeding` vs `SpecialEnemyTakedown`)
    - `FOnHealthChanged OnHealthChanged` (UI 실루엣 및 `UPlayerFeedbackComponent` 바인딩용 멀티캐스트 델리게이트)
- **핵심 로직 규칙:**
    - **손상(`0 HP`) 및 초과 데미지:** 손상된 팔·다리 피격 시 초과 데미지를 `1/N`로 분배해 잔여 부위에 전달. 일반 치료제(구급상자 등)로 손상 부위 HP 회복 가능.
    - **출혈(`Bleed`):** 여러 부위에 동시 발생 가능하며, 동일 부위 중복은 없음. 방치 타이머 만료 시 `Light → Heavy`로 악화.
    - **진통제 & 수술 키트:** 진통제는 지속시간 동안 다리·팔 손상 페널티만 일시 무시(HP 미회복), **`Surv12` 수술 키트는 `CurrentDownCount`를 `0`으로 초기화하는 전용 도구**로 동작.
    - **무력화 분기:** 일반 무력화는 전신 HP `0` 초기화 + `CurrentDownCount + 1`, 클로커 제압은 **기존 7부위 HP 보존 + `CurrentDownCount + 0`**.

#### ② `UInventoryComponent` (`PAEInventory` 모듈)

- **역할:** 7개 장착 슬롯, 2D 그리드 배치·회전·접기, 평탄화 네트워크 복제, 재귀 무게 및 과적 2단계 연산 담당.
- **핵심 멤버 및 복제:**
    - `UPROPERTY(Replicated) FInventoryFastArray FlatItemList` — **모든 아이템을 1차원 `FFastArray`에 평탄화 저장**하고, 각 원소의 `ParentContainerID`(`FGuid`)와 `ParentSlot`으로 트리 계층을 구성해 중첩 배열 리플리케이션 누락을 원천 차단.
    - `UPROPERTY(Replicated) TMap<EEquipmentSlot, FGuid> EquippedGearMap`
    - `float TotalCarriedWeight` / `EOverweightTier OverweightTier` (`Normal`, `LightOverweight`, `HeavyOverweight`)
- **핵심 로직 규칙:**
    - **가방 수납 단순화:** 빈 가방(`NestedCount == 0`)만 접어서(`bIsFolded = true`, 축소 크기) 다른 그리드에 수납 가능. 내용물이 든 가방은 중첩 수납 불가.
    - **자동 수납 및 탐색 우선순위:** 바닥 아이템 줍기(`Pick Up`) 시 **[1순위: 전술 조끼 → 2순위: 주머니 → 3순위: 배낭]** 순으로 빈칸 탐색. `R`(재장전)·`G`(수류탄)·`4~8`(퀵슬롯)은 **`TacticalRig`과 `Pockets` 내부만 탐색**.
    - **퀵슬롯 자동 승계 & 열쇠 인식:** 퀵슬롯 등록 소모품 사용 완료 시 조끼·주머니 내 동일 `ItemID` 아이템으로 자동 재바인딩. 열쇠·열쇠카드는 배낭(`Backpack`)을 포함한 플레이어 인벤토리 전체에서 자동 인식.

#### ③ `UWeaponComponent` (`PAECombat` 모듈)

- **역할:** 무기 장착, 파츠 스탯 캐싱, 격발·약실·탄걸림, 근접 벽 충돌, 전술 헤드셋 음향 연동 담당.
- **핵심 멤버:**
    - `FCachedWeaponStats CachedStats` — 파츠 장착/해제 시점에만 반동, 에르고노믹스, 무게, 총기 길이를 재계산하여 캐싱.
    - `EMalfunctionType CurrentMalfunction` (`None`, `Misfire` 불발, `FailureToEject` 탄피 끼임).
- **핵심 로직 규칙:**
    - **약실(`Chamber`) & 잔탄 확인(`Alt + T`):** 탄창 제거 상태에서도 약실 `1발` 사격 가능, 빈 약실 장전 시 노리쇠 전진 모션 재생. `Alt + T` 입력 시 사격·질주 일시 제한 후 근사 텍스트(`가득 참`, `절반 이상`, `거의 빔`, `비어 있음`) 출력.
    - **근접 벽 충돌(`Weapon Obstruction`):** 장애물 감지 시 총구를 위로 들되 사격 입력은 차단하지 않고, 총구가 향한 위쪽 방향으로 실제 탄환 발사(자해 각도 차단).
    - **전술 헤드셋 EQ 연동:** `EquippedGearMap[Headset]` 변경 델리게이트를 구독해 `SoundSubmix` 컴프레서·EQ 이펙트 체인을 실시간 온/오프.

#### ④ `UTacticalMovementComponent` / `UInteractionComponent` / `UPlayerFeedbackComponent` (`PAE_Project` 모듈)

- **`UTacticalMovementComponent`:** `UCharacterMovementComponent` 상속. `Normal` → `LightOverweight`(스태미나 회복 감소) → `HeavyOverweight`(점프 불가·이동속도 대폭 감소) 2단계 과적 페널티, 다리 골절 감속(진통제 시 무시), 아군 업어가기(`CarryAlly`) 속도·자세 제한 적용.
- **`UInteractionComponent`:** 시선 라인트레이스로 `IInteractableInterface` 감지. 옵션이 1개면 단일 프롬프트, 2개 이상이면 마우스 휠 드롭다운 UI 출력. `Hold F` 중 시점 좌우 `±70°` 제한, 소생은 진행률 보존, 페이저 응답은 도중 키를 떼면 즉시 실패(경보) 처리.
- **`UPlayerFeedbackComponent`:** 카메라 쉐이크, 중상 비네팅, 진통제 샤픈, 섬광탄 잔상 캡처(`SceneCapture`), 폭발·도탄 이명(`LowPassFilter`)을 단일 컴포넌트에서 우선순위 블렌딩.

## Layer 3. 발사체, 캐릭터 및 월드 액터 아키텍처

### 1. Layer 3 엔티티 및 액터 계층 UML (`classDiagram`)

```mermaid
classDiagram
    direction TB

    %% 발사체 계층
    class AHeistProjectileBase {
        <<Abstract>>
        +bool bIsServerAuthoritative
        +OnAcquiredFromPool()
        +OnReturnedToPool()
    }
    class ABallisticProjectile {
        +FName AmmoID
        +float RemainingPenetration
        +float RemainingDamage
        +int32 RemainingPenetrationCount
        +SweepMoveAndCheckWallbang()
    }
    class AGrenadeProjectile {
        +EGrenadeType GrenadeType
        +float RemainingFuseTime
        +bool bSpoonReleased
        +ReleaseSpoonAndStartFuse()
        +Detonate()
    }

    %% 캐릭터 계층
    class AHeistCharacterBase {
        <<Abstract>>
        +UHealthComponent* HealthComp
        +UInventoryComponent* InventoryComp
        +UWeaponComponent* WeaponComp
        +ELifeState CurrentLifeState
    }
    class AHeistPlayerCharacter {
        +USkeletalMeshComponent* Mesh1P
        +UTacticalMovementComponent* TacticalMoveComp
        +UInteractionComponent* InteractionComp
        +UPlayerFeedbackComponent* FeedbackComp
        +ThrowEquippedBackpack()
    }
    class APoliceAICharacter {
        +EPoliceUnitType UnitType
        +float RadioReportTimer
        +float PagerResponseTimer
        +DropAmmoPouchAndPrimaryWeapon()
    }
    class ACivilianAICharacter {
        +bool bIsTiedUp
        +EHostageOrderState OrderState
    }

    %% 월드 액터 계층
    class AInteractableActorBase {
        <<Abstract>>
        +SetHighlightEnabled(bEnable)
    }
    class ADoorActor {
        +EDoorLockState LockState
        +BreachDoor(BreachMethod)
    }
    class AVaultDrillActor {
        +bool bIsJammed
        +float RemainingDrillTime
        +ApplyGenericDamage(Damage, DamageType, Instigator)
    }
    class ALootContainerActor {
        +UInventoryComponent* ContainerInventory
        +TWeakObjectPtr~AHeistPlayerCharacter~ CurrentViewer
        +UpdateLootSearch(DeltaTime)
    }
    class AWorldItemActor {
        +FItemInstanceData ItemData
        +TryMergeWithNearbyWorldItems()
    }
    class AEscapeVanActor {
        +UInventoryComponent* TrunkInventory
        +float WaitRemainingTime
        +float ExtractionCountdown
    }

    AHeistProjectileBase <|-- ABallisticProjectile
    AHeistProjectileBase <|-- AGrenadeProjectile

    AHeistCharacterBase <|-- AHeistPlayerCharacter
    AHeistCharacterBase <|-- APoliceAICharacter
    AHeistCharacterBase <|-- ACivilianAICharacter

    AInteractableActorBase <|-- ADoorActor
    AInteractableActorBase <|-- AVaultDrillActor
    AInteractableActorBase <|-- ALootContainerActor
    AInteractableActorBase <|-- AWorldItemActor
    AInteractableActorBase <|-- AEscapeVanActor
```

### 2. Layer 3 주요 클래스별 핵심 구현 명세

#### A. 발사체 시스템 (`PAECombat`)

- **`ABallisticProjectile` (실탄):**
    - **네트워크 이원화:** 서버 인스턴스는 메시 없이 `Tick`마다 이전 위치→현재 위치 간 **`SweepSingleByChannel` 이동**(고속 탄환 터널링 방지) 및 판정만 수행하고, 클라이언트는 사격 RPC를 받아 로컬 풀링된 시각 전용 더미 탄환을 발사.
    - **역방향 트레이스 벽 관통(`Wallbang`):** 장애물 피격 시 반대편에서 역방향 라인트레이스를 쏴 벽 두께(`Thickness`)를 산출하고, `UPhysicalMaterial` 재질 계수 × 두께만큼 `RemainingPenetration`과 `RemainingDamage`를 차감. `RemainingPenetrationCount` 한도 내에서 관통 지속.
- **`AGrenadeProjectile` (투척물):**
    - 안전손잡이 해제(`bSpoonReleased = true`) 이후에는 무기 교체 등 어떤 취소 입력이 들어와도 수납되지 않고 현 위치 바닥에 투하.
    - 파편탄은 구형 라인트레이스 다발, 연막탄은 `Visibility` 채널 차단 스피어 콜리전, 섬광탄은 시선 각도 판정 후 `UPlayerFeedbackComponent` 잔상 호출.

#### B. 캐릭터 시스템 (`PAE_Project`)

- **`AHeistPlayerCharacter`:**
    - 1인칭 팔 메시(`Mesh1P`, `OnlyOwnerSee`)와 3인칭 전신 메시(`Mesh3P`, `OwnerNoSee`) 분리.
    - `Z`키 더블 클릭 시 착용 중인 배낭을 전방으로 물리 투척(`ThrowEquippedBackpack`). 바닥 장비 조준 시 이미 해당 슬롯을 착용 중이면 `[파밍하기]`가 기본 액션으로 동작하고, 교체는 드롭다운 메뉴로 제공.
- **`APoliceAICharacter` (9개 정식 병과):**
    - 일반 경비원(잠입 전용, `IStealthDetectableInterface` 및 `10초` 페이저 응답 타이머 활성), 경량/중형 SWAT, 방패병(전면 방패 내구도 + 분대 엄호 AI 동반), 테이저(감전 이동불가·오발 유발), 클로커(사살 전까지 핀다운 구타 유지), 불도저(2겹 안면 바이저 내구도), 저격수(붉은 레이저 1.5~2초 예고 후 사격), **의무병(`Medic`, 부상 경찰 HP 회복 전용, 0 HP 부활 불가)**.
    - **사망 드랍 최적화:** 개별 인벤토리 대신 **탄약 파우치 + 낮은 내구도의 주무기 1정만 바닥에 드랍**하여 메모리 부하를 방지하고 빈털터리 유저의 노획 수단 제공.
- **`ACivilianAICharacter`:**
    - 결박 후 조준 시 드롭다운 메뉴(`[따라오게 하기] / [제자리 앉히기] / [직접 끌고 가기]`) 및 원거리 `F` 단타 호출 지원.

#### C. 월드 액터 시스템 (`PAE_Project`)

- **`ADoorActor`:** 열기/닫기, 엿보기, 발로 차기, 락픽, C4 폭파 및 경첩·자물쇠 사격 파괴 지원.
- **`AVaultDrillActor`:** `IInteractableInterface`(`Hold F` 수리)와 `IDamageableInterface`를 동시 구현하여 **고장 시 근접 개머리판 타격(`MeleeBash`)으로도 확률/다단 타격 수리 가능**.
- **`ALootContainerActor`:** `CurrentViewer` 단일 잠금(열람자 다운·이탈 시 서버가 자동 잠금 해제) 및 `bIsIdentified` 세션 전체 동기화.
- **`AWorldItemActor`:** 바닥에 드랍되는 순간 서버가 1회성 `SphereOverlapActors`로 반경 내 동일 `ItemID` 스택을 찾아 자동 병합(상시 오버랩 콜리전 미사용).

### 3. Layer 2 ~ Layer 3 개발 체크리스트

- [ ]  **Step 1 (`PAEInventory`):** `FInventoryFastArray` 평탄화 구조체 및 `UInventoryComponent` 2D 그리드·접기·재귀 무게 구현
- [ ]  **Step 2 (`PAECombat`):** `UHealthComponent` 7부위 피격·출혈·일반/클로커 무력화 분리, `ABallisticProjectile` 역방향 트레이스 관통 및 `UWeaponComponent` 구현
- [ ]  **Step 3 (`PAE_Project` 캐릭터·월드):** `AHeistPlayerCharacter` 1·3인칭 및 이동·상호작용 컴포넌트, `ADoorActor`·`AVaultDrillActor`·`ALootContainerActor`·`AWorldItemActor` 구현