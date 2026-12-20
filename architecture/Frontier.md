# Frontier 상태 소유권

한 판의 진입점은 `FSession`이다. HUD는 `FSession::View()`로 읽기 전용 `FMatch`를 받는다. 명령은 [화면 계약](HUD.md)을 거쳐 [엔진과 핸들러](../Source/EntireWorld/Private/Frontier/EWCampaignBinding.cpp)에 전달된다. `FMatch`는 판이 지속되는 동안 아래 일곱 객체를 보관한다. 각 객체는 자기 상태를 비공개로 보관하고, 다른 영역은 제공된 메서드로 변경을 요청한다.

| 엔진 | 계약 상태 | 변경 책임 | 구현 |
|---|---|---|---|
| Campaign | SessionState | 시작과 재시작, 속도, 선택, 경과 시간과 수입 주기 | [FMatch](../Source/EntireWorld/Private/Frontier/EWCampaign.cpp) |
| City | CityState | 주둔군과 부상, 생산, 반복 명령, 성벽, 사상, 소유권 전환 | [FCityState](../Source/EntireWorld/Private/Frontier/EWFrontierCity.cpp) |
| Army | ArmyState | 부대 번호, 행군과 정지, 교전 상태, 병력 손실과 해산 | [FArmyState](../Source/EntireWorld/Private/Frontier/EWFrontierArmy.cpp) |
| Combat | BattleState | 교전 대상 결정, 동시 타격 계산, 피격 표시와 점령 처리 순서 | [FBattleState](../Source/EntireWorld/Private/Frontier/EWFrontierCombat.cpp) |
| Hero | HeroState | 위치, 목표, 직속대, 성장, 교전과 귀환 | [FHeroState](../Source/EntireWorld/Private/Frontier/EWFrontierHero.cpp) |
| Territory | TerritoryState | 발견된 전선, 연결 성분, 구면 경계 연결과 점령 도로 | [FTerritoryState](../Source/EntireWorld/Private/Frontier/EWFronts.cpp) |
| Exploration | ExplorationState | 안개, 중립 지점, 발견과 획득 여부, 유실 장비 | [FExplorationState](../Source/EntireWorld/Private/Frontier/EWFrontierExploration.cpp) |
| Invasion | InvasionState | 침공 배분, 증원 주기, 정찰과 방해 결과 | [FInvasionState](../Source/EntireWorld/Private/Frontier/EWInvasion.cpp) |

공유 자원은 [Run](blueprint/run.rs)의 `Treasury / Portfolio`, 웨이브 번호와 남은 시간은 `WaveClock / WaveState`가 관리한다. `CampaignState`는 `Inspect`가 계산한 HUD용 요약이다. [Rust 선언](blueprint/frontier.rs)에는 논리적인 상태와 명령의 타입을 둔다. [C++ 모델](../Source/EntireWorld/Public/EW/Frontier/EWCampaign.h)은 UE 컨테이너와 캐시를 포함하며 프레임마다 전체 상태를 Rust 레코드로 복사하지 않는다.

## 영웅과 전투

[영웅](../Source/EntireWorld/Private/Frontier/EWExpedition.cpp)은 두 편성 및 지도력 한도를 관리한다. 영웅은 각자 독립적으로 이동하며 도시에 합류를 요청할 때 남은 지도력, 주둔군, 거리, 빈 칸을 먼저 검사한다.

[조우](../Source/EntireWorld/Private/Frontier/EWEncounter.cpp)는 가장 먼저 접촉한 양측의 전투원만 복사한다. FSession은 조우 중 월드 Simulate를 차단하고 전투 중에만 SimulateBattle을 호출한다. [전투](../Source/EntireWorld/Private/Frontier/EWLegions.cpp)는 25ms 단위로 연속 좌표와 속도를 적분한다. 사거리와 범위 주문은 두 점 사이 거리로 판정하고 부대가 겹치면 원의 반지름을 기준으로 분리한다. 좌표를 타일로 변환하지 않는다. 주문은 입력 시점에 반영하고 운석은 1.2초 뒤 지정 지점에 떨어진다. 준비 단계에서 저장한 위치는 다음 전투에도 유지된다.

전투 결과를 확인하면 Settle이 영웅, 주둔군, 침공군과 영토 소유자에게 변경을 요청한 뒤 전투를 종료한다. 영웅 패배 시 잃어버린 장비는 탐험 영역이 보관한다. 같은 결과를 다시 요청하면 거부한다.

## 도로 실험 모드 출정과 복구

```mermaid
flowchart LR
    UI[Deployment.Route] --> FR[Dispatch] --> R[City.Reserve]
    R -->|병력 부족 또는 일시정지| N[거절]
    R -->|병력과 부상 수치| A[Army.SetRoute]
    A -->|허용| M[행군 시작]
    A -->|경로 거절| C[City.Restore] --> N
```

부상자는 마지막 병사와 함께 이동한다. 전원 출정이 거절되면 주둔군과 부상 수치를 모두 되돌린다. 거절 안내는 남기되 게임 시간, 부대 번호와 기존 반복 명령은 유지한다. 자동 출정은 등록 시 한 번, 이후 도시가 병력을 모집할 때마다 한 번씩 조건을 판정한다. 한 번에 한 부대만 내보낸다.

## 한 판의 진행

1. `BeginMatch`와 `RestartMatch`는 지도 검증에 성공한 뒤 각 상태와 Run을 초기화한다. 첫 도시와 영웅의 시야를 밝히고 전선을 연결한 다음 침공 계획을 만든다.
2. `FSession::Advance`는 진행 중에만 배속을 적용하고 시간을 최대 0.05초 단위로 나눈다. 경영 단계에서 `Simulate`는 각 단위를 아래 순서로 처리한다. 방어전에서는 `Advance`가 `FightRound`를 실행하고 경영 처리를 건너뛴다. 차출과 결과 화면에서는 양쪽 시계가 멈춘다. `Inspect`는 자원 표시줄이나 명시적인 상태 조회에만 호출한다.

```text
Advance → StepHero → Muster → Reinforce → Move
        → Resolve → Explore → Connect → Scout
```

3. 전투에서는 반격까지 계산한 뒤 각 소유자에게 피해 적용을 요청한다. 점령하면 도시는 주둔군과 반복 명령을 정리하고, 침공 계획을 갱신 대상으로 표시한다. 아군이 점령한 경우 도로와 공유 골드 보상을 추가한다.

## 설계도 검증

```powershell
python -X utf8 Tools/architecture.py --contracts --html Saved/Architecture.html
python -X utf8 Tools/architecture.py --contracts --trace Deployment.Route
python -X utf8 Tools/architecture.py --contracts --trace ArmyState
```

`Intermediate/Blueprint/pipeline.mmd`는 선언한 의존 관계를 보여 준다. `frontier.sources.txt`는 상태별 입력, `frontier.impact.txt`는 반복 명령의 영향을 담는다. 그래프의 쓰기 경로에는 거절될 수 있는 시도도 포함된다. 핸들러 내부의 분기와 C++ 메서드 간 호출은 그래프에서 전부 추론할 수 없다. [Frontier 테스트](../Source/EntireWorld/Private/Verification/EWFrontierTests.cpp)가 실행 순서와 출정 결과를 확인하고 [검증 도구](../Tools/check_frontier.mjs)가 실제 쓰기 기록을 시나리오와 대조한다.
