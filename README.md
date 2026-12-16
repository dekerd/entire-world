# Entire World

판타지 세계의 도시를 점령하고 공세를 방어하는 언리얼 엔진 전략 게임이다. Project BV의 Git 이력을 이어받았다. 런타임 모듈은 EntireWorld이며 이전 에셋 경로는 Core Redirects로 연결한다.

## 설계도 열기

저장소 루트에서 Python 3.10 이상으로 실행한다. 별도 Python 패키지는 필요 없다.

```powershell
python -X utf8 Tools/architecture.py --html Saved/Architecture.html
python -X utf8 Tools/architecture.py --trace FR-POPULATION
python -X utf8 Tools/architecture.py --trace EWRunBattle.cpp
python -X utf8 Tools/architecture.py --impact FR-BUILD
```

[설계 원본](architecture/)에서 생성한 `Saved/Architecture.html`을 열면 요구사항과 구현을 양방향으로 찾을 수 있다. 선택한 행에서 계약, 코드 링크, 관련 결정, 공개 헤더와 테스트를 확인한다. 변경 전에는 직접·간접 참조와 파일을 공유하는 결정을 검토한다. GitHub Actions의 **EntireWorld-Architecture** 결과물에도 같은 파일이 들어간다. [설계 변경 방법](architecture/README.md)과 [버전 이력](CHANGELOG.md)을 함께 참고한다.

## 빌드

프로젝트 파일의 엔진 연결 버전과 일치하는 UE, Windows SDK, 해당 엔진이 지원하는 MSVC를 사용한다. PowerShell 7에서 아래 명령으로 프로젝트 파일, 에디터와 Win64 Development 실행 파일을 만든다.

```powershell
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
