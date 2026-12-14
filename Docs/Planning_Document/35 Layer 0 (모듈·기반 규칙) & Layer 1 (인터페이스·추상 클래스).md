# 35.Layer 0 (모듈·기반 규칙) & Layer 1 (인터페이스·추상 클래스)

> **📌 설계 요약 (Callout)**
> 
> - **타겟 엔진 및 언어:** Unreal Engine 5.5 / 100% C++ 로직 구현 (블루프린트는 에셋·메시·위젯 조립 전용)
> - **모듈 계층 구조:** `PAECore` (최하위 공통 기반) → `PAEInventory` / `PAECombat` (병렬 기능 모듈) → `PAE_Project` (최상위 게임·AI·UI 조립 모듈)
> - **의존성 원칙:** 상위 레이어는 하위 레이어를 참조할 수 있으나, **하위 레이어(`Layer 0~1`)는 상위 레이어(`Layer 2~5`)의 헤더를 절대 `#include`하지 않음** (순환 참조 원천 차단)

## Layer 0. 프로젝트 모듈, 코딩 컨벤션 및 공통 데이터 기반

```mermaid
flowchart TB
    subgraph L0 ["Layer 0 : PAECore (최하위 공통 기반 모듈)"]
        C1["PAETypes.h / PAEGameplayTags<br/>(공통 Enum · Struct · FGameplayTag)"]
        C2["6대 UInterface & 6대 Abstract Class<br/>(협업 규약 및 추상 부모 클래스)"]
        C3["UItemDataAsset & UDataTable Row<br/>(정적 마스터 데이터 정의)"]
        C4["PAELogChannels & UPAECheatManager<br/>(커스텀 로그 · 디버그 치트)"]
    end

    subgraph L1A ["Layer 2 : PAEInventory 모듈"]
        I1["FFastArraySerializer 평탄화 리스트"]
        I2["UInventoryComponent (2D 그리드 · 접기)"]
        I3["UHeistSaveGame & 창고/상점 로직"]
    end

    subgraph L1B ["Layer 2 : PAECombat 모듈"]
        B1["UHealthComponent (7부위 · 초과 데미지)"]
        B2["UWeaponComponent (약실 · 탄걸림 · EQ)"]
        B3["ABallisticProjectile & 오브젝트 풀링"]
    end

    subgraph L2 ["Layer 3~5 : PAE_Project (메인 게임 조립 모듈)"]
        M1["AHeistGameMode & AHeistGameState"]
        M2["UWaveDirectorSubsystem & 경찰/시민 AI"]
        M3["월드 액터 (문 · 드릴 · 금고 · 밴)"]
        M4["UMG 위젯 (HUD · 인벤토리 · 정산 영수증)"]
    end

    L0 --> L1A
    L0 --> L1B
    L1A --> L1B
    L0 --> L2
    L1A --> L2
    L1B --> L2
```

### 1. C++ 다중 모듈 분리 구조 (`Source/`)

협업 시 컴파일 시간을 단축하고 모듈 간 경계를 강제하기 위해 4개 모듈로 분리합니다.

| **모듈명** | **모듈 타입** | **의존 대상 (PublicDependency)** | **포함되는 핵심 요소** |
| --- | --- | --- | --- |
| **`PAECore`** | `Runtime` | `Core`, `CoreUObject`, `Engine`, `GameplayTags`, `NetCore` | 공통 타입(`PAETypes.h`), `FGameplayTag` 정의, 모든 `UInterface`, 추상 베이스 클래스, `UItemDataAsset`, 로그 카테고리 |
| **`PAEInventory`** | `Runtime` | `PAECore` | `FFastArraySerializer` 아이템 리스트, `UInventoryComponent`, 2D 그리드 연산기, `UHeistSaveGame`, 은신처 창고·상점 로직 |
| **`PAECombat`** | `Runtime` | `PAECore`, `PAEInventory`, `PhysicsCore`, `Niagara` | `UHealthComponent`(7부위), `UWeaponComponent`, `AWeaponBase` 파생 클래스, `UProjectilePoolSubsystem`, 탄도·관통 발사체 |
| **`PAE_Project`** | `Runtime` (Primary) | `PAECore`, `PAEInventory`, `PAECombat`, `EnhancedInput`, `AIModule`, `NavigationSystem`, `UMG`, `Slate`, `SlateCore` | `AHeistGameMode`, `AHeistGameState`, `UWaveDirectorSubsystem`, 플레이어/경찰/시민 캐릭터, 월드 액터, UMG 위젯 |

### 2. Layer 0 핵심 코딩 및 시스템 표준 규약

1. **커스텀 로그 및 어설션 매크로 (`PAELogChannels.h`):**
    - 카테고리 분리: `LogPAECore`, `LogPAECombat`, `LogPAEInventory`, `LogPAENet`, `LogPAEAI`
    - 방어 코드 표준: 네트워크 포인터나 데이터 테이블 조회 시 `if (!ensureMsgf(Ptr, TEXT("..."))) return;` 패턴을 통일해 크래시 대신 콜스택과 원인 로그를 즉시 출력.
2. **전역 `FGameplayTag` 네이티브 등록 (`PAEGameplayTags.h/.cpp`):**
    - 오타가 발생하기 쉬운 `FName` 비교 대신 C++ 네이티브 태그(`UE_DECLARE_GAMEPLAY_TAG_EXTERN`)로 통일.
    - **상태이상 태그:** `State.Debuff.Bleed.Light`, `State.Debuff.Bleed.Heavy`, `State.Debuff.Fracture`, `State.Buff.Painkiller`
    - **재질·피격 태그:** `Surface.Wood`, `Surface.Drywall`, `Surface.Glass`, `Surface.Metal`, `Surface.Concrete`, `Damage.Type.Ballistic`, `Damage.Type.MeleeBash`, `Damage.Type.Explosive`
    - **상호작용·상태 태그:** `Input.Mode.Normal`, `Input.Mode.Downed`, `Input.Mode.InventoryOpen`, `Input.Mode.Spectating`
3. **데이터 주도 설계 (`Data-Driven` 100%):**
    - C++ 코드 내 수치 하드코딩 `0%` 원칙에 따라 모든 밸런싱 데이터는 `UPrimaryDataAsset` 및 `UDataTable` 행 구조체(`FWeaponSpecRow`, `FAmmoBallisticRow`, `FArmorGearRow`, `FHeistContractRow`)로 정의.
4. **개발용 치트 매니저 (`UPAECheatManager`):**
    - `Exec` 콘솔 명령어 내장: `PAE_GodMode`, `PAE_InfiniteAmmo`, `PAE_TriggerLoud`, `PAE_SkipWavePhase`, `PAE_SpawnItem <ItemID> <Count>`, `PAE_ResetDownCount`.
5. **Enhanced Input 컨텍스트 우선순위 스택 (`PAEInputConfig`):**
    - `IMC_Normal` (Priority 0) → `IMC_Downed` (Priority 10, 권총·시점 제한) → `IMC_InventoryOpen` (Priority 20, UI 조작·회전) → `IMC_Spectating` (Priority 30, 팀원 관전 전환).

## Layer 1. 협업용 인터페이스(`UInterface`) 및 추상 베이스 클래스 (`PAECore`)

상위 모듈(`PAEInventory`, `PAECombat`, `PAE_Project`)이 서로의 구체 클래스를 직접 알지 못해도 통신할 수 있도록 **`PAECore` 모듈 내부에 정의하는 6대 인터페이스와 6대 추상 클래스**입니다.

```mermaid
classDiagram
direction TB

%% 6대 인터페이스
class IInteractableInterface {
<<Interface>>
+GetInteractionOptions(Interactor) TArray~FInteractionOption~
+CanInteract(Interactor, ActionID) bool
+OnInteractStart(Interactor, ActionID)
+OnInteractComplete(Interactor, ActionID)
+OnInteractCancel(Interactor, ActionID)
+GetInteractionPriority() int32
}

class IDamageableInterface {
<<Interface>>
+ApplyBallisticHit(HitContext) FBallisticHitResult
+ApplyGenericDamage(Damage, DamageType, Instigator)
}

class IInventoryOwnerInterface {
<<Interface>>
+GetInventoryComponent() UInventoryComponent*
+GetContainerDisplayName() FText
+IsContainerLockedByOther(Requestor) bool
}

class IStealthDetectableInterface {
<<Interface>>
+IsSuspiciousCurrently() bool
+GetSuspicionRateMultiplier() float
+GetDetectionTargetLocation() FVector
}

class INoiseSourceInterface {
<<Interface>>
+EmitStealthNoise(Loudness, MaxRange, NoiseTag)
}

class IPoolableActorInterface {
<<Interface>>
+OnAcquiredFromPool()
+OnReturnedToPool()
}

%% 6대 추상 클래스 및 주요 파생 클래스
class AHeistCharacterBase {
<<Abstract>>
+UHealthComponent* HealthComp
+UInventoryComponent* InventoryComp
+UWeaponComponent* WeaponComp
+ELifeState CurrentLifeState
}

class AHeistPlayerCharacter
class APoliceAICharacter
class ACivilianAICharacter

class AWeaponBase {
<<Abstract>>
+FName ItemID
+ExecuteMeleeBash()
}

class AFirearmWeaponBase {
<<Abstract>>
}
class AThrowableWeaponBase {
<<Abstract>>
}
class AMeleeWeaponBase {
<<Abstract>>
}

class AInteractableActorBase {
<<Abstract>>
+SetHighlightEnabled(bEnable)
}

class AHeistProjectileBase {
<<Abstract>>
+bool bIsServerAuthoritative
}

class UHeistActorComponentBase {
<<Abstract>>
+GetHeistCharacterOwner() AHeistCharacterBase*
+IsServerAuthority() bool
}

class UHeistUserWidgetBase {
<<Abstract>>
+BindToCharacterComponents()
}

%% 인터페이스 구현 관계
AHeistCharacterBase ..|> IDamageableInterface
AHeistCharacterBase ..|> IInventoryOwnerInterface
AHeistCharacterBase ..|> INoiseSourceInterface
AHeistPlayerCharacter ..|> IInteractableInterface
AHeistPlayerCharacter ..|> IStealthDetectableInterface
ACivilianAICharacter ..|> IInteractableInterface
ACivilianAICharacter ..|> IStealthDetectableInterface

AWeaponBase ..|> INoiseSourceInterface
AInteractableActorBase ..|> IInteractableInterface
AHeistProjectileBase ..|> IPoolableActorInterface

%% 상속 관계
AHeistPlayerCharacter --|> AHeistCharacterBase
APoliceAICharacter --|> AHeistCharacterBase
ACivilianAICharacter --|> AHeistCharacterBase

AFirearmWeaponBase --|> AWeaponBase
AThrowableWeaponBase --|> AWeaponBase
AMeleeWeaponBase --|> AWeaponBase
```

### 1. 6대 핵심 인터페이스 (`UInterface`) 명세

(※ C++ 중심 아키텍처에 맞춰 `CannotImplementInterfaceInBlueprint` 또는 순수 C++ 가상 함수로 선언해 블루프린트 내 로직 분산 방지)

| **인터페이스명** | **구현 대상 클래스** | **핵심 C++ 메서드 시그니처** | **설계 목적** |
| --- | --- | --- | --- |
| **`IInteractableInterface`** | `ADoorActor`, `AVaultDrillActor`, `ALootContainerActor`, `AWorldItemActor`, `AHeistPlayerCharacter`(다운 아군), `ACivilianAICharacter`(인질), `AExtractionSignalActor`    | • `virtual TArray<FInteractionOption> GetInteractionOptions(AActor* Interactor) const = 0;`

• `virtual bool CanInteract(AActor* Interactor, FName ActionID) const = 0;`

• `virtual void OnInteractStart(AActor* Interactor, FName ActionID) = 0;`

• `virtual void OnInteractComplete(AActor* Interactor, FName ActionID) = 0;`

• `virtual void OnInteractCancel(AActor* Interactor, FName ActionID) = 0;`

• `virtual int32 GetInteractionPriority() const = 0;` | • 옵션이 1개면 단일 프롬프트, 2개 이상이면 자동으로 휠 드롭다운 UI 출력   

• 겹치는 오브젝트(예: 문 앞의 바닥 가방) 판별을 위한 우선순위(`Priority`) 제공    |
| **`IDamageableInterface`** | `AHeistCharacterBase` (7부위), `ARiotShieldComponent` (방패), `ASecurityCameraActor`, `ADestructibleCoverActor`, `AVaultDrillActor` (근접 수리)    | • `virtual FBallisticHitResult ApplyBallisticHit(const FBallisticHitContext& HitContext) = 0;`

• `virtual void ApplyGenericDamage(float DamageAmount, FGameplayTag DamageType, AActor* Instigator) = 0;` | • 탄환의 현재 관통력·잔여 데미지·입사각을 넘기고, 대상이 관통 여부 및 감쇠된 잔여 관통력을 반환    |
| **`IInventoryOwnerInterface`** | `AHeistCharacterBase`, `ALootContainerActor`, `AWorldItemActor` (바닥 가방), `AEscapeVanActor` (트렁크)    | • `virtual UInventoryComponent* GetInventoryComponent() const = 0;`

• `virtual FText GetContainerDisplayName() const = 0;`

• `virtual bool IsContainerLockedByOther(AActor* Requestor) const = 0;` | • 바닥 가방 조준 시 `[가방 줍기]`는 `IInteractableInterface`, `[가방 열기]`는 `IInventoryOwnerInterface`의 컴포넌트를 우측 UI에 바인딩    |
| **`IStealthDetectableInterface`** | `AHeistPlayerCharacter`, `ALootContainerActor` (열린 금고), `ASecurityCameraActor` (파손 CCTV), `ACivilianAICharacter` (결박 인질), `AWorldItemActor` (드랍 가방)    | • `virtual bool IsSuspiciousCurrently() const = 0;`

• `virtual float GetSuspicionRateMultiplier() const = 0;`

• `virtual FVector GetDetectionTargetLocation() const = 0;` | • `HeistPhase == Stealth`일 때 일반 경비원(`Guard`)의 시야 센서만 이 인터페이스를 조회 (`Loud` 전환 시 및 SWAT 병과는 미조회)    |
| **`INoiseSourceInterface`** | `AWeaponBase`, `AHeistCharacterBase`, `ADoorActor` (발로 차기), `AGrenadeProjectile`    | • `virtual void EmitStealthNoise(float Loudness, float MaxRange, FGameplayTag NoiseTag) = 0;` | • 총성, 발소리, 유리 파손, 복부 신음을 표준 이벤트로 변환해 `UAISense_Hearing`에 보고    |
| **`IPoolableActorInterface`** | `ABallisticProjectile`, `AGrenadeProjectile`, `AShellCasingActor`    | • `virtual void OnAcquiredFromPool() = 0;`

• `virtual void OnReturnedToPool() = 0;` | • `UProjectilePoolSubsystem`이 액터를 파괴하지 않고 재활성화/비활성화할 때 상태 초기화 규약    |

### 2. 6대 추상 베이스 클래스 (`UCLASS(Abstract)`) 명세

직접 레벨에 배치되거나 스폰되는 것을 컴파일/에디터 단계에서 차단하고, 공통 파이프라인을 강제하는 부모 클래스들입니다.

| **추상 클래스명** | **부모 클래스** | **핵심 내장 기능 및 하위 파생 구조** |
| --- | --- | --- |
| **`AHeistCharacterBase`** | `ACharacter` | • **내장 컴포넌트 포인터:** `UHealthComponent*`, `UInventoryComponent*`, `UWeaponComponent*`   

• **구현 인터페이스:** `IDamageableInterface`, `IInventoryOwnerInterface`, `INoiseSourceInterface`   

• **파생 클래스:** `AHeistPlayerCharacter`, `APoliceAICharacter`, `ACivilianAICharacter`    |
| **`AWeaponBase`** | `AActor` | • `ItemID` 기반 정적 데이터 조회, 부착 파츠(`AttachedParts`) 메시 소켓 조립, 근접 개머리판 타격(`MeleeBash`)   

• **하위 추상 클래스 3종:** `AFirearmWeaponBase` (총기 공통 메커니즘, 세부 총종은 DA/DT로 분기), `AThrowableWeaponBase` (투척물 쿠킹), `AMeleeWeaponBase` (근접 무기)    |
| **`AInteractableActorBase`** | `AActor` | • `IInteractableInterface` 기본 구현, 외곽선 하이라이트용 `SetHighlightEnabled(bool bEnable)` (`CustomDepth` 제어), 네트워크 리플리케이션 기본 활성화    |
| **`AHeistProjectileBase`** | `AActor` | • `IPoolableActorInterface` 구현, 서버/클라이언트 역할 분리(`bIsServerAuthoritative` 플래그에 따라 서버는 메시 숨김·충돌 전용, 클라이언트는 시각 연출 전용으로 작동)    |
| **`UHeistActorComponentBase`** | `UActorComponent` | • `GetHeistCharacterOwner()` 타입 캐스팅 캐싱, `IsServerAuthority()` 헬퍼, `InitializeComponentData()` 생명주기 표준화    |
| **`UHeistUserWidgetBase`** | `UUserWidget` | • `NativeConstruct()`에서 `AHeistPlayerController` 및 핵심 컴포넌트 델리게이트 자동 바인딩/해제 헬퍼 제공    |