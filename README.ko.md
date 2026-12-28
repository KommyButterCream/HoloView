# HoloView

[English](README.md) · **한국어**

![C++20](https://img.shields.io/badge/C%2B%2B20-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Direct3D 11](https://img.shields.io/badge/Direct3D%2011-107C41?style=flat-square)

Windows용 C++ 이미지 뷰어입니다. D3D11ImageView로 이미지를 표시할 예정입니다.

현재 프로젝트와 종속성 설정을 마쳤습니다. 실행 진입점과 창은 아직 구현 전입니다.
Mica 제목 표시줄, 파일 열기, 드래그 앤 드롭, 확대 및 이동을 순서대로 추가할 예정입니다.

## 개발 환경

Visual Studio 2026의 C++ 데스크톱 개발 도구(v145)와 Windows 11 SDK를 사용합니다.
D3D11ImageView를 먼저 같은 x64 구성으로 빌드합니다.

    Workspace/
    ├── Applications/HoloView/HoloView.slnx
    ├── Module/Core/ShapeType/Rect2.h (CoreIncludeDir = Module/Core)
    └── Module/D3D11ImageView/bin/x64/<Debug or Release>/
        ├── include/
        ├── D3D11ImageView.lib
        └── D3D11ImageView.dll

HoloView.slnx에서 Debug 또는 Release를 선택합니다. 빌드 후 DLL은 실행 파일 옆에 복사됩니다.
다른 경로를 사용하려면 MSBuild 속성 ImageViewSdkDir에 해당 구성의 include 폴더와 LIB, DLL이 있는 디렉터리를 지정합니다.

## License

[MIT](LICENSE.txt)
