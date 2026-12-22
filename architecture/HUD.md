# Frontier HUD 설계도

## 턴제 경영 모드의 영지

화면 설계 36과 37은 `-EWRealm`에서 사용한다. `FRealmSite`의 수비대와 소속 도시로 상태를 결정한다.

| 상태 | 지도와 창 | 입력과 처리 |
| --- | --- | --- |
| 미발견 | 지도와 미니맵에서 숨긴다. | 클릭 영역을 만들지 않는다. |
| 수비 중 | 지도에 수비대 수를 표시한다. | 영웅을 선택하고 영지를 우클릭한다. 도착 후 교전 또는 이탈한다. 교전을 택하면 배치 후 전투 시작을 눌러 실시간으로 싸운다. |
| 해방 | 하단에 영지 효과와 이주에 필요한 인구, 관할 성의 여유 인구를 표시한다. 적 관할이면 점령 필요 여부만 알리고 미발견 성의 이름은 숨긴다. | 승리 직후 또는 영지 좌클릭으로 연다. `Site → Town` 쌍에 `Settle`을 보내고 처리 시점에 관할과 인구, 소유권을 다시 검사한다. |
| 편입 | 도로가 연결되고 지도에 소속 도시의 색을 표시한다. | 영지를 선택해 소속을 확인한다. 도시의 성 병력 옆 영지 버튼으로 해당 도시의 효과와 조합 진행도를 연다. |

### 특화 건물

도시 발전 상단의 특화 건물 버튼은 상세 창을 연다. 네 건물의 효과와 비용을 나란히 비교하고, 하나를 골라 착공한다. 카드 선택만으로 비용이 들지 않는다. 건설 중인 건물은 도시 전경에서 바로 열리고 상세 창의 ×는 도시 발전으로 돌아간다. 완공 이후 같은 자리에는 선택한 건물 이름이 남는다.

### 탐험 보상

영웅을 선택하고 발견한 중립 장소를 우클릭하면 이동한다. 도착 시 실제 방문 영웅과 장소를 한 쌍으로 묶는다. 왼쪽에는 즉시 사용, 오른쪽에는 그 영웅이 장착할 아이템이 있다. 닫으면 미선택 상태를 유지한다. 수령한 아이템은 영웅을 더블클릭해 소지품에서 확인한다.

### 독립 거점과 모집

이번 지도에 배치되고 해금된 부대만 모집 창에 나타난다. 현재 성의 기본 유닛과 함께 최대 다섯 항목이다. 거점 표식은 건물 삽화, 모집과 편성은 같은 유닛의 전신 그림을 쓴다. 치료는 녹색 십자와 회복량으로, 감속은 발밑의 푸른 고리로 보인다.

| 조작 | 결과 |
| --- | --- |
| 발견한 거점 좌클릭 | 거점 그림, 수비 유닛, 인원, 특성을 확인한다. |
| 영웅 선택 후 거점 우클릭 | 현장에서 수비대를 보고 이탈하거나 배치와 실시간 교전을 시작한다. |
| 승리 후 아군 성에서 모집 열기 | 모집창 아래 유닛 목록에 승리한 거점의 유닛이 추가된다. 기본 유닛만 있을 때는 목록을 접는다. |
| 유닛을 선택하고 모집 | 해당 도시 단계, 남은 주간 인원, 주민 수와 금고로 수량을 제한한다. 유닛별 특성은 모집 화면과 슬롯 우클릭으로 확인한다. |

`FRealm::Yield`가 도시별 효과를 합산한다. 모집, 공성, 방어와 영지 교전은 `FRealm::UnitStats`로 출신 도시의 전투 효과를 적용한다. 영지에 소유 세력을 따로 저장하지 않는다. 곡창 지대는 밀밭과 풍차, 기사단은 목장과 기사단 성채, 철의 왕국은 철광산과 대장간을 같은 성에 한 곳씩 편입하면 활성화된다.

아군 도시 창에서는 왼쪽 열에 도시 기능과 방문 영웅의 기능을 위아래로 구분한다. 도시 그림은 원본 비율을 유지하며 남은 공간을 채운다. 주둔군은 아래쪽에 고정하고 영지 버튼과 성 병력 합계를 8칸 왼쪽에 놓는다.

## 기존 라운드 모드

경영 → 병력 차출 → 방어전 → 결과 확인이 한 라운드다. 캠페인이 단계를 소유한다. 경영 중 `SwitchMap`은 병력 현황을 열고 닫는다. 차출 단계부터 결과를 확인할 때까지 전장 화면을 유지한다.

| 화면 | 그릴 때 읽는 값 |
| --- | --- |
| 라운드 표시줄 | `Battlefront.Pressure → ReadFrontStatus → InspectFront`가 `FFrontBar`에 단계, 라운드, 시계, 전선 위치와 배속을 제공한다. |
| 병력 현황·차출·결과 | `ReadFront`가 `FFrontView`에 도시별 주둔·차출·전사 인원과 부대 수를 담는다. |
| 방어전 | `ReadField`가 `FFieldView`에 전투 부대와 타격 목록을 참조로 전달하고 슬롯별 생존 인원을 계산한다. |

방어전 중에는 자원 표시줄과 탐험 지도 갱신을 생략한다. 라운드 모드는 기존 도로·군단 모드의 침공 예보를 조회하지 않는다. 부대 위치는 프레임마다 한 번 투영해 그림자, 전신 그림, 인원과 피해 표시가 공유한다.

`SetLevy`는 출전 예정 인원을, `SetRanks`는 도시별로 나눌 부대 수를 변경한다. `FBattlefront`가 양측 각각 최대 8칸, 한 부대당 최소 한 명을 보장한다. `NextRound`로 출전을 확정할 때 도시별 주둔군에서 차출한다. 방어전 동안 경영 시계는 멈추고 `FBattlefront`가 0.05초마다 평면상의 이동과 동시 공격을 처리한다. `BuildArena`와 이동 판정은 두 바위의 위치를 공유한다. `DrawField`는 카메라로 각 부대의 발 위치를 투영하고 전신 그림, 진영색, 생존 인원과 체력을 표시한다. 전투가 끝나면 도시별로 차출 인원에서 전사자를 뺀 만큼 한 번만 복귀한다.

[화면과 명령](blueprint/frontier.rs)은 Core Architecture v2.2.0으로 선언한다. [화면 계층과 설계 결정](systems/Frontier.json)의 `screen`은 화면 이름, 표시 데이터 타입과 상위 화면을 지정한다. 군단 모드에서 아군 도시의 하위 영역은 `Management`다. `Deployment`는 도로 실험 모드에서 도시 출정만 처리한다. 도시와 영웅이 함께 필요한 상호작용은 대상 도시의 소유권에 따라 `HeroCity`와 `SiegePanel`이 나누어 맡는다.

```text
Frontier HUD
├─ Battlefront       라운드 시계, 차출, 방어전, 도시별 결과
├─ ResourceBar       자원, 영토, 시간, 배속과 재시작
├─ WaveForecast      출발한 침공군의 일회성 경보
├─ WorldMap          시야, 도시, 영웅, 이동 병력과 전투
├─ Minimap           발견한 지형, 전선과 카메라 위치
├─ CityPanel         아군 도시 전경, 주둔군, 고유 유닛과 모집 진행률
│  ├─ Deployment     도로 실험 모드의 수동·반복 출정
│  └─ Management     인구, 성벽, 정찰망과 사상
├─ EnemyCityPanel    적 방어, 점령 보상과 해금 유닛
├─ HeroCity          선택한 영웅과 아군 도시의 병력 교환 및 방문
├─ SiegePanel        선택한 영웅과 적 도시의 병력 비교 및 공성 출발
├─ UnitDetails       유닛 등급 비교와 골드 강화
├─ HeroPanel         영웅 선택과 스택 분할·합병
├─ BattlePanel       진형, 실시간 전투, 주문과 결과 확인
└─ ArmyPanel         부대 상세 정보와 진군 정지·재개
```

## 화면 한 곳을 수정할 때

| 변경 대상 | 책임 위치 |
|---|---|
| 화면 배치와 개별 버튼 | [HUD 폴더](../Source/EntireWorld/Private/Frontier/HUD)의 `EW<화면 이름>.cpp` |
| 화면에 넘길 값과 시야 필터 | [표시 데이터](../Source/EntireWorld/Private/Frontier/HUD/EWHUDViews.h)와 [조회 코드](../Source/EntireWorld/Private/Frontier/HUD/EWHUDViews.cpp) |
| 화면 전환과 그리기 순서 | [EWFrontierHUD.cpp](../Source/EntireWorld/Private/Frontier/EWFrontierHUD.cpp) |
| 클릭, 단축키와 편성 중인 인원 | [EWHUDInput.cpp](../Source/EntireWorld/Private/Frontier/HUD/EWHUDInput.cpp)와 병력 배정 영역 |
| 게임 상태를 읽거나 변경하는 명령 | [Rust 설계도](blueprint/frontier.rs)와 [언리얼 연결부](../Source/EntireWorld/Private/Frontier/EWCampaignBinding.cpp) |
| 실제 입력을 재현하는 개발용 검사 | [EWHUDChecks.cpp](../Source/EntireWorld/Private/Frontier/HUD/EWHUDChecks.cpp) |

## 한 프레임의 데이터 흐름

공통 HUD가 선택 대상을 확인한 뒤 화면별 읽기 자료를 만든다. 전장과 미니맵은 같은 발견 목록을, 중앙 알림과 미니맵은 실제로 출발한 침공군 목록을 공유한다. 침공군 위치만 안개 속에서도 미니맵에 남고, 정찰망은 병력과 경로를 추가한다. 게임 스레드에서 한 번 그리는 동안만 참조가 유효하다. 다음 프레임으로 넘길 선택 정보는 식별자로 보관한다.

Core Architecture는 사용자 명령과 자원 요약, 침공 정보, 미니맵 기준점, 주둔 현황 조회의 타입과 허용 효과를 검사한다. 안개 텍스처와 가변 길이의 부대 목록 등은 C++에서 읽기 전용으로 구성한다. 표시 파일에서 직접 캠페인 세션에 접근하면 설계 검사가 실패한다.

## 유닛 상세와 하단 패널

군단 모드의 영웅, 적 도시와 진군 부대 패널은 미니맵의 위아래 경계인 `DockTop`과 `DockBottom`을 공유한다. 부대 칸과 초상화는 그려진 위치에 우클릭 대상을 등록한다. 병력 드래그와 전장 배치, 주문 조준의 취소가 상세 조회보다 우선한다.

독립 창 `UnitDetails`는 주둔군, 편성 슬롯, 진군 중인 침공군과 전장 유닛을 구분한다. `ReadUnit`은 현재 대상의 식별자에서 표시 값을 읽는다. 창이 열려 있는 동안 배경으로 명령을 전달하지 않는다. 전투가 시작되거나 대상이 사라지면 창을 닫는다.

`UpgradeUnit`은 출신 도시 식별자를 인수로 받는다. 선택된 도시와 영웅은 유지한다. `FCityState::ImproveUnit`이 소유권과 한도, 골드 지불을 확인한 뒤 유닛 강화 단계를 올린다. 편성 때 기록한 병력 등급과 사상, 지도력 비용은 유지한다. 적 수비대에는 플레이어의 강화가 적용되지 않는다.

## 지도 화면

상단 자원과 오른쪽 시간 조작은 무엇을 선택하든 같은 자리에 남는다. 왼쪽 초상은 영웅 전환, 왼쪽 아래는 미니맵이다. 적 도시·영웅·이동 부대는 같은 하단 프레임과 닫기 버튼을 공유한다. `Chrome`은 각 영역의 입력을 지도와 분리한다. `Hits`는 매 프레임 다시 만들고 겹칠 때 마지막에 그린 버튼부터 판정한다.

### 그림과 화면 데이터

[게임 용어집](../glossary.md)의 유닛 등급과 강화는 별개다. 도시의 인구 단계가 주둔군의 등급을 정한다. 영웅에게 배정한 부대는 편성 당시의 등급을 유지한다. [FCity::Unit](../Source/EntireWorld/Private/Frontier/EWFrontierCity.cpp)이 출신 도시와 등급별 이름과 기본 능력치를 소유한다. FCity::Profile은 사상과 강화를 반영한다. 전투에 들어갈 때 이 값과 출신 도시, 등급, 강화 단계를 참가자에게 기록한다.

영웅은 원형 초상화, 도시 대표 이미지는 가로 전경, 유닛은 세로 전신 카드로 그린다. 아군 도시 하단 중앙에서는 두 주체의 신원과 상태를 위에 고정하고 아래 두 부대 영역 사이에서만 드래그한다. 왼쪽에는 선택한 도시로 복귀 가능한 병력을 등급별로 모아 보여 준다. 군단 총원에는 다른 도시 출신도 포함한다.

비공개 자산 `HUDArt`에서 `T_FrontierAtlas`는 영웅과 주문에, `T_CastleViews`는 도시 7곳의 대표 그림에 쓴다. 브랜포드 도시 상세의 단계별 전경은 별도로 유지한다. 도시 7곳의 5개 등급은 `T_UnitBodiesA`와 `T_UnitBodiesB`에, 파수꾼과 침공군 3종은 `T_FieldBodies`에 있다. `UnitArt`로 출신 도시와 등급에 맞는 그림을 찾고 [BodyTiles](../Source/EntireWorld/Private/Frontier/HUD/EWHUDStyle.h)의 픽셀 범위로 무기와 탈것까지 비율을 유지해 표시한다. 전투와 상세 조회는 같은 그림을 쓴다.

원본과 생성 프롬프트는 `HUDArt/Source`에 있다. 변경 후 [ImportUnitTiers.py](../Tools/ImportUnitTiers.py)를 언리얼 Python 명령으로 실행한다. 원화 크기와 각 그림의 경계가 맞는지 `-EWUnitOrders`로 확인하고 자산 버전을 갱신한다.

## 도시와 영웅 선택

월드맵은 왼쪽 버튼을 놓을 때 클릭을 확정한다. 누른 위치에서 6 화면 단위보다 멀리 움직이면 카메라만 이동한다. 미니맵과 패널에서 시작한 입력은 지도 이동에 쓰지 않는다.

아군 도시를 좌클릭하거나 우클릭하면 월드맵, 영웅 목록과 미니맵을 숨긴다. `TownScene`은 전경과 상태, `ManagePanel`은 양쪽 성장·사상 영역, `InteractionPanel`은 중앙 하단의 병력 배정을 담당한다. 적 도시 좌클릭은 기존 정찰 패널을 연다. 영웅 상세는 능력과 편성을 다루며 선택 도시를 입력으로 받지 않는다. 영웅 선택은 월드에서만 가능하다.

아군 도시를 좌클릭하면 `OpenTown`으로 도시만 연다. 멀리 있는 영웅의 명령은 바꾸지 않고 `GarrisonPanel`에서 주둔군과 유닛 정보를 보여준다. 선택한 영웅이 방문하면 병력 배정으로 전환한다. 아군 도시를 우클릭하거나 적 도시에 공성을 준비하면 `OpenInteraction`이 선택 영웅 ID, 대상 도시 인덱스, 개방 시점의 소유권을 `FHeroCityPair`에 고정한다. 배경의 선택 패널과 영웅 목록은 숨기고 창의 입력만 등록한다. 매 프레임과 명령 처리 시에 대상이 여전히 유효한지 검사한다. 영웅 교체, 도시 소유권 변경, 전투 진입, 판 종료 또는 재시작 시 창과 드래그를 해제한다.

- [HeroCity](../Source/EntireWorld/Private/Frontier/HUD/EWHeroCity.cpp)는 아군 도시에 사용한다. `ReadInteraction`이 두 객체의 거리와 지도력, 배정 및 복귀 한도를 계산한다. 드롭 시 다시 계산해 `HeroCity.Enlistment → Transfer`로 전달한다. 멀리 있는 영웅은 `HeroCity.Visit → VisitCity`로 이동한다.
- [SiegePanel](../Source/EntireWorld/Private/Frontier/HUD/EWSiegePanel.cpp)은 적 도시에 사용한다. `ReadSiege`는 왼쪽의 공격대 편성과 오른쪽의 성벽 및 수비대를 갱신한다. 수비대 구성은 전투와 같은 `FCity::GuardStacks()`를 사용한다. `SiegePanel.Attack → VisitCity`로 출발한 뒤 실제 교전 시점의 병력으로 싸운다.

두 화면의 명령은 `HeroCityTarget`에 양쪽 ID와 소유권을 함께 보낸다. 명령을 실행하기 위해 월드의 선택 영웅이나 선택 도시를 바꾸지 않는다.

`PointerAt`은 입력과 같은 히트 영역 및 창 우선순위를 사용한다. 진형 배치와 마법의 커서와 실행은 각각 `FEncounter::Placement`와 `FEncounter::CanCast`로 판정한다. [커서 그리기](../Source/EntireWorld/Private/Frontier/HUD/EWHUDCursor.cpp)는 결정된 모양만 받는다.

브랜포드 전경의 번호는 인구 단계다. 텍스처는 비공개 자산 이력의 `Content/Levels/FrontierArt/Branford`에 보관한다.

### 도시 전경과 음악

아군 도시에서는 월드 카메라 입력을 막고 월드 시간, 자원, 침공 경보와 속도 조절은 유지한다. 화면을 열 때 소유권과 도시 선택을 맞추고 같은 대상에 대한 명령만 허용한다. 유닛 상세를 닫으면 같은 도시에 머문다. 전투 진입, 소유권 변경, 영웅 전환, 재시작 또는 퇴장 시 교환 입력을 해제하고 음악을 페이드아웃한다.

`Content/Levels/FrontierArt/Towns/Source`에 브랜포드 이외 6개 도시의 전경과 프롬프트, 도시 순서대로 7곡의 스테레오 음원과 작곡 스크립트를 보관한다. [ImportCityScenes.py](../Tools/ImportCityScenes.py)로 전경을 UI 텍스처로, 음악을 반복 재생 가능한 SoundWave로 가져온다. `SetTownMusic`은 도시 단위로 재생하므로 같은 도시 안에서 성장하거나 유닛 상세를 열어도 처음부터 다시 재생되지 않는다.

### 수도의 월드 모델

`AEWFrontierBoard::UpdateCapital`은 브랜포드의 인구 단계를 읽고 지도에 놓인 수도와 경도 경계의 복사본에 같은 메시를 적용한다. 각 메시의 바닥 높이를 지면에 맞춘다. 월드맵은 투영한 지붕까지 클릭 영역을 늘린다. 도시 전경과 월드 모델은 같은 인구 단계를 읽는다.

Kingdom 모델을 갱신할 때는 프로젝트 루트에서 Blender 5.2를 `--background --factory-startup --disable-autoexec --python Tools/PrepareKingdom.py -- <Kingdom_Blender_5.2.zip 경로>`로 실행한다. 농촌, 시장, 요새, 성, 대성당을 각각 하나의 메시로 합친다. 원본의 재질별 기본색과 주변 차폐 음영을 정점에 기록한다. 지도 축척에서 한 픽셀보다 작은 모서리 둥글림은 생략한다. UE PythonScript 명령렛에서 `Tools/ImportKingdom.py`를 실행해 `Saved/Kingdom/Prepared`의 FBX 5개와 공용 정점 색 재질을 `/Game/Levels/FrontierArt/Kingdom`에 가져온다. `-EWCapitalOrders`로 단계별 모델과 재질, 지붕 클릭, 경계 복사본, 재시작을 검증한 뒤 비공개 자산 이력을 갱신한다.

## 전투 중 입력

월드와 전투 화면은 동시에 입력을 받지 않는다. `BattleCommand`는 주문 조준과 진형의 첫 클릭을 HUD 내부에만 기록한다. 화면에서 전장 원점을 뺀 실수 좌표를 진형과 주문이 함께 사용한다. 두 번째 클릭을 받으면 `FSession::Tactical`에서 생성된 화면 계약을 호출한다. `BattlePanel.Report`로 읽은 병력과 마나, 그 프레임의 읽기 전용 전장 데이터를 [전투 화면](../Source/EntireWorld/Private/Frontier/HUD/EWBattlePanel.cpp)에 전달한다.

## 도로 실험 모드 출정 흐름

1. 적 도시에서 출발지를 선택하면 `EnemyCityPanel.Origin → Pick → SelectCity`를 거친다. 전장에서 아군 도시를 선택하면 `WorldMap.City`에서 같은 기능을 호출한다.
2. 출정 방향과 인원 조정은 HUD의 편성 값만 바꾼다. 미발견 방향은 방위로 표시한다.
3. 즉시 출정은 `Deployment.Route → Dispatch`를 거친다. `City.Reserve`가 병력을 확보하고 `Army.SetRoute`가 이동 가능 여부를 판정한다. 경로가 거절되면 `City.Restore`가 부상 수치까지 복구한다.
4. 자동 출정은 `Deployment.AutoRoute → Repeat → City.SetRepeat`로 등록한다. 이미 모인 병력이 충분하면 `Army.Form`이 한 부대를 즉시 편성한다. 이후 생산 시 판정은 [도시 모델](Frontier.md)이 맡는다.
5. 다음 프레임에 `CityPanel.Garrison`이 주둔과 이동 상태를 다시 읽는다. 닫기, 드래그 취소와 미니맵 카메라 이동은 게임 상태를 변경하지 않는다.

## 추적과 검증

저장소 루트에서 다음 명령을 실행한다. 생성된 `Saved/Architecture.html`에서 **HUD 설계도**를 누르면 화면별 계약, 구현 함수, 상위 화면과 하위 영역을 탐색할 수 있다.

```powershell
python -X utf8 Tools/architecture.py --contracts --html Saved/Architecture.html
python -X utf8 Tools/architecture.py --contracts --trace Deployment.Route
./Tools/Build.ps1 Editor -Jobs 2
./Tools/Build.ps1 Frontier -Jobs 2
```

화면을 추가할 때는 설계도의 화면, 대응하는 설계 결정과 표시 타입을 함께 추가한다. 설계 검사는 화면과 동작의 불일치, 끊긴 상위 화면, 표시 함수의 입력 타입 불일치를 거부한다. 실제 클릭 영역과 화면 겹침은 플레이 검사에서 확인한다.

### 성소와 봉헌

영웅과 성소의 교전 창은 같은 수호대 슬롯에서 적의 그림과 수를 읽는다. 부대가 없는 별빛 성소는 이동으로 획득한다. 월식의 정원과 심층의 전당은 각각 전용 전장을 사용하며 전투 전환과 본 전투가 같은 배경을 참조한다. 영웅 소지품에서 성물의 봉헌 도시를 확인한다. 해당 성을 아직 발견하지 않았다면 이름이 노출되지 않는다. 도시 메뉴는 방문 영웅의 소지품과 해당 도시의 봉헌 기록을 확인해 봉헌 버튼을 표시한다.

### 주간 공세

방어 준비에서 PreviewInvasion이 화면의 적 편성을 만들고 전투 배치도 같은 함수를 사용한다. 특수 부대에 포인터를 올리면 특기가 표시된다. 잿빛 군주의 내려찍기 경고는 전장 위치와 피해 반경을 배치 화면의 좌표 변환으로 투영한다. 군주가 지연 주문에 맞으면 실제 공격 대기시간에 맞춰 경고가 늦춰진다.
