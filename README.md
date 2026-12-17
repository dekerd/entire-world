# Entire World

판타지 세계의 도시를 점령하고 공세를 방어하는 언리얼 엔진 전략 게임이다. Project BV의 Git 이력을 이어받았다. 런타임 모듈은 EntireWorld이며 이전 에셋 경로는 Core Redirects로 연결한다.

## 전선 실험 레벨

UE 에디터에서 `/Game/Levels/Frontier`를 열고 **Play**를 누른다. 기존 시작 맵은 `StartMap`이다. 첫 명령을 내리거나 시작을 누르면 시간이 흐른다. 여명성을 지키며 일곱 도시를 모두 점령하면 승리한다. 한 판은 저장 없이 진행하며 **H**로 도움말을 열어 새 판을 시작할 수 있다.

| 조작 | 결과 |
|---|---|
| WASD / 방향키 / 마우스 휠 버튼 드래그 | 카메라를 이동한다. F는 영웅, Home은 여명성에 시점을 맞춘다. |
| 왼쪽 아래 미니맵 클릭 / 드래그 | 카메라를 해당 위치로 옮긴다. 흰 테두리가 현재 화면의 범위다. |
| 안개 속 우클릭 | 영웅을 보내 주변을 정찰한다. 발견한 지형과 거점은 이번 판 동안 보인다. |
| 발견한 적 도시 클릭 | 성 체력, 수비대, 초당 반격 피해, 점령 보상을 확인한다. 출정 준비에서 연결된 아군 도시를 골라 병력을 편성한다. |
| 아군 도시 → 전선 목록에서 목적지 선택 → 인원 조절 → 1회 출정 | 지정 인원만 공격 또는 지원하러 간다. 목적지를 고르기만 하면 병력은 움직이지 않는다. |
| 영웅 또는 왼쪽 아래 초상화 클릭 | 오른쪽에서 레벨, 경험치, 장비, 교전 상태와 직속대를 확인하고 충원한다. |
| 병사 또는 인원 숫자 클릭 | 출정한 부대를 선택해 병력, 체력, 공격력, 목적지와 공성 상황을 본다. 겹친 부대는 같은 곳을 다시 클릭해 전환한다. 보이는 적군은 정보만 확인할 수 있다. |
| 지도 위 정지·재개 버튼 / E | 버튼은 해당 부대에 적용된다. E는 선택한 아군 부대 하나 또는 선택한 도시에서 출발한 부대 전체에 적용된다. |
| Q / B | 선택 도시의 인구 또는 성벽에 공유 골드를 투자한다. |
| 우클릭 / 물음표 클릭 | 영웅을 이동하거나 중립 수호자와 자동 교전한다. 전투 중에도 전선은 움직인다. |
| R / 1~4 | 직속대를 보충하거나 탐험 자원과 골드로 도시 사상을 정한다. |
| Space / Tab / H | 시작·일시정지, 배속 전환, 도움말을 이용한다. |

도시, 영웅, 부대를 클릭하면 오른쪽에 해당 정보와 명령이 열린다. 도시의 이름과 주둔 인원은 상세 패널에서 확인한다. 빈 땅이나 ×를 클릭하면 닫힌다. 상단 침공 예고에 남은 시간 범위가 표시되고 마지막 10초 동안 목표 도시와 남은 시간이 나타난다.

지도는 구면을 경도와 위도에 따라 평면으로 펼쳐 표시한다. 동서 방향으로 한 바퀴 돌면 같은 장소로 돌아온다. 두 지점 사이의 이동은 구면의 짧은 호를 따르므로 고위도에서는 화면에 표시된 같은 가로 폭을 더 빨리 건넌다. 북극과 남극은 서로 연결되지 않는다.

부대가 마주치면 이동을 멈추고 1초마다 공격을 주고받는다. 병사 한 명의 체력은 10이고 앞줄 최대 5명이 공격한다. 정지한 부대도 싸운다. 공성전에서는 수비대가 먼저 반격하며, 수비대가 쓰러진 다음 공격부터 성 체력이 깎인다. 성의 기본 체력은 60이고 성벽 한 단계마다 25가 늘어난다. 성 체력이 0이 되면 공격 측 생존자가 주둔하고 성은 최대 체력의 절반으로 복구된다.

여명성이 화면 가운데에 놓이고 그 주변만 보인다. 북동쪽으로 영웅을 보내 달샘을 찾는다. 여명성의 주둔 병력 중 보낼 인원을 지정한다. 새 병력은 항상 생산 도시에 모이며 지원군도 도착 후 주둔한다. 서부 세 도시를 확보하면 수입이 늘어난다. 중앙 세 도시를 확보하거나 두 종류 이상의 사상을 채택하면 공격력이 오른다.

세계 둘레는 19,800이며 가장 가까운 도시 간 거리도 3,700을 넘는다. 지형과 도시 위치는 고정이며 정찰 순서에 따라 연결망이 달라진다. 새로 발견한 도시는 연결 범위 안에서 기존 연결망별로 가장 가까운 도시와 이어진다. 점선은 출정할 수 있는 전선이다. 점령에 성공한 경로에만 도로가 생긴다. 탐험 보상 위치와 공세는 매 판 달라진다. 장비는 전력에 반영되는 개수로 관리한다. 무작위 지형 생성은 `FR-RANDOMMAP`에 남아 있다.

`-EWMapOrders`로 Frontier 게임을 실행하면 최초 시점, WASD, 미니맵 클릭과 도시 선택 해제를 검증한다. `./Tools/Build.ps1 Frontier`는 저장된 레벨의 거점 데이터를 사용해 에디터 자동화 테스트를 실행한다. 저장된 레벨은 별도 생성 과정이 필요 없다. 원본을 재생성할 때만 새 작업 폴더에서 NumPy와 Pillow가 설치된 Python으로 `Tools/frontier_terrain.py`를 실행하고, 에디터 빌드 후 UE PythonScript 명령렛에서 `Tools/ImportFrontierTerrain.py`와 `Tools/CreateFrontier.py`를 순서대로 실행한다. 생성기는 기존 Frontier 레벨을 덮어쓰지 않는다. 기존 레벨의 거점과 지형 배치를 변경할 때는 지형을 다시 굽고 `Tools/ImportFrontierTerrain.py`와 `Tools/UpdateFrontierLayout.py`를 실행한다.

## 설계도 열기

[General Architecture v0.11.0](https://github.com/dekerd/general-architecture/tree/v0.11.0)에서 생성하는 C++ 계약을 사용한다. 저장소 루트에서 Python 3.10 이상으로 실행한다. `--contracts`는 Rust stable, Cargo와 비공개 라이브러리 읽기 권한이 필요하다. 이 옵션을 사용하면 화면에서 실제 C++ 함수까지 이어지는 경로와 로컬 파일 링크를 포함한다. 공개 소스의 FR·DP 색인만 보려면 옵션을 생략한다.

```powershell
python -X utf8 Tools/architecture.py --contracts --html Saved/Architecture.html
python -X utf8 Tools/architecture.py --contracts --trace CommandDeck.Route
python -X utf8 Tools/architecture.py --trace FR-POPULATION
python -X utf8 Tools/architecture.py --trace EWRunBattle.cpp
python -X utf8 Tools/architecture.py --impact FR-BUILD
```

[설계 원본](architecture/)에서 생성한 `Saved/Architecture.html`을 열면 요구사항과 구현을 양방향으로 찾을 수 있다. 선택한 행에서 계약, 코드 링크, 관련 결정, 공개 헤더와 테스트를 확인한다. 변경 전에는 직접·간접 참조와 파일을 공유하는 결정을 검토한다. GitHub Actions의 **EntireWorld-Architecture** 결과물에도 같은 파일이 들어간다. [설계 변경 방법](architecture/README.md)과 [버전 이력](CHANGELOG.md)을 함께 참고한다.

## 빌드

Win64 에디터와 게임 빌드는 `EntireWorld.uproject`의 PreBuildSteps에서 Cargo로 설계도를 검증하고 `Intermediate/Blueprint`에 헤더를 만든다. Git 인증은 개발 PC의 자격 증명 관리자를 사용한다. 첫 빌드 전에 아래 생성 명령으로 접근을 확인할 수 있다. `StartMap`과 `Frontier` 자동화 테스트는 Node.js 24로 공통 라이브러리의 실행 사례 검사기를 호출한다. 완성된 게임은 Rust나 Node.js를 실행하지 않는다.

프로젝트 파일의 엔진 연결 버전과 일치하는 UE, Windows SDK, 해당 엔진이 지원하는 MSVC를 사용한다. PowerShell 7에서 아래 명령으로 프로젝트 파일, 에디터와 Win64 Development 실행 파일을 만든다.

```powershell
cargo --config net.git-fetch-with-cli=true run --locked --manifest-path architecture/Cargo.toml -- generate
./Tools/Build.ps1 ProjectFiles
./Tools/Build.ps1 Editor
./Tools/Build.ps1 Game
./Tools/Build.ps1 StartMap
./Tools/Build.ps1 Play
```

엔진을 자동으로 찾지 못하면 `-EngineRoot`로 설치 폴더를 지정한다. 별도 MSVC AutoSDK를 사용할 때는 `-SdkRoot` 또는 로컬 파일 `Saved/Build/SDK.txt`에 AutoSDK 루트를 지정한다. 이 설정은 스크립트가 실행하는 프로세스에만 적용된다. 테스트 실행은 에디터 빌드와 로컬 게임 자산이 필요하다. `Tests`는 판의 상태 테스트만, `StartMap`은 시작 맵과 게임 모드, 컨트롤러 블루프린트까지 확인한다. `Play`는 화면을 띄우지 않고 시작 맵을 게임 모드로 25초간 실행해 초기화 오류와 정상 종료를 확인한다. 패키징은 별도다.

## 버전과 복원

- 프로젝트 버전의 기준은 `Config/DefaultGame.ini`의 `ProjectVersion`이다. 정식 태그는 앞에 `v`를 붙인다. 버전 태그를 만들 때 `python Tools/architecture.py --tag vX.Y.Z`로 일치를 검사한다.
- 기본 브랜치는 `master`다. 이슈별로 브랜치를 나누고 해당 기능의 설계, 구현, 테스트를 함께 커밋한다. 공통 헤더와 바이너리 맵을 동시에 편집할 때는 파일별로 한 세션이 변경을 맡는다.
- 공개 Git에는 자체 소스와 기본 설정, 설계, 검증 도구와 `Content.revision`이 들어간다. 개인 설정, 인증값, 빌드 결과와 게임 자산 원본은 제외된다. **새 PC에서는 공개 저장소만 받아 플레이할 수 없다.** 동일한 버전의 비공개 자산이 필요하다.
- 맵·블루프린트·외부 에셋과 기존 CyanSdk 설치 파일은 로컬 Git 공통 디렉터리 아래 `ew-content.git`에서 별도 관리한다. 원격이 없는 로컬 이력이므로 PC나 로컬 저장소 자체를 잃으면 공개 저장소에서 복구할 수 없다. 여러 Git 워크트리는 이 저장소를 공유한다. 자산 캡처와 복원은 한 번에 한 작업만 실행한다.

```powershell
python Tools/assets.py verify
python Tools/assets.py capture
python Tools/assets.py export --to ../EW-restored-assets
```

`verify`는 현재 자산을 코드가 가리키는 트리와 대조한다. `capture`는 현재 자산 변경을 새 로컬 이력으로 저장하고 `Content.revision`을 갱신한다. 의도한 자산 변경 때만 실행해 해당 파일을 코드와 함께 커밋한다. 이전 버전의 소스를 선택한 뒤 `export`하면 그 버전의 자산을 지정한 새 폴더에 복원한다. 기존 작업 폴더를 덮어쓰지 않는다. 버전을 변경하기 전에는 편집기에서 저장을 마치고 닫는다.
