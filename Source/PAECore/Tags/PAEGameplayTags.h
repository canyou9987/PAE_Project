// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

/**
 * 프로젝트 전역 네이티브 GamePlayTag 싱글톤
 * 문자열 오타 방지 및 C++ 컴파일 타임 참조 보장
 */
struct PAECORE_API FPAEGameplayTags
{
public:
    static const FPAEGameplayTags& Get() { return GameplayTags; }
    static void InitalzieNativeTags();

    //==========================================================
    //  1.  아이템 분류 태그 (Item.*)
    //==========================================================
    FGameplayTag Item_Weapon_Primary;
    //  세컨더리를 추가할까?
    //  FGameplayTag Item_Weapon_Secondery; //  일단 주석으로만 추가해놈
    FGameplayTag Item_Weapon_Sidearm;
    FGameplayTag Item_Weapon_Melee;

    FGameplayTag Item_Gear_Headset;
    FGameplayTag Item_Gear_Helmet;
    FGameplayTag Item_Gear_BodyArmor;
    FGameplayTag Item_Gear_TacticalRig;
    FGameplayTag Item_Gear_Backpack;

    FGameplayTag Item_Part_Muzzle;
    FGameplayTag Item_Part_Optic;
    FGameplayTag Item_Part_Grip;
    FGameplayTag Item_Part_Stock;
    FGameplayTag Item_Part_Tactical;
    FGameplayTag Item_Part_Magazine;

    FGameplayTag Item_Ammo;
    FGameplayTag Item_Medical;
    FGameplayTag Item_Grenade;
    FGameplayTag Item_Tool;         //  케이블타이 등 전술 소모품
    FGameplayTag Item_Key;          //  열쇠 / 키카드
    FGameplayTag Item_Loot;         //  하이스트 전리품
    FGameplayTag Item_SupportBag;   //  배치형 의료/탄약/방탄 가방

    //==========================================================
    //  2.  아이템 분류 태그 (ArmorZone.*)
    //==========================================================
    FGameplayTag ArmorZone_Head;
    FGameplayTag ArmorZone_Nape;
    FGameplayTag ArmorZone_Ears;
    FGameplayTag ArmorZone_Face;
    FGameplayTag ArmorZone_Thorax;
    FGameplayTag ArmorZone_Stomach;
    FGameplayTag ArmorZone_Back;

    //==========================================================
    //  3.  상태이상 및 디버프 태그 (Status.*)
    //==========================================================
    FGameplayTag Status_Bleeding_Light;
    FGameplayTag Status_Bleeding_Heavy;
    FGameplayTag Status_Fracture;
    FGameplayTag Status_Pain;
    FGameplayTag Status_Stunned;        //  테이저 감전
    FGameplayTag Status_Blinded;        //  섬광탄 실명
    FGameplayTag Status_Overweight_Light;
    FGameplayTag Status_Overweight_Heavy;

    //==========================================================
    //  4.  생존 및 액션 상태 태그 (State.*)
    //==========================================================
    FGameplayTag State_Life_Normal;
    FGameplayTag State_Life_Downed;
    FGameplayTag State_Life_Custody;

    FGameplayTag State_Action_CarryingAlly;
    FGameplayTag State_Action_PackingMagazine;
    FGameplayTag State_Action_SearchingLoot;

    //==========================================================
    //  5.  월드 기믹 열쇠 및 사전계획 소켓 태그 (Key.* / Socket.*)
    //==========================================================
    FGameplayTag Key_Vault;
    FGameplayTag Key_SecurityRoom;
    FGameplayTag Key_ManagerOffice;

    FGameplayTag Socket_PrePlan_AmmoBag;
    FGameplayTag Socket_PrePlan_MedicBag;
    FGameplayTag Socket_PrePlan_ArmorBag;

private:
    static FPAEGameplayTags GameplayTags;
    bool bInitialized = false;
};
