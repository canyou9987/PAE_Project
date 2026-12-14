# Contributing & Coding Guidelines

## 1. C++ 모듈 의존성 규칙
- **`PAECore` (최하위):** 엔진 기본 모듈(`Core`, `Engine`, `GameplayTags`, `NetCore`)만 의존합니다. 상위 모듈 헤더를 절대 `#include`하지 않습니다.
- **`PAEInventory`:** `PAECore`만 의존합니다.
- **`PAECombat`:** `PAECore`, `PAEInventory`에 의존합니다.
- **`PAE_Project`:** 모든 하위 모듈을 조립하는 최상위 게임 모듈입니다.

## 2. 코드 작성 원칙
- **하드코딩 0%:** 체력, 관통력, 쿨타임, 가격 등 모든 밸런싱 수치는 `UPrimaryDataAsset` 또는 `UDataTable`(`FTableRowBase`)에서 조회합니다.
- **네트워크 권한:** 판정·데미지·인벤토리 이동·타이머 연산은 반드시 `HasAuthority()`(서버)에서 수행하고, UI 갱신은 `Tick` 대신 멀티캐스트 델리게이트 이벤트로 구동합니다.
- **방어 코드:** 포인터 및 데이터 테이블 조회 시 `ensureMsgf`와 전용 로그 카테고리(`LogPAECore`, `LogPAECombat`, `LogPAEInventory`, `LogPAENet`, `LogPAEAI`)를 사용합니다.

## 3. 커밋 메시지 컨벤션
`[모듈/영역] 작업 요약` 형식을 따릅니다.
- `[Docs]` 기획서 및 아키텍처 문서 추가/수정
- `[Core]` `PAECore` 타입, 태그, 인터페이스, 데이터 구조체 작업
- `[Inventory]` 2D 그리드, `FastArray`, 창고/상점/세이브 작업
- `[Combat]` 발사체, 방탄 관통, 7부위 체력, 무기 조작 작업
- `[AI]` 웨이브 디렉터, 경찰/시민 AI 행동 트리 및 EQS 작업
- `[UI]` UMG 위젯 바인딩, HUD, 오디오 서브믹스 및 VFX 작업