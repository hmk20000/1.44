# CLAUDE.md

## 프로젝트 개요

**Shrinking Window** — 1.44MB 용량 제한 게임 대회 출품작.

시간이 흐를수록 실제 Win32 게임 창이 줄어드는 2D 탄막 생존 게임. HP 대신 플레이 공간 자체가 자원이다.

- 게임 디자인 상세: [docs/GAME_DESIGN.md](docs/GAME_DESIGN.md)
- 코드 구조: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)

## 빌드

```
build.bat
```

- MSVC(`cl.exe`, VS2019 x64)로 `src/main.c`를 `bin\game.exe`로 컴파일
- `build` 스킬로도 실행 가능

## 핵심 제약 (반드시 준수)

- 언어: C
- 그래픽: Win32 API + GDI만 사용 (이미지/외부 에셋 금지)
- 외부 라이브러리·엔진 사용 금지 (Unity, Unreal, Godot, Electron 등)
- 전체 프로젝트 용량 1.44MB 이하, 실행파일은 수십 KB 수준 목표

## 코드 원칙

1. 단순성 우선
2. 외부 의존성 최소화
3. 동적 할당 최소화 — 고정 크기 배열 + 슬롯 재사용
4. 구조체 기반 데이터 관리
5. 전역 상태 최소화 — 단일 `GameState` 구조체에 통합
6. 실행파일 크기 최소화
