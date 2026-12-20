# Entire World 공식 설계도

**FR → DP → System → Implementation** 순서로 요구와 코드를 연결한다. 별도 FT 계층은 두지 않는다. 분류용 상위 FR과 구체적인 결과를 담은 하위 FR을 사용한다.

| 항목 | 이 프로젝트에서의 의미 | 인구 투자 사례 |
|---|---|---|
| FR · Functional Requirement | 플레이어 또는 월드가 관찰할 수 있는 결과 | 인구가 늘면 병력을 더 자주 모집한다 |
| DP · Design Parameter | 선택한 해결 방식 | 생산 간격을 인구로 조정하고 남은 시간을 이월한다 |
| System | 상태나 규칙을 맡는 영역 | Production |
| Implementation | 실제 소스 경로와 핵심 정의 | `AEWHabitat::GetEffectiveProductionCooldown`, `EW::Production::Cooldown` |

## HUD 설계도

[화면별 표시 데이터와 명령](HUD.md)은 화면별 책임과 독립된 도시·영웅 상호작용 창을 설명한다. 탐색기에서 **HUD 설계도**를 선택하면 화면에서 구현까지 이동할 수 있다.

## 한 판의 데이터 모델

[Frontier 상태 소유권](Frontier.md)에서 각 데이터의 변경 책임과 구현 파일, 출정이 실패할 때의 복구 순서를 확인할 수 있다. 탐색기 검색창에 `CityState` 또는 `ArmyState`를 입력하면 해당 상태를 다루는 실행 계약이 표시된다.

## 실행 계약

[core-architecture v2.2.0](https://github.com/dekerd/core-architecture/tree/v2.2.0)의 Rust 설계도를 사용한다. [build.rs](build.rs)가 세 프로그램을 함께 검증한다. 각각의 C++ 계약과 조립 함수가 다른 이름 공간에 생성되고, 실제 상태는 언리얼에서 해당 수명이 시작될 때 생성한다.

| 설계 원본 | 상태 수명 | 실제 호출 |
|---|---|---|
| [Frontier](blueprint/frontier.rs) | 실시간 마법 | BattlePanel.Magic → Invoke → Combat.Cast → FEncounter::Spell |
| [Frontier](blueprint/frontier.rs) | 도로 실험의 출정 | Deployment.Route → Dispatch → City.Reserve → Army.SetRoute → 거절 시 City.Restore |
| [Frontier](blueprint/frontier.rs) | 도로 실험의 자동 출정 | Deployment.AutoRoute → Repeat → City.SetRepeat → 즉시 출정할 병력이 있으면 Army.Form |
| [Frontier](blueprint/frontier.rs) | 한 판의 정찰망 | Management.Watchtower → Recon → Invasion.EstablishWatch → FInvasionState::EstablishWatch |
| [World](blueprint/world.rs) | StartMap 플레이어 컨트롤러 | WorldMap.MoveButton → Move → PlayerOrders.MoveUnits → MoveToLocation |
| [Run](blueprint/run.rs) | 게임 인스턴스 | SettleGold → Treasury.CompareGold → GoldChanged → RefreshGold → Notifications.UpdateDisplay → BroadcastGold |

저장소 루트에서 `cargo run --locked --manifest-path architecture/Cargo.toml -- generate`를 실행하면 `Intermediate/Blueprint/`에 세 프로그램의 선언된 데이터 흐름을 `pipeline.txt`와 Mermaid 형식의 `pipeline.mmd`로 생성한다. `frontier.sources.txt`는 각 상태 소유자와 요약 값에 연결된 연산을, `frontier.impact.txt`는 자동 출정 입력부터 영향을 받는 항목을 보여 준다. 실행 중 거절된 명령도 설계상 쓰기 시도로 포함된다.

- 입력 타입, 허용 효과, 상태 소유자, 화면 연결, 사건과 외부 전달은 [blueprint](blueprint/)에 정의한다. 레벨의 도시·도로, UE 리플렉션 타입과 게임 내부 규칙은 C++과 에셋에 둔다. 두 레벨에서 판의 자원을 사용할 때는 `UEWRunStateSubsystem`을 통한다. 레벨 간 C++ 호출과 UE의 내부 작업 전체가 Rust로 검증되는 범위에는 들어가지 않는다.
- 제품 목표와 설계 근거는 JSON에 남긴다. 설계 결정의 `actions`는 실행 FR의 정규 이름을 참조한다. 여러 결정을 함께 만족하는 동작은 여러 곳에서 참조할 수 있다. `--contracts`는 생성 결과에만 있거나 색인에만 있는 동작과 구현 위치를 특정할 수 없는 연산을 거부한다. 검색은 화면 구성 요소, 사건, 연산, 구현 메서드 이름을 지원한다.
- `cargo run --locked --manifest-path architecture/Cargo.toml -- view`는 상태와 동작의 연결을 보여 준다. `generate`는 `Intermediate/Blueprint`에 C++ 헤더, 구조도, 실행 경로와 출정 사례를 쓴다. Rust 선언과 Cargo 잠금 파일을 커밋한다. 생성물은 로컬 빌드 과정에서 다시 만든다.
- `python Tools/test_blueprint.py`는 로컬 Cargo 캐시를 사용해 잘못된 권한·소유권·화면·사례 선언을 검사한다. `./Tools/Build.ps1 Frontier`는 실전 레벨에서 정찰·인접 출정·비연결 및 인원 초과 거부·진군 정지와 재개를 실행한다. [검증 코드](../Tools/check_frontier.mjs)가 잠금 파일과 같은 라이브러리의 `verifyScenarios`로 실제 쓰기 연산과 거절 전후의 배치·병력·자원·점령·진행 상태를 대조한다.
- 공개 GitHub Actions는 공개 색인과 기존 C++ 검사를 수행한다. 비공개 라이브러리의 계약 생성과 UE 실행은 해당 저장소 및 로컬 게임 자산에 접근 가능한 환경에서 수행한다.

## 원본과 변경 범위

- [goals.json](goals.json)은 최상위 FR을 정의한다. [systems](systems/)에는 시스템별로 한 파일이 있다. 시스템 ID가 파일명이다. `owns`는 맡은 상태와 책임, `uses`는 직접 포함하는 다른 시스템의 헤더 경계다.
- `decisions` 한 항목에 하위 FR과 이를 해결하는 주 DP를 둔다. 다른 해결 방식이 필요하면 별도 결정을 추가하고 `related`로 연결한다. 상위 FR은 여러 하위 결정을 묶는다. 구현 파일 하나는 소유 시스템 하나 안에서 여러 결정을 지원할 수 있다. 관련 설계의 연결과 컴파일 의존성은 따로 확인한다.
- `implementation`에는 `Source/` 기준 경로를 쓴다. 진입점은 `파일.cpp#타입::메서드` 형식으로 적는다. 행 번호는 생성 시 찾는다. 코드 링크의 기준은 생성 시점의 Git HEAD다. 커밋 전 변경은 로컬에서 검증할 수 있지만 GitHub 링크는 해당 커밋이 원격에 있어야 열린다.
- [planned.json](planned.json)은 구현을 기다리는 설계다. 구현 경로를 넣지 않는다. 구현을 시작하면 같은 식별자를 해당 시스템 파일로 옮기고 코드·테스트와 함께 반영한다. 기존 EW에서 아군이 수동 명령을 기다리는 동작과 도시별 병력 배치 명령, 전투 맵 전환과 실시간 월드 유지는 각각 구분한다.
- 게임 밸런스와 UE 리플렉션 타입의 원본은 C++ 및 데이터 에셋이다. JSON에 C++ 구조나 밸런스 계산을 복사하지 않는다. 생성한 HTML은 편집하거나 커밋하지 않는다.

## 모듈과 타입

프로젝트·런타임 모듈·빌드 규칙 이름은 `EntireWorld`다. `ENTIREWORLD_API`로 타입을 내보내며 엔진 구분자 다음에 `EW`를 붙인다. 액터는 `AEWHero`, 객체는 `UEWGameInstance`, 인터페이스는 `IEWUnitInterface`, 구조체는 `FEWUnitStack`, 열거형은 `EEWTeam`처럼 쓴다.

저장된 에셋의 이전 경로는 [DefaultEngine.ini](../Config/DefaultEngine.ini)의 Core Redirects에서 새 타입으로 직접 연결한다. 반영 이름에서 클래스와 구조체의 엔진 구분자는 빠지고 열거형의 첫 E는 유지된다. 변경한 경로는 `EntireWorld.Map.ScriptMigration`에서 확인한다.

## 코드 소유권

`Source/EntireWorld/Public/EW/<System>/`은 공개 타입, `Private/<System>/`은 해당 구현을 둔다. 타깃과 모듈 진입점은 Runtime이 관리한다. 설계상의 시스템은 하나의 EntireWorld 런타임 모듈 안에 있다.

- Run이 판의 병력 명부, 자원, 웨이브 시계와 전투 정산을 변경한다. Economy는 골드를 별도로 적립하지 않고 기존 블루프린트와 HUD에 지갑 상태를 표시한다.
- Production은 거주지에서 생산한 대기 병력을 명부에 등록한다. 도시와 건물의 월드 병력 생성은 City의 공통 진입점을 거쳐 Forces에 배치 정책을 전달한다. 월드 액터와 거주지 명부는 현재 프로젝트의 서로 다른 생산 방식이다.
- Encounter가 시작 시 Run의 `BeginBattleResult()`로 전투 결과를 발급받는다. 동일 전투의 사상자와 보상은 각각 한 번만 적용된다. 블루프린트도 이 반환값을 편집해 `SetLastBattleResult`가 성공한 경우에만 적용한다. 무효한 결과, 이전 판의 결과와 이미 사용한 결과를 거절한다. 생존 명부 전체를 넘기면 출전 명부에서 생존 수를 뺀 손실만 반영한다. 두 방식 모두 전투 도중의 증원을 보존한다.
- Construction은 착공 시 소유권·건물 목록·위치를 다시 확인한다. UI는 구매를 요청한다. Run은 현장 또는 상품 전달이 실패하면 지갑을 복원한다. UI용 잔액 이벤트는 성공한 구매만 발행한다.
- Orders가 카메라와 화면을 조합한다. 반대 방향의 요청은 Contracts에 있는 보기, 알림, 메뉴 인터페이스로 전달한다. 유닛의 이동 판단과 애니메이션 요청도 각 인터페이스로 전달한다.

## 다섯 가지 설계 원칙 적용

| 원칙 | 변경할 때 확인하는 정보 |
|---|---|
| 공리적 설계 | FR의 보장과 주 DP를 연결한다. 서로 영향을 주는 결정은 `related`로 한쪽에서 연결한다. 양방향 조회와 파일 공유 내역으로 독립 변경 가능성을 검토한다. |
| 도메인 주도 설계 | `owns`의 상태 이름은 한 시스템에만 둔다. 상태 전이를 담당하는 메서드에서 성공과 실패를 처리한다. |
| 정보 은닉 | `exports`에는 다른 시스템에서 포함할 수 있는 헤더 이름만 쓴다. `uses`는 실제 직접 참조와 일치해야 하며 순환을 허용하지 않는다. |
| 계약에 의한 설계 | 각 구현의 `contract.when`은 전제, `requirement`는 관찰 가능한 결과, `contract.failure`는 거부·예외 처리다. `automated`인 계약에는 UE 테스트 연결이 필수다. |
| 실행 가능한 아키텍처 | 연결한 함수 정의 바로 위에 `// EW: DP-식별자`를 둔다. 검사기가 소유권·함수·공개 경계·의존성·테스트 이름을 함께 검사한다. |

## 변경 영향 읽기

`python -X utf8 Tools/architecture.py --impact FR-BUILD`는 직접 사용하는 결정(imports), 직접 참조하는 결정(consumers), 간접 참조(indirect), 같은 파일을 수정할 수 있는 결정(shared), 관련 테스트를 출력한다. 역방향 조회에는 함수나 파일명을 사용한다. 설계도 HTML에서도 각 ID를 눌러 이동할 수 있다.

참조 관계는 소스에 명시한 EW 헤더와 설계의 파일 연결을 근거로 계산한다. 간접 영향은 검토 후보이며, C++ 전방 선언·동적 호출·블루프린트와 런타임 동작 전체를 판정하지 않는다. 한 파일을 여러 결정이 공유하면 영향 범위가 넓게 잡힐 수 있다. 두 세션이 같은 소스나 헤더를 변경한다면 공유 범위부터 조정한다.

GitHub Actions는 공개 소스 구조, 검사기 결함 주입, 실제 C++ 결제·정산 규칙과 자산 이력 도구를 검사한다. 월드와 에셋이 필요한 UE 테스트는 로컬에서 `./Tools/Build.ps1 StartMap`으로 실행한다.

[화면 검사](blueprint/coverage.rs)는 자원, 라운드, 침공, 미니맵, 주둔군, 조우 전투의 조회 연산에서 요구사항을 거쳐 화면까지 이어지는 여섯 경로를 검증한다. HUD는 그릴 때마다 필요한 값을 한 번 가져오므로 `Mode::Once`로 선언한다. 자원 표시줄에는 점령 도시 수와 수입만 전달되며, 공격 규모만 바뀌면 해당 경로의 수신 대상에서 제외되는지도 확인한다.

`Intermediate/Blueprint/frontier.coverage.txt` 첫 부분에 필수 경로와 필드가 나온다. 뒤의 `unknown`은 세 프로그램에서 필드 단위로 확인하지 못한 입력, 상태 접근, 반환값 등을 나열한다. 이 항목들은 영향 분석 후보로 남는다. 그래프는 C++의 실제 호출 횟수나 서로 다른 프로그램 사이의 직접 호출을 자동으로 추론하지 않는다.

Core Architecture 2.2.0의 세 가지 추적 결과를 `Intermediate/Blueprint/battle.traces.txt`에서 확인할 수 있다. `Cast` 규칙 변경의 구조적 영향, `Invoke.in`의 데이터 영향, `BattlePanel.Report`가 표시하는 값의 출처를 각각 조회한다. 생성 시 시작점만 남은 추적은 실패한다. 선언된 경로와 실제 실행 결과는 별도로 확인한다.
