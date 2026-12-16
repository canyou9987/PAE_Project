// Fill out your copyright notice in the Description page of Project Settings.


#include "Tags/PAEGameplayTags.h"
#include "GamePlayTagsManager.h"
#include "Tags/PAELogChannels.h"

FPAEGameplayTags FPAEGameplayTags::GameplayTags;

void FPAEGameplayTags::InitalzieNativeTags()
{
    if (GameplayTags.bInitialized)
    {
        return;
    }

    UGameplayTagsManager& Manager = UGameplayTagsManager::Get();

    // 1. 아이템 분류
    GameplayTags.Item_Weapon_Primary            = Manager.AddNativeGameplayTag(TEXT("Item.Weapon.Primary"),         TEXT("주무기"));
    GameplayTags.Item_Weapon_Sidearm            = Manager.AddNativeGameplayTag(TEXT("Item.Weapon.Sidearm"),         TEXT("보조무기"));
    GameplayTags.Item_Weapon_Melee              = Manager.AddNativeGameplayTag(TEXT("Item.Weapon.Melee"),           TEXT("근접 무기"));

    GameplayTags.Item_Gear_Headset              = Manager.AddNativeGameplayTag(TEXT("Item.Gear.Headset"),           TEXT("전술 헤드셋"));
    GameplayTags.Item_Gear_Helmet               = Manager.AddNativeGameplayTag(TEXT("Item.Gear.Helmet"),            TEXT("헬멧"));
    GameplayTags.Item_Gear_BodyArmor            = Manager.AddNativeGameplayTag(TEXT("Item.Gear.BodyArmor"),         TEXT("방탄복"));
    GameplayTags.Item_Gear_TacticalRig          = Manager.AddNativeGameplayTag(TEXT("Item.Gear.TacticalRig"),       TEXT("전술 조끼"));
    GameplayTags.Item_Gear_Backpack             = Manager.AddNativeGameplayTag(TEXT("Item.Gear.Backpack"),          TEXT("배낭"));

    GameplayTags.Item_Part_Muzzle               = Manager.AddNativeGameplayTag(TEXT("Item.Part.Muzzle"),            TEXT("총구 부착물"));
    GameplayTags.Item_Part_Optic                = Manager.AddNativeGameplayTag(TEXT("Item.Part.Optic"),             TEXT("조준경"));
    GameplayTags.Item_Part_Grip                 = Manager.AddNativeGameplayTag(TEXT("Item.Part.Grip"),              TEXT("전방 손잡이"));
    GameplayTags.Item_Part_Stock                = Manager.AddNativeGameplayTag(TEXT("Item.Part.Stock"),             TEXT("개머리판"));
    GameplayTags.Item_Part_Tactical             = Manager.AddNativeGameplayTag(TEXT("Item.Part.Tactical"),          TEXT("전술 부착물 (손전등/레이저)"));
    GameplayTags.Item_Part_Magazine             = Manager.AddNativeGameplayTag(TEXT("Item.Part.Magazine"),          TEXT("탄창"));

    GameplayTags.Item_Ammo                      = Manager.AddNativeGameplayTag(TEXT("Item.Ammo"),                   TEXT("탄약"));
    GameplayTags.Item_Medical                   = Manager.AddNativeGameplayTag(TEXT("Item.Medical"),                TEXT("의료품"));
    GameplayTags.Item_Grenade                   = Manager.AddNativeGameplayTag(TEXT("Item.Grenade"),                TEXT("투척물"));
    GameplayTags.Item_Tool                      = Manager.AddNativeGameplayTag(TEXT("Item.Tool"),                   TEXT("전술 소모 도구 (케이블타이 등)"));
    GameplayTags.Item_Key                       = Manager.AddNativeGameplayTag(TEXT("Item.Key"),                    TEXT("열쇠 및 키카드"));
    GameplayTags.Item_Loot                      = Manager.AddNativeGameplayTag(TEXT("Item.Loot"),                   TEXT("하이스트 전리품"));
    GameplayTags.Item_SupportBag                = Manager.AddNativeGameplayTag(TEXT("Item.SupportBag"),             TEXT("배치형 지원 가방"));

    // 2. 방어구 방호 구역
    GameplayTags.ArmorZone_Head                 = Manager.AddNativeGameplayTag(TEXT("ArmorZone.Head"),              TEXT("정수리/두정부 방호"));
    GameplayTags.ArmorZone_Nape                 = Manager.AddNativeGameplayTag(TEXT("ArmorZone.Nape"),              TEXT("뒷목 방호"));
    GameplayTags.ArmorZone_Ears                 = Manager.AddNativeGameplayTag(TEXT("ArmorZone.Ears"),              TEXT("측두부/귀 방호"));
    GameplayTags.ArmorZone_Face                 = Manager.AddNativeGameplayTag(TEXT("ArmorZone.Face"),              TEXT("안면 바이저 방호"));
    GameplayTags.ArmorZone_Thorax               = Manager.AddNativeGameplayTag(TEXT("ArmorZone.Thorax"),            TEXT("흉부 방호"));
    GameplayTags.ArmorZone_Stomach              = Manager.AddNativeGameplayTag(TEXT("ArmorZone.Stomach"),           TEXT("복부 방호"));
    GameplayTags.ArmorZone_Back                 = Manager.AddNativeGameplayTag(TEXT("ArmorZone.Back"),              TEXT("등판 방호"));

    // 3. 상태이상
    GameplayTags.Status_Bleeding_Light          = Manager.AddNativeGameplayTag(TEXT("Status.Bleeding.Light"),       TEXT("경증 출혈"));
    GameplayTags.Status_Bleeding_Heavy          = Manager.AddNativeGameplayTag(TEXT("Status.Bleeding.Heavy"),       TEXT("중증 출혈"));
    GameplayTags.Status_Fracture                = Manager.AddNativeGameplayTag(TEXT("Status.Fracture"),             TEXT("골절"));
    GameplayTags.Status_Pain                    = Manager.AddNativeGameplayTag(TEXT("Status.Pain"),                 TEXT("통증 (시야 왜곡/진통제 완화)"));
    GameplayTags.Status_Stunned                 = Manager.AddNativeGameplayTag(TEXT("Status.Stunned"),              TEXT("테이저 감전 상태"));
    GameplayTags.Status_Blinded                 = Manager.AddNativeGameplayTag(TEXT("Status.Blinded"),              TEXT("섬광 실명 상태"));
    GameplayTags.Status_Overweight_Light        = Manager.AddNativeGameplayTag(TEXT("Status.Overweight.Light"),     TEXT("경량 과적"));
    GameplayTags.Status_Overweight_Heavy        = Manager.AddNativeGameplayTag(TEXT("Status.Overweight.Heavy"),     TEXT("중량 과적"));

    // 4. 생존 및 액션 상태
    GameplayTags.State_Life_Normal              = Manager.AddNativeGameplayTag(TEXT("State.Life.Normal"),           TEXT("정상 생존"));
    GameplayTags.State_Life_Downed              = Manager.AddNativeGameplayTag(TEXT("State.Life.Downed"),           TEXT("무력화 (다운/제압)"));
    GameplayTags.State_Life_Custody             = Manager.AddNativeGameplayTag(TEXT("State.Life.Custody"),          TEXT("구금 (관전 대기)"));

    GameplayTags.State_Action_CarryingAlly      = Manager.AddNativeGameplayTag(TEXT("State.Action.CarryingAlly"),   TEXT("아군 업어가기 중"));
    GameplayTags.State_Action_PackingMagazine   = Manager.AddNativeGameplayTag(TEXT("State.Action.PackingMagazine"),TEXT("수동 삽탄 중"));
    GameplayTags.State_Action_SearchingLoot     = Manager.AddNativeGameplayTag(TEXT("State.Action.SearchingLoot"),  TEXT("미확인 전리품 검색 중"));

    // 5. 열쇠 및 사전계획 소켓
    GameplayTags.Key_Vault                      = Manager.AddNativeGameplayTag(TEXT("Key.Vault"),                   TEXT("금고실 키카드"));
    GameplayTags.Key_SecurityRoom               = Manager.AddNativeGameplayTag(TEXT("Key.SecurityRoom"),            TEXT("보안실 열쇠"));
    GameplayTags.Key_ManagerOffice              = Manager.AddNativeGameplayTag(TEXT("Key.ManagerOffice"),           TEXT("지배인실 열쇠"));

    GameplayTags.Socket_PrePlan_AmmoBag         = Manager.AddNativeGameplayTag(TEXT("Socket.PrePlan.AmmoBag"),      TEXT("사전계획 탄약 가방 배치 소켓"));
    GameplayTags.Socket_PrePlan_MedicBag        = Manager.AddNativeGameplayTag(TEXT("Socket.PrePlan.MedicBag"),     TEXT("사전계획 의료 가방 배치 소켓"));
    GameplayTags.Socket_PrePlan_ArmorBag        = Manager.AddNativeGameplayTag(TEXT("Socket.PrePlan.ArmorBag"),     TEXT("사전계획 방탄 가방 배치 소켓"));

    GameplayTags.bInitialized = true;
    UE_LOG(LogPAECore, Log, TEXT("FPAEGameplayTags: 네이티브 GameplayTags 초기화 완료."));
}
