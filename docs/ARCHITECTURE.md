# 아키텍처

`src/main.c` 단일 파일로 구성된 Win32 네이티브 애플리케이션. 외부 라이브러리 없음.

## 진입점 & 게임 루프

`WinMain`에서 윈도우 클래스 등록, 창 생성 후 고정 프레임 루프를 실행한다.

```c
while (running) {
    PeekMessage(...);   // 입력/시스템 메시지 처리
    update(dt);         // 게임 로직
    InvalidateRect();   // WM_PAINT 트리거 -> render()
}
```

`dt`는 `QueryPerformanceCounter`로 측정하며, 60FPS를 유지하도록 `Sleep()`으로 잉여 시간을 소비한다.

## 상태 관리

전역 단일 구조체 `GameState g`에 모든 상태를 보관한다.

- `player` — 위치/크기
- `bullets[MAX_BULLETS]`, `items[MAX_ITEMS]` — 고정 크기 배열, 비활성 슬롯을 재사용 (동적 할당 없음)
- `winW`, `winH` — 현재 창 크기
- 타이머: `shrinkTimer`, `bulletTimer`, `itemTimer`
- 난이도 파라미터: `shrinkInterval`, `bulletInterval`, `bulletBurst`, `bulletSpeed`
- `phase` — `STATE_TITLE` / `STATE_PLAYING` / `STATE_DEAD`
- `bestTime`

## 주요 함수

| 함수 | 역할 |
|---|---|
| `resetGame` | 게임 상태 초기화, 창 크기를 초기값으로 리셋 |
| `spawnBullets` | 화면 가장자리에서 플레이어를 향해 날아오는 탄막 생성 |
| `spawnItem` | 창 확대 아이템 생성 |
| `updateDifficulty` | 경과 시간에 따라 난이도 파라미터 갱신 |
| `update` | 입력 처리, 충돌 판정, 탄막/아이템/창 축소 갱신 |
| `resizeWindow` | `AdjustWindowRect` + `SetWindowPos`으로 실제 Win32 창 크기 변경 |
| `render` | 더블 버퍼링(`CreateCompatibleBitmap` + `BitBlt`)으로 도형 렌더링 |

## 충돌 판정

`rectCircle()` — 사각형(플레이어)과 원(탄막/아이템) 간 충돌을 검사한다.

## 빌드

`build.bat`이 MSVC `cl.exe`로 컴파일한다.

- `/O2 /GS-` — 최적화 + 보안 쿠키 제거 (실행파일 크기 절감)
- `/ENTRY:WinMainCRTStartup` — CRT 시작 진입점 지정
- 링크 라이브러리: `user32.lib`, `gdi32.lib`, `kernel32.lib`만 사용
