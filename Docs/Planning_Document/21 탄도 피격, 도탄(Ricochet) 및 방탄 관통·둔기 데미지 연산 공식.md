# 21.탄도 피격, 도탄(Ricochet) 및 방탄 관통·둔기 데미지 연산 공식

발사된 탄환이 캐릭터의 7부위 히트박스에 명중했을 때, **도탄 여부 → 방호 부위 대조 → 관통 확률 굴림 → 관통/비관통 데미지 및 방어구 내구도 차감**까지 순차 실행되는 서버 판정 파이프라인입니다.

### 1. 7부위 피격 부위 판정 및 방어구 매핑 (`ResolveHitBodyPart`)

1. **히트박스 부위 매핑:**
    - 캐릭터 스켈레탈 메쉬의 피직스 에셋(`PhysicsAsset`) 본(Bone)을 7개의 논리 부위(`EBodyPart`: `Head`, `Thorax`, `Stomach`, `LeftArm`, `RightArm`, `LeftLeg`, `RightLeg`)로 매핑합니다.
2. **방어구 보호 여부 확인:**
    - 피격된 `HitPart`가 `Head`인 경우 `EquippedGearMap[Headwear]`(헬멧)를 검사합니다.
    - 피격된 `HitPart`가 그 외 부위인 경우 `EquippedGearMap[BodyArmor]`(방탄복)의 **`ProtectedBodyParts` 배열에 `HitPart`가 포함되어 있는지** 확인합니다.
        - 경량 조끼(`[Thorax]`): `Thorax` 피격 시에만 방탄 판정 적용 (`Stomach` 피격 시 맨살 피격)
        - 중형 방탄복(`[Thorax, Stomach]`): `Thorax` 및 `Stomach` 피격 시 방탄 판정 적용
        - 추후 전신 풀갑(`[Thorax, Stomach, LeftArm, RightArm, LeftLeg, RightLeg]`): 포함된 사지 피격까지 방탄 판정 적용
    - 방어구가 없거나, 방어구의 `CurrentDurability <= 0.0f`이거나, `ProtectedBodyParts`에 해당 부위가 없으면 방탄 연산을 건너뛰고 100% 맨살 피격(`FleshDamage` 전량 적용)으로 처리합니다.

### 2. 입사각 기반 도탄(`Ricochet`) 판정 공식

헬멧이나 고강도 방탄판에 총알이 스치듯 비스듬히 맞았을 때 관통력에 관계없이 튕겨 나가는 물리 기믹입니다.

1. **입사각($\theta$) 계산:**
    - 탄환의 진행 방향 벡터$\vec{D}$(정규화)와 피격 표면의 법선 벡터 $\vec{N}$을 이용해 법선 기준 입사각을 계산합니다.
    - $\theta = \arccos(\vert{}\vec{D} \cdot \vec{N}\vert{})$(단위: 도 `Degrees`, 정면 수직 피격 시 $0^\circ$, 표면을 스칠수록 $90^\circ$에 근접)
2. **도탄 발동 조건 및 확률:**
    - 피격 방어구의 `RicochetChance`가 `0`보다 크고, 입사각 $\theta \ge 60^\circ$일 때만 도탄 판정을 수행합니다.
    - 각도가 $60^\circ$에서 $85^\circ$로 커질수록 보정 확률이 선형 증가하며, 난수 판정 성공 시 도탄(`bIsRicochet = true`)이 발생합니다.
3. **도탄 발생 시 결과:**
    - 탄환은 반사 벡터 방향으로 튕겨 나갑니다.
    - 관통 연산을 생략하고 방어구 내구도만 소량(`1.0` 고정) 차감하며, 착용자에게는 **`BluntDamageThroughput × 0.25`** 수준의 극소량 둔기 충격 데미지와 화면 충격 이펙트(헬멧 피격 시 이명 효과)만 적용합니다.

### 3. 방탄 관통 확률(`PenetrationChance`) 및 내구도 차감 공식

도탄이 발생하지 않은 경우, 탄약의 관통력과 방어구의 현재 방호 성능을 비교합니다.

#### A. 유효 방호력(`EffectiveArmorValue`) 산출

방어구는 내구도가 깎일수록 방탄 성능이 급격히 저하됩니다.

- **내구도 비율:** $R_{dura} = \frac{\text{CurrentDurability}}{\text{MaxDurability}}$ $(0.0 \sim 1.0)$
- **유효 방호 수치:** $A_{eff} = (\text{ArmorClass} \times 10.0) \times \left(0.3 + 0.7 \times R_{dura}\right)$
    - *(예: 4클래스 방탄복의 경우 새것$(R_{dura}=1.0)$일 때 $A_{eff} = 40.0$, 내구도가 절반$(0.5)$이면 $26.0,$ 내구도 $0$이면 방호 등급 $0$ 취급)*

#### B. 관통 확률($P_{pen}$) 계산

탄약의 `PenetrationPower`$(P_{ammo})$와 유효 방호 수치$(A_{eff})$의 차이$(\Delta = P_{ammo} - A_{eff})$에 따라 관통 확률을 산출합니다.

- $\Delta \ge +15.0$: **확정 관통 (`100%`)**
- $-15.0$ < \Delta < $+15.0$: **확률 구간** — $P_{pen} = \text{Clamp}\left(0.5 + \frac{\Delta}{30.0},\ 0.05,\ 0.95\right)$
    - *(예: 관통력과 유효 방호력이 동급($\Delta = 0$)이면 `50%` 확률로 관통)*
- $\Delta \le -15.0$: **확정 비관통 (`0%`, 방어 성공)**

#### C. 방어구 내구도 차감 공식 (`ArmorDamage`)

관통 성공·실패 여부와 무관하게 피격 시 방어구 내구도는 다음 공식만큼 깎입니다.

$\text{DurabilityLoss} = \text{PenetrationPower} \times \text{ArmorDamageRatio} \times \text{MaterialDestructibility}$

- `MaterialDestructibility` (재질 파괴도 계수): 아라미드(`0.19`), UHMWPE(`0.34`), 티타늄(`0.41`), 방탄강(`0.53`), 세라믹(`0.60`) 등 재질에 따라 수리 전 내구도 소모 속도가 달라집니다.
- 차감 후 `CurrentDurability`가 `0.0f` 이하가 되면 `0.0f`로 고정되며, 이후 피격부터는 방탄 기능이 완전히 상실됩니다.

### 4. 관통 성공 vs 비관통(방어 성공) 최종 데미지 연산

| **판정 결과** | **착용자 부위 HP 피해량 (FinalHealthDamage)** | **출혈·골절 유발 여부** |
| --- | --- | --- |
| **관통 성공**

(`bPenetrated == true`) | 방탄재를 뚫으며 운동 에너지가 **`0% ~ 30%` 감쇠**됩니다.

• 감쇠율 $D_{red} = \text{Clamp}\left(0.30 \times \left(1.0 - \frac{\Delta}{20.0}\right),\ 0.0,\ 0.30\right)$

• $\text{FinalHealthDamage} = \text{FleshDamage} \times (1.0 - D_{red})$

*(간신히 뚫린 경우 최대 30% 감쇠, 압도적 관통력$(\Delta \ge 20)$으로 뚫린 경우 0% 감쇠로 100% 피해 적용)* | 탄약의 원래 `BleedChance`와 `FractureChance`가 **정상 적용**됩니다. |
| **비관통 (방어 성공)**

(`bPenetrated == false`) | 탄환이 방탄재에 저지되어 둔기 충격만 전달됩니다.

• $\text{FinalHealthDamage} = \text{FleshDamage} \times \text{BluntDamageThroughput} \times (1.0 - 0.5 \times R_{dura})$

*(방탄복이 튼튼할수록 충격 흡수율이 높으며, 항상 관통 피해보다 낮게 들어갑니다.)* | 출혈은 발생하지 않으며, 대구경·산탄 등 높은 충격량 피격 시에만 낮은 확률로 골절(`Fracture`)이 발생할 수 있습니다. |