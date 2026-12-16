// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

/**
 *  PAE_Project 전용 디버깅 로그 카테고리
 *  하드코딩 및 예외 추적 시 모듈/도메인별 필터링 용도로 사용
 */
PAECORE_API DECLARE_LOG_CATEGORY_EXTERN(LogPAECore, Log, All);
PAECORE_API DECLARE_LOG_CATEGORY_EXTERN(LogPAEInventory, Log, All);
PAECORE_API DECLARE_LOG_CATEGORY_EXTERN(LogPAECombat, Log, All);
PAECORE_API DECLARE_LOG_CATEGORY_EXTERN(LogPAENet, Log, All);
PAECORE_API DECLARE_LOG_CATEGORY_EXTERN(LogPAEAI, Log, All);

