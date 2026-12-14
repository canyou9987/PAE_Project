# 30.플레이어 생존(Normal ↔ Downed → Custody) 상태 전이도

> **📌 시스템 요약 (Callout)**
> 
> - **핵심 역할:** 치명 부위(`Head`, `Thorax`) `0 HP`에 의한 일반 무력화(`BallisticOrBleeding`)와 클로커 기습 제압(`SpecialEnemyTakedown`, 다운 횟수 미증가·체력 보존)을 엄격히 분리하고, 업어가기(`CarryAlly`) 타이머 유예, 소생, 구금(`Custody`) 장비 드랍 및 휴식(`Break`) 페이즈 인질 맞교환 복귀까지의 전체 생명주기를 관리
> - **담당 클래스:** `AHeistPlayerCharacter`, `UHealthComponent`, `AHeistPlayerController`, `AHeistGameMode`
> - **네트워크 권한:** `100% Server Authority` (상태 전이, 구금 타이머, 장비 드랍 및 인질 맞교환 복귀 위치는 서버에서 단독 판정 후 전체 클라이언트 복제)

### 1. UML 상태 전이도 (Notion `/mermaid` 블록용 코드)

```mermaid
stateDiagram-v2
    [*] --> Normal

    state "Normal (정상 생존)" as Normal
    state "CloakerPinned (클로커 특수 제압)" as CloakerPinned
    state "Downed (일반 무력화 - 권총 반격 가능)" as DownedArmed
    state "DownedFireDisabled (무력화 - 사격 봉인)" as DownedDisabled
    state "BeingCarried (아군에게 업혀 이동 중)" as BeingCarried
    state "Custody (구금 상태 - 전 장비 드랍)" as Custody
    state "UnarmedRespawn (인질 교환 비무장 복귀)" as Respawn

    state CheckDown <<choice>>

    Normal --> CheckDown : 머리·흉부 HP 0 이하 (다운 횟수 +1, 전신 HP 0)
    CheckDown --> Custody : 누적 다운 3회 이상 (즉시 구금)
    CheckDown --> DownedArmed : 누적 다운 3회 미만

    Normal --> CloakerPinned : 클로커 근접 기습 (다운 횟수 +0, 기존 HP 보존)
    CloakerPinned --> DownedArmed : 아군이 제압 클로커 사살 (핀다운 해제)
    CloakerPinned --> Custody : 구금 타이머 0 도달 또는 생존 아군 전멸

    DownedArmed --> DownedDisabled : 추가 피격 누적 임계치 초과 (AI 타겟 제외)
    DownedArmed --> BeingCarried : 아군 업어가기 (구금 타이머 정지)
    DownedDisabled --> BeingCarried : 아군 업어가기 (구금 타이머 정지)

    BeingCarried --> DownedArmed : 내려놓기 (1.5초 타이머 유예 후 재개)
    BeingCarried --> DownedDisabled : 내려놓기 - 사격 봉인 상태였던 경우

    DownedArmed --> Normal : 아군 소생 완료 (HP 10~25% 복구, 다운 횟수 유지)
    DownedDisabled --> Normal : 아군 소생 완료 (HP 10~25% 복구, 다운 횟수 유지)

    DownedArmed --> Custody : 구금 타이머 0 도달 또는 생존 아군 전멸
    DownedDisabled --> Custody : 구금 타이머 0 도달 또는 생존 아군 전멸

    Custody --> Respawn : Break 페이즈 중 생존 아군이 인질 맞교환 실행
    Respawn --> Normal : 다음 Assault 전 선제공격 면제 & 드랍 장비 회수
```

### 2. 상태 전이 조건 및 예외 처리 명세 표

| **현재 상태 (From)** | **전이 트리거 (Event)** | **다음 상태 (To)** | **세부 연산 및 예외 처리 규칙** |
| --- | --- | --- | --- |
| **`Normal`** | 머리(`Head`) 또는 흉부(`Thorax`) `CurrentHP <= 0` | **`DownedArmed`**

*(또는 `Custody`)* | • `DownedCause = BallisticOrBleeding` 설정

• 전신 7부위 HP `0` 초기화 및 `CurrentDownCount` **`+1`** 증가

• 누적 다운이 `3회` 이상이면 유예 없이 즉시 **`Custody`** 직행 |
| **`Normal`** | 클로커(`Cloaker`) 근접 기습 타격 피격 | **`CloakerPinned`** | • `DownedCause = SpecialEnemyTakedown` 설정

• **다운 횟수 미증가 (`+0`)** 및 피격 직전의 **기존 7부위 HP 보존**

• `bIsPinnedBySpecialEnemy = true` (권총 반격 및 아군 소생·업기 불가) |
| **`CloakerPinned`** | 아군이 올라탄 클로커를 사살함 | **`DownedArmed`** | • `bIsPinnedBySpecialEnemy = false`로 전환되어 핀다운 해제

• 이후 아군의 소생(`ReviveAlly`) 및 업어가기(`CarryAlly`) 가능 |
| **`DownedArmed`** | 다운 상태에서 추가 피격 누적 임계치 초과 | **`DownedDisabled`** | • `bIsDownedFireDisabled = true` (권총 사격·재장전 영구 봉인)

• 경찰 AI 어그로 타겟에서 즉시 제외되며, 구금 타이머는 단축되지 않음 |
| **`Downed`** *(공통)* | 생존 아군이 `CarryAlly` 상호작용 실행 | **`BeingCarried`** | • 업혀 있는 동안 `DownedRemainingTime` 감소 일시 정지

• 바닥에 내려놓은 직후에도 **`1.5초`(`DropCustodyGraceDuration`) 유예 유지** |
| **`Downed`** *(공통)* | 생존 아군이 `ReviveAlly` 소생 완료 | **`Normal`** | • 소생 도중 중단되어도 진행률(`InteractProgress`)은 `0`으로 초기화되지 않고 보존

• 일반 무력화 복귀 시 7부위 HP `10~25%` 복구 (클로커 제압은 보존된 HP 유지)

• 누적 `CurrentDownCount`는 `Surv12` 서바이벌 키트 사용 시에만 `0` 초기화 |
| **`Downed` / `Pinned`** | `DownedRemainingTime == 0` 또는 생존 아군 전멸 | **`Custody`** | • 착용 장비·가방 전체 월드 드랍 (경찰 AI `4초` 확보 시 압류 소멸)

• 생존 팀원 1인칭/3인칭 관전 카메라 전환 |
| **`Custody`** | `WaveState == Break` 중 생존 팀원이 인질 맞교환 | **`UnarmedRespawn`**

(`→ Normal`) | • 결박 인질 `Hold F` 완료 시 구금 대기열 최상단 아군 `1명` 비무장 재진입

• 다음 `Assault` 시작 전까지 경찰 선제공격 면제 (사수해 둔 장비 회수 필요) |

### 3. 단계별 개발 체크리스트

- [ ]  **1단계 (기본 상태 전이 및 소생):** 치명 부위 `0 HP` → `Downed` 전환, 누적 다운 `3회` 즉시 구금 체크, `ReviveAlly` 진행률 보존 소생 및 `Custody` 관전 카메라
- [ ]  **2단계 (다운 전투 제한 및 장비 회수 루프):** 다운 중 권총 사격·재장전, 추가 피격 사격 봉인 및 AI 타겟 제외, `Custody` 전 장비 월드 드랍 및 `Break` 페이즈 인질 맞교환 복귀
- [ ]  **3단계 (특수 제압 및 운반 디테일):** 클로커 핀다운(`+0` 다운 카운트·기존 HP 보존) 분리 구현, `CarryAlly` 아군 업어가기 및 내려놓기 `1.5초` 유예, 경찰 AI의 드랍 장비 `4초` 압류 행동