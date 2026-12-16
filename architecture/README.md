# Entire World 공식 설계도

**FR → DP → System → Implementation** 순서로 요구와 코드를 연결한다. 별도 FT 계층은 두지 않는다. 분류용 상위 FR과 구체적인 결과를 담은 하위 FR을 사용한다.

| 항목 | 이 프로젝트에서의 의미 | 인구 투자 사례 |
|---|---|---|
| FR · Functional Requirement | 플레이어 또는 월드가 관찰할 수 있는 결과 | 인구가 늘면 병력을 더 자주 모집한다 |
| DP · Design Parameter | 선택한 해결 방식 | 생산 간격을 인구로 조정하고 남은 시간을 이월한다 |
| System | 상태나 규칙을 맡는 영역 | Production |
| Implementation | 실제 소스 경로와 핵심 정의 | `ABVHabitat::GetEffectiveProductionCooldown`, `EW::Production::Cooldown` |

## 원본과 변경 범위

- [goals.json](goals.json)은 최상위 FR을 정의한다. [systems](systems/)에는 시스템별로 한 파일이 있다. 시스템 ID가 파일명이다. `owns`는 맡은 상태와 책임, `uses`는 직접 포함하는 다른 시스템의 헤더 경계다.
- `decisions` 한 항목에 하위 FR과 이를 해결하는 주 DP를 둔다. 다른 해결 방식이 필요하면 별도 결정을 추가하고 `related`로 연결한다. 상위 FR은 여러 하위 결정을 묶는다. 구현 파일 하나는 소유 시스템 하나 안에서 여러 결정을 지원할 수 있다. 관련 설계의 연결과 컴파일 의존성은 따로 확인한다.
- `implementation`에는 `Source/` 기준 경로를 쓴다. 진입점은 `파일.cpp#타입::메서드` 형식으로 적는다. 행 번호는 생성 시 찾는다. 코드 링크의 기준은 생성 시점의 Git HEAD다. 커밋 전 변경은 로컬에서 검증할 수 있지만 GitHub 링크는 해당 커밋이 원격에 있어야 열린다.
- [planned.json](planned.json)은 구현을 기다리는 설계다. 구현 경로를 넣지 않는다. 구현을 시작하면 같은 식별자를 해당 시스템 파일로 옮기고 코드·테스트와 함께 반영한다. 기존 BV에서 아군이 수동 명령을 기다리는 동작과 도시별 자동 출정 정책, 전투 맵 전환과 실시간 월드 유지는 각각 구분한다.
- 런타임 타입과 수치의 원본은 C++ 및 데이터 에셋이다. JSON에 C++ 구조나 밸런스 계산을 복사하지 않는다. 생성한 HTML은 편집하거나 커밋하지 않는다.

## 코드 소유권

`Source/brain_in_a_vat/Public/EW/<System>/`은 공개 타입, `Private/<System>/`은 해당 구현을 둔다. 타깃과 모듈 진입점은 Runtime이 관리한다. 기존 UCLASS 이름과 모듈을 유지하므로 설계상의 시스템이 개별 언리얼 모듈을 뜻하지는 않는다.

- Run이 판의 병력 명부, 자원, 웨이브 시계와 전투 정산을 변경한다. Economy는 골드를 별도로 적립하지 않고 기존 블루프린트와 HUD에 지갑 상태를 표시한다.
- Production은 거주지에서 생산한 대기 병력을 명부에 등록한다. City와 Construction의 월드 병력 생성은 공통 진입점을 거친다. 월드 액터와 거주지 명부는 현재 BV의 서로 다른 생산 방식이다.
- Encounter가 전투에 실제로 들어간 병력의 손실을 보고한다. Run에서 해당 손실과 보상을 한 전투 결과당 한 번씩 반영한다. 외부 블루프린트가 생존 명부 전체를 직접 제공하던 기존 입력도 유지한다.
- Orders는 명령·선택·시야·카메라·패널·건설별 파일로 나눈다. 같은 컨트롤러의 공개 헤더를 수정할 때는 해당 구현을 맡은 세션끼리 변경 범위를 확인한다.

## 검증 범위

```powershell
python -X utf8 Tools/architecture.py
python -X utf8 Tools/test_architecture.py
python -X utf8 Tools/test_assets.py
```

검사기는 소스 누락, 중복 소유권, 미등록 헤더 의존성, 잘못된 참조와 지정한 함수 정의의 유실을 잡는다. 헤더 그래프에는 기존 UE 액터 간 상호 참조도 표시된다. 검사기가 게임 동작의 정확성이나 블루프린트 내부 참조, 모든 호출 경로를 증명할 수는 없다. `tests`에 연결한 시나리오는 실제 에디터에서 별도로 실행한다. GitHub Actions는 공개 코드로 가능한 구조 검사와 작은 임시 자산을 사용한 이력·복원 테스트만 수행한다.
