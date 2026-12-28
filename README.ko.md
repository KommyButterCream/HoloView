# HoloView

[English](README.md) · **한국어**

![Windows x64](https://img.shields.io/badge/Windows-x64-0078D4?style=flat-square)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square)
![Direct3D 11](https://img.shields.io/badge/Direct3D-11-128578?style=flat-square)
[![MIT](https://img.shields.io/badge/License-MIT-555?style=flat-square)](LICENSE.txt)

HoloView는 [D3D11ImageView](https://github.com/KommyButterCream/D3D11ImageView)의 GPU 가속 렌더링을 사용하는 Win32 이미지 뷰어입니다. 마우스 포인터를 중심으로 확대하고, 원본 픽셀을 확인한 뒤, 방향키로 같은 폴더의 다음 이미지로 이동할 수 있습니다.

![프랙털의 세부를 확대하고 관성 이동이 멈춘 뒤 축소해 다음 파일로 이동하는 모습](assets/holoview-demo.gif)

*Release x64 · 마우스 휠로 확대하고 오른쪽 버튼으로 드래그합니다. 버튼을 놓으면 이동 속도가 서서히 줄어듭니다. 다시 축소한 뒤 방향키로 다음 이미지를 엽니다.*

## 30,000 × 30,000 픽셀 이미지 탐색

![HoloView에서 9억 픽셀 웨이퍼 전체를 개별 칩의 내부 패턴까지 확대하고 이동한 뒤 다시 축소하는 모습](assets/holoview-wafer.gif)

합성 웨이퍼 패턴을 담은 **9억 픽셀(900 MP) PNG 한 장**을 열었습니다. 전체 웨이퍼에서 칩 내부의 미세 패턴까지 확대하고, 옆으로 이동한 뒤 다시 전체 화면에 맞춥니다. 제목 표시줄의 해상도는 원본 이미지 크기입니다.

## 시작하기

`HoloView.exe`와 `D3D11ImageView.dll`을 같은 폴더에 두고 실행합니다. 창에 이미지를 끌어 놓거나 **Ctrl + O**로 파일을 선택하세요. 여러 파일을 한 번에 놓으면 첫 번째 파일을 엽니다.

이미지 경로를 실행 인자로 전달할 수도 있습니다.

```powershell
.\HoloView.exe "D:\Images\sample 01.png"
```

## 이미지 탐색

- 제목 표시줄에서 파일명, 원본 해상도, 폴더 내 순번을 확인할 수 있습니다.
- 같은 폴더의 이미지는 `sample1.png → sample2.png → sample10.png`처럼 숫자 순으로 정렬됩니다.
- 손상된 파일을 열지 못하면 현재 이미지를 유지합니다. 같은 방향키를 다시 누르면 해당 파일을 건너뜁니다.
- 전체 화면을 종료하면 이전 창 위치와 크기 또는 최대화 상태로 돌아갑니다.

| 작업 | 조작 |
| --- | --- |
| 열기 / 다른 이름으로 저장 | Ctrl + O / Ctrl + S |
| 클립보드 비트맵 붙여넣기 | Ctrl + V |
| 이전 / 다음 이미지 | ← / → |
| 첫 번째 / 마지막 이미지 | Home / End |
| 포인터 위치 기준 확대·축소 | 마우스 휠 |
| 이미지 이동 | 마우스 오른쪽 버튼 드래그 |
| 화면 맞춤 / 원본 크기 | F / 1 |
| 이미지 숨기기·표시 | V |
| 전체 화면 전환 / 종료 | F11 / Esc |

### 형식과 제한 사항

| 기능 | 지원 범위 |
| --- | --- |
| 열기 및 폴더 탐색 | PNG, JPEG, BMP, TIFF, GIF |
| 저장 | PNG, JPEG, BMP, TIFF |
| 클립보드 | 비트맵을 32비트로 변환한 크기 기준 최대 512 MiB |

GIF와 여러 페이지로 구성된 TIFF는 첫 프레임만 표시합니다. 파일명과 폴더 탐색이 필요하면 Ctrl + O, 드래그 앤 드롭 또는 명령줄을 사용하세요. ImageView 자체 우클릭 메뉴에서 파일을 열면 앱에 경로가 전달되지 않습니다.

## 소스 빌드

Visual Studio 2026의 **C++를 사용한 데스크톱 개발**, MSVC v145, Windows 11 SDK가 필요합니다. 대상은 C++20, Windows x64입니다.

1. 아래 구조에 맞게 [Core](https://github.com/KommyButterCream/Core), [D3D11Engine](https://github.com/KommyButterCream/D3D11Engine), [D3D11ImageView](https://github.com/KommyButterCream/D3D11ImageView)를 준비합니다.
2. `D3D11ImageView.slnx`에서 사용할 구성으로 라이브러리를 먼저 빌드합니다.
3. [HoloView.slnx](HoloView.slnx)를 열고 같은 구성의 **Debug x64** 또는 **Release x64**로 빌드합니다. 빌드가 끝나면 DLL이 실행 파일 옆으로 복사됩니다.

```text
Workspace/
├── Applications/
│   └── HoloView/
│       └── HoloView.slnx
└── Module/
    ├── Core/
    ├── D3D11Engine/
    └── D3D11ImageView/
        └── bin/x64/<Debug or Release>/
            ├── include/
            ├── D3D11ImageView.lib
            └── D3D11ImageView.dll
```

경로를 변경하려면 MSBuild 속성 `ImageViewSdkDir`에 해당 구성의 `include/`, LIB, DLL이 있는 폴더를 지정하고 `CoreIncludeDir`에 `ShapeType/`을 포함한 Core 루트를 지정합니다.

## 구현 살펴보기

- [Main.cpp](HoloView/Main.cpp)에서 명령줄 인자와 Win32 메시지 루프를 처리합니다.
- [ViewerWindow.cpp](HoloView/ViewerWindow.cpp)에서 파일을 비동기로 열고, 탐색 목록과 전체 화면 상태를 관리합니다.
- [WelcomeLayer.cpp](HoloView/WelcomeLayer.cpp)는 Direct2D와 DirectWrite로 빈 화면을 그리는 ImageView 사용자 정의 레이어입니다. 원본 크기가 바뀌면 렌더 스레드에서 UI 스레드로 메시지를 보냅니다.

## 라이선스

[MIT](LICENSE.txt) © 2026 RYLYNN
