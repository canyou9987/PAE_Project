// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PAETypes.generated.h"

//============================================================
//  1.  인벤토리,장비,부착물 열거형
//============================================================

/** 캐릭터 장착 슬룻 8종 (근접 무기 포함)*/
UENUM(BlueprintType)
enum class EEquipmentSlot : uint8
{
    None            UMETA(DisplayName = "None"),
    Headset         UMETA(DisplayName = "전술 헤드셋"),
    Helmet          UMETA(DisplayName = "헬맷"),
    BodyArmor       UMETA(DisplayName = "방탄복"),
    TacticalRig     UMETA(DisplayName = "전술 조끼"),
    PrimaryWeapon   UMETA(DisplayName = "주무기"),
    Sidearm         UMETA(DisplayName = "보조무기 (권총)"),
    MeleeWeapon     UMETA(DisplayName = "근접 무기"),
    BackPack        UMETA(DisplayName = "배낭")
};

/** FInventoryItemEntry 최상위/중첩 위치 식별자 */
UENUM(BlueprintType)
enum class EInventoryLocationType : uint8
{
    None                    UMETA(DisplayName = "None"),
    EquippedSlot            UMETA(DisplayName = "장착 슬롯 (EquippedGearMap)"),
    Pockets                 UMETA(DisplayName = "주머니 (1x4 기본 그리드)"),
    NestedContainer         UMETA(DisplayName = "하위 컨테이너 내부 (조끼/배낭)"),
    WorldContainer          UMETA(DisplayName = "월드 컨테이너/트렁크 루트")
};

/** 총기 부착물 파츠 소켓 종류 */
UENUM(BlueprintType)
enum class EPartSlot : uint8
{
    None            UMETA(DisplayName = "None"),
    Muzzle          UMETA(DisplayName = "총구 (소염기/소음기)"),
    Optic           UMETA(DisplayName = "조준경 (무배율/고배율)"),
    Grip            UMETA(DisplayName = "전방 손잡이"),
    Stock           UMETA(DisplayName = "개머리판"),
    Tactical        UMETA(DisplayName = "전술 부착물 (손전등/레이저)"),
    Magazine        UMETA(DisplayName = "탄창")
};

/** 상인 수리 등급 (일반 현장 수리 vs 정밀 공방 수리) */
UENUM(BlueprintType)
enum class ERepairMerchantTier : uint8
{
    Standard        UMETA(DisplayName = "일반 현장 수리 (저렴/최대 내구도 손실 큼)"),
    Premium         UMETA(DisplayName = "정밀 공방 수리 (고가/최대 내구도 손실 최소)")
};

//============================================================
//  2.  캐릭터 건강,생존,과적 열거형
//============================================================

/** 7부위 독립 체력 판정 구역 */
UENUM(BlueprintType)
enum class EBodyPart : uint8
{
    Head            UMETA(DisplayName = "머리 (치명)"),
    Thorax          UMETA(DisplayName = "흉부 (치명)"),
    Stomach         UMETA(DisplayName = "복부"),
    LeftArm         UMETA(DisplayName = "왼팔"),
    RightArm        UMETA(DisplayName = "오른팔"),
    LeftLeg         UMETA(DisplayName = "왼다리"),
    RightLeg        UMETA(DisplayName = "오른다리")
};

/** 부위별 출혈 단계 */
UENUM(BlueprintType)
enum class EBleedState : uint8
{
    None             UMETA(DisplayName = "출혈없음"),
    Light            UMETA(DisplayName = "경증 출혈"),
    Heavy            UMETA(DisplayName = "중증 출혈")
};

/** 플레이어 생존 상태 머신 */
UENUM(BlueprintType)
enum class ELifeState : uint8
{
    Normal          UMETA(DisplayName = "정상 생존"),
    Downed          UMETA(DisplayName = "무력화 (다운/제압)"),
    Custody         UMETA(DisplayName = "구금 (관전 대기)")
};

/** 무력화(Downed) 진입 원인 구분 (일반 다운 vs 클로커 제압)*/
UENUM(BlueprintType)
enum class EDownedCause : uint8
{
    None                            UMETA(DisplayName = "None"),
    BallisticOrBleeding             UMETA(DisplayName = "총상/출혈 일반 무력화"),
    SpecialEnemyTakedown            UMETA(DisplayName = "클로커 특수 제압 (다운횟수 미증가)")
};

/** 소지 중량 비율에 따른 과적 단계 */
UENUM(BlueprintType)
enum class EOverWeightTier : uint8
{
    Normal               UMETA(DisplayName = "정상 중량"),
    LightOverweight      UMETA(DisplayName = "경량 과적 (스테미나 회복 감소)"),
    HeavyOverweight      UMETA(DisplayName = "중량 과적 (점프 불가,이동 대폭 감소)")
};

//============================================================
//  3.  전투,무기,탄도,방탄 열거형
//============================================================

/** 총기 조정간 사격 모드 */
UENUM(BlueprintType)
enum class EFireMode : uint8
{
    Semi         UMETA(DisplayName = "단발"),
    Burst        UMETA(DisplayName = "점사"),
    Auto         UMETA(DisplayName = "연발")
};

/** 총기 기능 고장 (탄걸림) 유형 */
UENUM(BlueprintType)
enum class EMalfunctionType : uint8
{
    None                  UMETA(DisplayName = "정상"),
    Misfire               UMETA(DisplayName = "불발 (뇌관 타격 실패)"),
    FailureToEject        UMETA(DisplayName = "탄피 배출 불량 (잼)")
};

/** 발사체 방탄/도탄 판정 결과 */
UENUM(BlueprintType)
enum class EHitResultType : uint8
{
    FleshHit                UMETA(DisplayName = "맨살 명중"),
    Penetrated              UMETA(DisplayName = "방탄 관통"),
    Blocked                 UMETA(DisplayName = "방탄 방어 (둔기 충격)"),
    Ricochet                UMETA(DisplayName = "도탄 (입사각 60도 이상)")
};

/** 투척 수류탄 유형 */
UENUM(BlueprintType)
enum class EGrenadeType : uint8
{
    Frag                       UMETA(DisplayName = "파편 수류탄"),
    Smoke                      UMETA(DisplayName = "연막탄"),
    Flashbang                  UMETA(DisplayName = "섬광탄")
};

/** 방탄복 및 방탄판 재질 (재질별 파괴도 계수 결정) */
UENUM(BlueprintType)
enum class EArmorMaterial : uint8
{
    Aramid                      UMETA(DisplayName = "아라미드 (파괴도 낮음)"),
    UHMWPE                      UMETA(DisplayName = "고분자 폴리에틸렌"),
    Titanium                    UMETA(DisplayName = "티타늄"),
    Steel                       UMETA(DisplayName = "방탄강"),
    Ceramic                     UMETA(DisplayName = "세라믹 (파괴도 높음)")
};

//============================================================
//  4.  AI,하이스트 세션,월드 기믹 열거형
//============================================================

/** 경찰 및 경비 AI 9종 병과 */
UENUM(BlueprintType)
enum class EPoliceUnitType : uint8
{
    Guard                       UMETA(DisplayName = "일반 경비원 (잠입)"),
    LightSWAT                   UMETA(DisplayName = "경량 SWAT"),
    HeavySWAT                   UMETA(DisplayName = "중형 SWAT"),
    Shield                      UMETA(DisplayName = "방패병"),
    Taser                       UMETA(DisplayName = "테이저"),
    Cloaker                     UMETA(DisplayName = "클로커"),
    Bulldozer                   UMETA(DisplayName = "중장갑병 (불도저)"),
    Sniper                      UMETA(DisplayName = "저격수"),
    Medic                       UMETA(DisplayName = "의무병")
};

/** 하이스트 전체 작전 페이즈 */
UENUM(BlueprintType)
enum class EHeistPhase : uint8
{
    Planning                    UMETA(DisplayName = "브리핑/사전계획"),
    Stealth                     UMETA(DisplayName = "잡입 페이즈"),
    Loud                        UMETA(DisplayName = "교전 페이즈 (경보 발동)"),
    Extracted                   UMETA(DisplayName = "탈출 성공"),
    Failed                      UMETA(DisplayName = "작전 실패")
};

/** 경찰 웨이브 디렉터 4단계 공세 상태 */
UENUM(BlueprintType)
enum class EWaveState : uint8
{
    Inactive                UMETA(DisplayName = "비활성 (잠입 중)"),
    BuildUp                 UMETA(DisplayName = "진입 대기 (15s)"),
    Assault                 UMETA(DisplayName = "경찰 공세 중"),
    Fade                    UMETA(DisplayName = "공세 후퇴 (10s)"),
    Break                   UMETA(DisplayName = "공세 후퇴 (10s)")
};


/** 탈출 밴 생명주기 상태 */
UENUM(BlueprintType)
enum class EEscapeVanState : uint8
{
    Hidden                      UMETA(DisplayName = "미호출 대기"),
    Arriving                    UMETA(DisplayName = "도착 이동 중 (30s)"),
    Waiting                     UMETA(DisplayName = "트렁크 개방 및 탑승 대기"),
    Retreating                  UMETA(DisplayName = "대기 초과 일시 후퇴"),
    Cooldown                    UMETA(DisplayName = "재호출 쿨타임 (40s)")
};

/** 문 개방 상태 */
UENUM(BlueprintType)
enum class EDoorOpenState : uint8
{
    Closed                    UMETA(DisplayName = "닫힘"),
    Open                      UMETA(DisplayName = "열림"),
    Peeking                   UMETA(DisplayName = "살짝 엿보기"),
    Breached                  UMETA(DisplayName = "강제 파괴 개방")
};

/** 문 잠금 및 돌파 유행 */
UENUM(BlueprintType)
enum class EDoorLockType : uint8
{
    Unlocked                  UMETA(DisplayName = "잠금 없음"),
    KeyRequired                  UMETA(DisplayName = "열쇠/키카드 필요"),
    Lockpickable                  UMETA(DisplayName = "락픽/산탄총 파괴 가능"),
    Drillable                  UMETA(DisplayName = "금고 드릴 필요"),
    C4Required                  UMETA(DisplayName = "C4 폭파 전용")
};

//============================================================
//  5.  프로젝트 공용 기본 구조체
//============================================================


/** 2D 인벤토리 그리드 좌표 및 크기 헬퍼 구조체*/
USTRUCT(BlueprintType)
struct PAECORE_API FGridCoordinate
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
    int32 X = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
    int32 Y = 0;

    FGridCoordinate() = default;
    FGridCoordinate(int32 InX, int32 InY): X(InX), Y(InY) {}

    bool operator==(const FGridCoordinate& Other) const
    {
        return X == Other.X && Y == Other.Y;
    }

    bool operator!=(const FGridCoordinate& Other) const
    {
        return !(*this == Other);
    }
};

/** 하위 컨테이너 내부 구획 사양 (조끼의 1x2,2x2 구획 정의용)*/
USTRUCT(BlueprintType)
struct PAECORE_API FContainerSlotSpec
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Container")
    int32 GridWidth = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Container")
    int32 GridHeight = 1;

};
