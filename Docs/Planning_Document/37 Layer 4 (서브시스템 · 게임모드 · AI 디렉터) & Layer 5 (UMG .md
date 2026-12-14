# 37.Layer 4 (서브시스템 · 게임모드 · AI 디렉터) & Layer 5 (UMG UI · 오디오 · VFX)

> **📌 설계 요약 (Callout)**
> 
> - **모듈 배치:** `PAECore` (`UItemDatabaseSubsystem`), `PAEInventory` (`UHeistPersistenceSubsystem`), `PAECombat` (`UProjectilePoolSubsystem`), `PAE_Project` (`AHeistGameMode`, `AHeistGameState`, `UWaveDirectorSubsystem`, `UHeistUserWidgetBase` 파생 UI, `AItemInspectStudio`)
> - **핵심 구현 원칙:** ① 로비→인게임 전환 시 `SeamlessTravel`로 `AHeistPlayerState` 유지 ② UI는 C++ 추상 위젯(`UHeistUserWidgetBase`)의 델리게이트 바인딩으로 100% 이벤트 기반 갱신(UMG는 레이아웃 조립 전용) ③ 벽 너머 사운드 차폐(`Occlusion`)는 커스텀 라인트레이스 기반 `LowPassFilter` 주파수 보간으로 직접 구현

## Layer 4. 서브시스템, 게임 프레임워크 및 AI 디렉터 아키텍처

### 1. Layer 4 서브시스템 & 매치 프레임워크 UML (`classDiagram`)

```mermaid
classDiagram
direction TB

class UHeistPersistenceSubsystem {
<<GameInstanceSubsystem>>
+UHeistSaveGame* CurrentSave
+LoadOrCreateProfile()
+SaveWithBackupRotation()
+ProcessShopTransaction(ItemID, bIsBuy)
+RepairGearWithMerchantTier(InstanceID, Tier)
+GrantStarterWelfareKitIfBroke()
+ApplyThreeStageSettlement(ResultData)
}

class UItemDatabaseSubsystem {
<<GameInstanceSubsystem>>
+TMap~FName, UItemDataAsset*~ ItemAssetMap
+GetItemData(ItemID) UItemDataAsset*
+GetWeaponSpec(WeaponID) FWeaponSpecRow
+GetAmmoBallistic(AmmoID) FAmmoBallisticRow
}

class UWaveDirectorSubsystem {
<<WorldSubsystem>>
+EWaveState CurrentWaveState
+int32 WaveIndex
+float AssaultEndTimer
+StartLoudWaveLoop()
+SelectSafeSpawnPointsViaEQS() TArray~FTransform~
+SpawnPoliceSquadWithShield()
+CheckEarlyWipeReinforcement()
}

class UProjectilePoolSubsystem {
<<WorldSubsystem>>
+AcquireBallisticProjectile(bIsServer) ABallisticProjectile*
+AcquireGrenadeProjectile() AGrenadeProjectile*
+ReturnToPool(Actor)
}

class AHeistGameMode {
<<Listen Server Authority>>
+ValidateClientLoadoutSnapshot(PC, Loadout) bool
+TransitionPhaseToLoud()
+HandlePlayerDisconnectGrace(PC)
+CheckAllPlayersIncapacitated()
+ExecuteThreeStageSettlement()
}

class AHeistGameState {
<<Replicated>>
+EHeistPhase CurrentHeistPhase
+EWaveState ReplicatedWaveState
+int32 UsedPagerCount
+int32 CivilianKillCount
+TArray~AHeistPlayerState*~ CustodyQueue
+Multicast_TriggerGlobalFlashbang(Origin, Radius)
}

class AHeistPlayerState {
<<Replicated>>
+int32 PersonalCivilianKills
+int64 PersonalLootValue
+bool bIsExtracted
+bool bIsInCustody
}

UHeistPersistenceSubsystem --> AHeistGameMode : 출격 로드아웃 전달 & 정산 반영
UItemDatabaseSubsystem --> AHeistGameMode : 출격 아이템 무결성 검증
AHeistGameMode --> AHeistGameState : 매치 상태 복제
AHeistGameMode --> AHeistPlayerState : 개인 정산·구금 상태 갱신
AHeistGameMode --> UWaveDirectorSubsystem : 경보 발동 시 공세 지시
UWaveDirectorSubsystem --> UProjectilePoolSubsystem : AI 사격 발사체 풀 공유
```

### 2. Layer 4 시스템별 상세 C++ 명세

#### ① 엔진 서브시스템 4종 (`Subsystems`)

- **`UHeistPersistenceSubsystem` (`UGameInstanceSubsystem` / `PAEInventory`):**
    - **세이브 및 백업 로테이션:** 상점 거래·출격 직전·정산 완료 시 기존 `.sav`를 `_backup.sav`로 복사 후 안전 저장.
    - **가변 창고 & 수리 등급:** 추후 현금 업그레이드를 지원하도록 `StashGridSize`를 가변 변수로 직렬화하고, 수리 시 비용을 더 지불해 `MaxDurability` 영구 손실률을 낮추는 **수리 상인 등급(`ERepairMerchantTier`)** 선택지 제공.
    - **파산 위로금(`GrantStarterWelfareKitIfBroke`):** 미션 실패로 현금과 장비가 모두 바닥난 플레이어에게 최소한의 기본 권총·탄창을 무료 지급해 재출격 보장.
    - **임시 수령 보관함(`OverflowClaimBox`):** 탈출 후 보존된 개인 장비·가방을 넣을 창고 공간이 부족할 경우 임시 보관함에 저장 후 공간 확보 시 수령.
- **`UItemDatabaseSubsystem` (`UGameInstanceSubsystem` / `PAECore`):**
    - 게임 시작 시 모든 `UItemDataAsset`과 `UDataTable`(`DT_WeaponSpecs`, `DT_AmmoBallistics`, `DT_ArmorGear`, `DT_HeistContracts`)을 메모리에 인덱싱하여 `O(1)` 조회 제공.
- **`UWaveDirectorSubsystem` (`UWorldSubsystem` / `PAE_Project`):**
    - **4단계 공세 루프:** `BuildUp(15s) → Assault → Fade(10s) → Break(35s)` 순환. `Assault` 중 배정 병력의 `35~75%` 처치 시 종료 타이머가 가동되며, 타이머 만료 전 `100%` 조기 전멸 시 타이머 단축 + 추가 증원 풀 투입.
    - **EQS 안전 스폰 및 분대 편성:** 모든 생존 플레이어의 시야(`LoS`) 밖이면서 최소 `15m` 이상 떨어진 스폰 포인트만 `EQS`로 필터링. 방패병(`Shield`) 스폰 시 후방에서 엄호 사격할 SWAT `1~2명`을 분대 단위로 묶어 스폰.
- **`UProjectilePoolSubsystem` (`UWorldSubsystem` / `PAECombat`):**
    - 서버의 충돌 전용 `ABallisticProjectile`과 클라이언트의 시각 전용 더미 탄환·탄피 액터를 사전 할당(`Pre-warm`)하여 교전 중 `SpawnActor` 프레임 드랍 방지.

#### ② 매치 프레임워크 (`AHeistGameMode` / `AHeistGameState` / `AHeistPlayerState`)

- **로비 → 인게임 전환 (`SeamlessTravel`):** 멀티플레이 로비에서 전원 `Ready` 시 `ServerTravel` (`bUseSeamlessTravel = true`)로 하이스트 맵에 진입하며 `AHeistPlayerState`를 유지.
- **출격 스냅샷 검증:** 클라이언트가 전송한 `ActiveLoadout`의 `ItemID`, 스택 수량, 슬롯 중복 여부를 서버가 `UItemDatabaseSubsystem` 기준으로 검증 후 스폰.
- **탈출 & 전멸 실패 규칙:**
    - 지정 지점의 `AExtractionSignalActor`(플레어·신호기) 가동을 기본 탈출 호출로 처리(휴대용 무전기는 인벤토리 지참 확장 옵션).
    - 밴 대기 시간(`60~90s`) 초과 후퇴 시 이미 트렁크에 실어둔 전리품은 그대로 보존된 채 `40s` 쿨타임 후 재호출 가능(특수 미션 예외 제외).
    - 생존 플레이어가 `0명`(전원 `Downed` 또는 `Custody`)이 되면 **`3초` 유예 후 즉시 `HeistPhase = Failed`** 전환 및 보상 `0원` 처리.

#### ③ AI 의사결정 및 9종 병과 행동 트리 (`Behavior Tree + Blackboard + EQS`)

- **감지 및 잠입 보정:** 어두운 구역, 연막탄 내부, 앉기/엎드리기 자세에 따라 `UAISense_Sight` 감지 거리와 `DetectionGauge` 상승 속도 동적 감쇠. 일반 경비원만 `IStealthDetectableInterface`를 조회하며, 사살 후 `10초` 내 `Hold F` 시작 시 타이머 정지 후 `8초` 유지 필요(도중 키 해제 시 즉시 경보).
- **특수 병과 전술 행동:**
    - **클로커(`Cloaker`):** 기습 제압 시 사살될 때까지 구타를 멈추지 않고 핀다운 유지(다운 횟수 미증가).
    - **테이저(`Taser`):** `3~4초` 전격 감전 시 이동 불가 + 조준점 강제 흔들림 + 현재 무기 강제 격발(탄약 소모).
    - **불도저(`Bulldozer`):** `1단계 외장 바이저 → 2단계 방탄 유리` 2겹 내구도 파괴 후 맨얼굴 헤드샷 허용.
    - **저격수(`Sniper`):** 조준 시작 시 붉은 레이저 빔 노출 후 `1.5~2.0초` 뒤 정밀 사격.
    - **의무병(`APoliceMedicCharacter`):** 정식 9번째 병과로 포함되며, 주변 부상 경찰 AI의 감소한 HP만 회복 지원(이미 `0 HP` 사망한 AI 부활 불가).
    - **드릴 방해(`SabotageDrill`):** 중형 SWAT이 드릴에 접근해 `3~4초` 조작 시 강제 고장(`bIsJammed = true`).

## Layer 5. UMG UI, 커스텀 오디오 서브믹스 및 VFX 파이프라인

### 1. Layer 5 UI · 오디오 · VFX 연동 UML (`classDiagram`)

```mermaid
classDiagram
    direction TB

    class UHeistUserWidgetBase {
        <<Abstract>>
        #TWeakObjectPtr~AHeistPlayerController~ OwningHeistPC
        +BindToCharacterComponents(Character)
        +UnbindFromCharacterComponents()
    }

    class WBP_CombatHUD {
        +UpdateHealthSilhouette(BodyParts)
        +UpdateDetectionArc(GaugeValue, bIsReporting)
        +ShowInteractDropdown(Options, SelectedIdx)
        +UpdateHoldProgressBar(Progress, RemainingSec)
        +FlashQuickSlotsTemporarily()
    }

    class WBP_InventoryMain {
        +RefreshFixedLeftPlayerPanel()
        +RefreshRightContainerPanel(TargetInventory)
        +HighlightGridPlacement(StartPos, Size, ValidityColor)
    }

    class WBP_ItemInspect {
        +AItemInspectStudio* StudioActor
        +OpenInspectModal(ItemInstance)
        +RotatePreviewMesh(DeltaYaw, DeltaPitch)
    }

    class WBP_HeistResult {
        +PopulateThreeStageReceipt(SettlementData)
    }

    class AItemInspectStudio {
        <<Actor>>
        +USceneCaptureComponent2D* PreviewCapture
        +USceneCaptureComponent2D* ThumbnailCapture
        +UStaticMeshComponent* PreviewMesh
        +CaptureDynamicWeaponThumbnail(ItemData) UTextureRenderTarget2D*
    }

    class UCustomAudioOcclusionComponent {
        +USoundSubmix* TacticalHeadsetSubmix
        +USoundSubmix* WorldOcclusionSubmix
        +ToggleHeadsetEQAndCompressor(bEquipped)
        +UpdateLineTraceOcclusionFilter(SourceLoc)
    }

    class UPlayerFeedbackComponent {
        +UPostProcessComponent* DynamicPostProcess
        +ApplyInjuryVignetteAndDesaturation(HealthRatio)
        +ApplyPainkillerSharpen(bActive)
        +CaptureAndFadeFlashbangAfterimage()
        +TriggerTinnitusLowPass(Duration)
    }

    UHeistUserWidgetBase <|-- WBP_CombatHUD
    UHeistUserWidgetBase <|-- WBP_InventoryMain
    UHeistUserWidgetBase <|-- WBP_ItemInspect
    UHeistUserWidgetBase <|-- WBP_HeistResult

    WBP_ItemInspect --> AItemInspectStudio : 3D 드래그 회전 프리뷰 요청
    WBP_InventoryMain --> AItemInspectStudio : 총기 파츠 변경 시 동적 썸네일 캡처
    UHealthComponent ..> WBP_CombatHUD : OnHealthChanged 델리게이트
    UHealthComponent ..> UPlayerFeedbackComponent : 상태이상 시각·청각 연출
    UInventoryComponent ..> WBP_InventoryMain : OnInventoryUpdated 델리게이트
    UInventoryComponent ..> UCustomAudioOcclusionComponent : 헤드셋 슬롯 변경 알림
```

### 2. Layer 5 시스템별 상세 C++ 명세

#### ① 이벤트 기반 UMG UI 아키텍처 (`UHeistUserWidgetBase`)

- **100% C++ 로직 + 델리게이트 구동:** 위젯 `Tick` 폴링을 금지하고 `UHealthComponent::OnHealthChanged`, `UInventoryComponent::OnInventoryUpdated`, `UInteractionComponent::OnInteractStateChanged` 멀티캐스트 델리게이트가 발생할 때만 UI를 부분 갱신. UMG 블루프린트는 `meta = (BindWidget)`으로 C++ 변수와 시각 요소만 연결.
- **하이브리드 아이콘 렌더링 & 3D 검사 스튜디오 (`AItemInspectStudio`):**
    - 현금, 의료품, 전리품 등 외형이 변하지 않는 아이템은 아티스트가 제작한 정적 `Texture2D` 아이콘 사용.
    - **총기(`Weapon`)는 파츠(`AttachedParts`)가 장착·해제될 때만** 월드 지하 격리 공간(`Z = -50000`)에 배치된 `AItemInspectStudio`에서 파츠 메시를 조립해 1프레임 썸네일 캡처(`RenderTarget`) 갱신.
    - 아이템 상세 검사(`WBP_ItemInspect`) 창 오픈 시 동일한 스튜디오 액터의 캡처 카메라를 활성화해 마우스 드래그 3D 회전 프리뷰 제공.

#### ② 커스텀 오디오 서브믹스 및 라인트레이스 차폐 (`UCustomAudioOcclusionComponent`)

- **전술 헤드셋 EQ 및 컴프레서 (`SoundSubmix`):**
    - `EquippedGearMap[Headset]`에 헤드셋이 장착되면 C++에서 `SubmixEffectDynamicsProcessor`(고데시벨 총성·폭발 압축)와 `SubmixEffectFilter`(발소리·장전음 대역 증폭 EQ) 프리셋을 활성화하고, 해제 시 바이패스.
- **커스텀 라인트레이스 사운드 차폐 (`Audio Occlusion`):**
    - 언리얼 기본 내장 Occlusion 대신, 발소리·총성·무전음 재생 시 음원 위치에서 플레이어 귀(카메라)까지 `LineTraceMultiByChannel`을 발사.
    - 중간에 가로막힌 벽의 개수와 `UPhysicalMaterial` 차음 계수(콘크리트 > 철문 > 목재 > 유리)를 합산하여 `SubmixEffectFilter`의 `LowPassFilter` 컷오프 주파수(예: `22,000Hz → 600Hz`)와 볼륨 감쇠를 실시간 보간.

#### ③ 사후 피드백 및 VFX 파이프라인 (`UPlayerFeedbackComponent`)

- **단일 포스트 프로세스 우선순위 블렌딩:**
    - `1순위 (섬광탄 실명)`: 폭발 시점 화면 버퍼 캡처 후 화이트아웃 및 잔상(Afterimage) 서서히 페이드아웃.
    - `2순위 (테이저 감전)`: 전기 충격 지속 시간(`3~4초`) 동안 화면 색수차(Chromatic Aberration) 및 글리치 왜곡.
    - `3순위 (중상 / 출혈)`: 화면 외곽 붉은 비네팅 맥동 + 채도 저하.
    - `4순위 (진통제 활성)`: 화면 샤픈(Sharpen) 강조 + 미세 대비 상승.
- **근거리 폭발·도탄 이명:** 헬멧 도탄 또는 근접 폭발 피격 시 `3~5초`간 월드 마스터 서브믹스에 `LowPassFilter`를 걸고 고주파 이명(`Tinnitus_Cue`) 블렌딩.

### 3. Layer 4 ~ Layer 5 최종 개발 체크리스트

- [ ]  **Step 1 (`PAECore` / `PAEInventory`):** `UItemDatabaseSubsystem` 데이터 캐싱, `UHeistPersistenceSubsystem` 세이브 백업 로테이션·수리 상인 등급·파산 위로금·`OverflowClaimBox` 구현
- [ ]  **Step 2 (`PAE_Project` 매치 & AI):** `SeamlessTravel` 로비→인게임 전환, `AHeistGameMode` 로드아웃 검증·3단계 정산, `UWaveDirectorSubsystem` EQS 스폰 및 9종 경찰 AI(`의무병` 포함) 행동 트리 구축
- [ ]  **Step 3 (`PAE_Project` UI · 오디오 · VFX):** `UHeistUserWidgetBase` 파생 4종 위젯 바인딩, `AItemInspectStudio` 동적 총기 썸네일 & 3D 회전 뷰, `SoundSubmix` 전술 헤드셋 EQ 및 커스텀 라인트레이스 `LowPassFilter` 차폐 구현