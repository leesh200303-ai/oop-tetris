# 오프닝 컷신 & 스테이지 복구 아트 통합 가이드

## 1. 기능 개요
외부 그래픽 라이브러리(SDL, SFML 등) 없이 **순수 C++17 표준 라이브러리**와 **ANSI 24-bit TrueColor + 유니코드 하프블록(`▀`, `U+2580`)** 조합으로 콘솔 세로 해상도를 2배 확장해 구현했습니다.

* **오프닝 컷신 (전체화면 108×30 셀 → 108×60 픽셀)**: 로고 화면 직후 2컷을 순차 재생합니다. 고정된 만화 일러스트 위에서 밤하늘 별빛만 은은하게 반짝이며, 재생 중 아무 키나 누르면 즉시 스킵됩니다.
  * **1컷 (`METEOR`)**: 평화로운 소인국 마을 위로 거대한 운석이 낙하하는 장면
  * **2컷 (`RUINED_VILLAGE`)**: 운석 충돌로 크레이터와 폐허가 된 소인국 마을
* **인게임 오른쪽 복구 아트 (내부 48×`ROW` 셀 → 48×`ROW*2` 픽셀)**: 테트리스 보드 오른쪽 아트 박스(`artWidth = 52`, 양쪽 벽 제외 내부 48칸)에 스테이지별 복구 건물이 표시됩니다.
  * **스테이지별 건물 순서 (1단계씩 전환)**: Stage 1 **공장**(낮고 넓은 건물) → Stage 2 **분수대**(중앙만 높아짐) → Stage 3 **시계탑**(중앙이 더 높아진 첨탑) → Stage 4+ **왕궁**(전체적으로 크고 웅장한 규모)
  * **단계별 복구 연출**: 줄(`lines`)을 1줄 지울 때마다 밤하늘 아래에서부터 건물이 **한 칸(1행 = 2픽셀)씩** 드러나며, 게임 진행 중 약 240ms마다 밤하늘 별빛만 반짝입니다.

## 2. 파일별 변경 요약

| 파일명 | 상태 | 주요 변경 내용 |
| :--- | :--- | :--- |
| `CutSceneArt.h` | 수정 | 기존 빈 `char[30][108]` 배열을 제거하고, 렌더러 타입·enum·함수 선언만 유지 |
| `CutSceneArt.cpp` | **신규 추가** | 팔레트, 오프닝 2컷, 스테이지 건물 4종, 단계별 클리핑, 하프블록 ANSI 인코더 구현 |
| `CutScene.h` | 수정 | `OpeningSceneId`, 재생 시간, 별빛 갱신 주기를 담는 `CutScene` 클래스 및 `OpeningCutScenes` 배열 정의 |
| `DisplayManager.h` | 수정 | 오프닝 컷신·스테이지 아트 갱신 메서드 선언 및 `revealedRows` 인자, `halfBlockWidth` 감지 멤버 추가 |
| `DisplayManager.cpp` | 수정 | 콘솔 UTF-8/자동줄바꿈 방지, 전각 `▀` 폭 자동 감지, `showOpeningCutScene()`, `updateStageArt()` 구현 |
| `GameManager.cpp` | 수정 | 로고 직후 오프닝 호출, 줄 제거 시 단계별 건물 공개(`calcRevealedArtRows`), 메인 루프 별빛 갱신 연결 |
| `GameManager.h` / `Colors.h` | 변경 없음 | 기존 파일 그대로 유지 |

## 3. 프로젝트 설정 필수 사항
* **`CutSceneArt.cpp` 소스 파일 등록**: Visual Studio 솔루션 탐색기에서 *소스 파일* 필터에 `CutSceneArt.cpp`를 반드시 추가해야 링크 에러(`확인할 수 없는 외부 기호`)가 발생하지 않습니다.
* **C++ 언어 표준**: `inline constexpr`과 `std::clamp`를 사용하므로 프로젝트 속성에서 **C++17 이상**(`/std:c++17`)이 설정되어 있어야 합니다.

## 4. 파일별 추가 함수 및 수정 내역 (이유 포함)

### 4.1 `CutSceneArt.h` & `CutSceneArt.cpp`
* **선언(`.h`)과 구현(`.cpp`) 분리**
  * **이유**: 기존 프로젝트의 OOP 구조(`DisplayManager`, `GameManager`)와 일관성을 맞추고, 헤더 중복 포함 시 컴파일 시간 증가 및 링크 충돌을 방지하기 위함입니다.
* **`StageBuilding buildingFromStage(int stage)`**
  * **내용**: 스테이지 번호를 복구 건물 4단계에 1단계씩 매핑합니다 (`<=1: FACTORY`, `2: FOUNTAIN`, `3: CLOCK_TOWER`, `4+: PALACE`).
  * **이유**: 스테이지가 오를 때마다 다음 복구 건물로 전환하는 규칙을 한곳에서 관리해, 추후 스테이지 수나 건물 순서를 쉽게 조정할 수 있습니다.
* **`PixelBuffer renderOpeningScene(OpeningSceneId scene, int starFrame)`**
  * **내용**: 108×60 픽셀 버퍼에 오프닝 1·2컷을 그리고, `starFrame`에 따라 별빛 위상만 변경합니다.
  * **이유**: 배경과 운석/폐허를 고정해 시인성을 유지하면서 별빛만으로 정적인 만화 컷신 분위기를 살립니다.
* **`PixelBuffer renderStageBuilding(StageBuilding building, int rows, int starFrame, int revealedRows = -1)`**
  * **내용**: 밤하늘과 별빛은 전체 영역(`fullClip`)에 그리고, 건물 렌더링은 `revealClip{ 0, pxH - clampedRows * 2, pxW, pxH }`로 제한합니다.
  * **이유**: 줄을 지울 때마다 밤하늘이 유지된 상태에서 건물만 아래에서부터 한 행씩 자연스럽게 차오르도록 하기 위함입니다. `revealedRows < 0`이면 전체 공개로 동작해 디버깅이나 미리보기에도 활용할 수 있습니다.
* **`std::vector<std::wstring> encodeHalfBlockLines(const PixelBuffer& buf, int cellWidth = 1)`**
  * **내용**: 세로 2픽셀(`yTop`, `yBot`)을 전경색(`\x1b[38;2;...`)과 배경색(`\x1b[48;2;...`)으로 묶어 `L'\u2580'`(`▀`) 문자열로 변환합니다. `cellWidth == 2`일 때는 인접한 가로 2픽셀을 평균내어 절반 글자 수로 리샘플링합니다.
  * **이유**: 기존 `DisplayManager`의 `WriteConsoleW` 출력 방식과 100% 호환되면서, 구형 한글 콘솔에서 `▀`가 2칸(전각)으로 출력돼 줄바꿈이 깨지는 현상을 방지합니다.

### 4.2 `CutScene.h`
* **`CutScene` 클래스 수정 및 `OpeningCutScenes` 상수 배열 추가**
  * **내용**: 기존 `const CutSceneFrame&` 참조 대신 `OpeningSceneId`, `durationSeconds`(2.8초), `starIntervalMs`(220ms)를 보관합니다.
  * **이유**: 컷신 장면 수, 노출 시간, 별빛 반짝임 속도를 데이터처럼 선언적으로 관리할 수 있습니다.

### 4.3 `DisplayManager.h` & `DisplayManager.cpp`
* **Windows SDK 호환 매크로 방어 정의 (`DisplayManager.cpp` 상단)**
  * **추가 코드**: `ENABLE_VIRTUAL_TERMINAL_PROCESSING (0x0004)`, `DISABLE_NEWLINE_AUTO_WRAP (0x0008)`에 대한 `#ifndef` 정의.
  * **이유**: 팀원별 Windows SDK 버전에 따라 해당 상수가 `<Windows.h>`에 미정의되어 컴파일 에러가 나는 것을 막습니다.
* **`int DisplayManager::detectHalfBlockWidth()` (신규, `private`)**
  * **내용**: 생성자에서 `(0, 0)`에 `L"\u2580"`을 1회 출력해 커서 X 이동량(1칸 vs 2칸)을 측정하고 즉시 원복해 `halfBlockWidth`에 저장합니다.
  * **이유**: Windows Terminal(1칸)과 구형 한글 `conhost.exe`(2칸) 모두에서 코드 수정 없이 화면 깨짐을 방지하기 위함입니다.
* **`DisplayManager::DisplayManager()` (수정)**
  * **추가 내용**: `SetConsoleOutputCP(CP_UTF8)`, `SetConsoleMode`에 `DISABLE_NEWLINE_AUTO_WRAP` 플래그 추가, `halfBlockWidth = detectHalfBlockWidth();` 호출.
  * **이유**: 108×30 콘솔의 마지막 줄(30행 108열) 출력 시 자동 줄바꿈으로 전체 화면이 1줄 위로 스크롤되는 현상을 방지합니다.
* **`void DisplayManager::showOpeningCutScene()` (신규, `public`)**
  * **내용**: `OpeningCutScenes`를 순회하며 108×30 전체화면에 컷신을 출력하고, 20ms 간격으로 `_kbhit()`을 폴링해 키 입력 시 즉시 스킵합니다.
  * **이유**: 오프닝 감상을 원하지 않는 플레이어가 기다리지 않고 바로 게임에 진입할 수 있도록 UX를 확보합니다.
* **`showLayout(int stage = 1, int revealedRows = 0)` / `showStageArt(int stage = 1, int starFrame = 0, int revealedRows = 0)` (수정)**
  * **내용**: 기본 인자를 부여해 기존 호출과 호환성을 유지하면서, 테두리 출력 직후 `updateStageArt()`를 호출해 초기 상태를 그립니다.
* **`void DisplayManager::updateStageArt(int stage, int starFrame, int revealedRows = -1)` (신규, `public`)**
  * **내용**: `cout.flush()` 후 테두리는 다시 그리지 않고 오른쪽 내부 영역(`innerX = x + WIDTH`, 폭 48 × 세로 `ROW`)만 덮어씁니다.
  * **이유**: 테두리 깜빡임을 없애고, `std::cout`(`showCells` 등)과 `WriteConsoleW` 혼용 시 버퍼 지연으로 커서 위치가 어긋나는 문제를 막습니다.

### 4.4 `GameManager.cpp`
* **`static int calcRevealedArtRows(int lines, int clearLine)` (신규, 파일 내부 헬퍼)**
  * **내용**: `(std::min)(Util::MAXBOARDROW, (lines * Util::MAXBOARDROW) / (std::max)(1, clearLine))`로 현재 공개할 행 수를 계산합니다.
  * **이유**: 보드 높이(`MAXBOARDROW = 20`)와 목표 라인(`clearLine = 20`)일 때 정확히 **1줄 제거 = 1칸 공개**가 되며, 목표 라인이 다른 스테이지에서도 비율이 깨지지 않도록 일반화했습니다.
* **`GameManager::run()` (수정)**
  * `dm.showLogo();` 직후 `dm.showOpeningCutScene();` 호출 추가 (게임 시작 시 오프닝 컷신 연결).
  * `dm.showLayout(current_stage, 0);`으로 변경 (스테이지 시작 시 0칸 공개된 빈 밤하늘 표시).
  * 메인 루프(`Sleep(30)`)에 `starTick`, `starFrame` 카운터를 추가해 8틱(약 240ms)마다 현재 `revealed` 값을 유지한 채 별빛만 갱신.
* **줄 제거 및 스테이지 전환 처리 2곳 수정** (`setupAugmentCallbacks()`의 `onFillerLineClear`, `processEvents()`의 `case Events::ON_CLEAR_LINE:`)
  * **내용**: `if (lines >= ...)` 스테이지 상승 검사 직후, 매 줄 제거마다 `calcRevealedArtRows()`를 계산해 `dm.updateStageArt(current_stage, 0, revealed);`를 호출합니다.
  * **이유**: 일반 라인 클리어와 필러(증강) 라인 클리어 양쪽 모두에서 줄이 지워지는 즉시 오른쪽 건물이 1칸씩 올라가고, 스테이지 클리어 시 다음 건물(0칸 상태)로 즉시 전환되도록 보장합니다.

## 5. 팀원 인수인계 체크리스트
* **권장 실행 환경**: **Windows Terminal** (글꼴: `Cascadia Mono` 또는 `Consolas`, 창 크기: **108×30 이상**)에서 가장 선명한 1칸 풀 해상도로 출력됩니다.
* **빌드 확인 항목**:
  * `CutSceneArt.cpp`가 프로젝트 *소스 파일*에 포함되어 있는지 확인
  * `GameManager.cpp`와 `DisplayManager.cpp` 파일이 서로 섞여 붙여넣어지지 않았는지 확인
  * C++17 이상 설정 확인
* **건물 전환 기준 커스터마이징**: 스테이지별 건물 매핑을 변경하고 싶을 때는 `CutSceneArt.cpp`의 `buildingFromStage()` 함수 4줄만 수정하면 전체에 반영됩니다.
