# HoloView

**English** · [한국어](README.ko.md)

![C++20](https://img.shields.io/badge/C%2B%2B20-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Direct3D 11](https://img.shields.io/badge/Direct3D%2011-107C41?style=flat-square)

A native Windows image viewer built on D3D11ImageView.

The project and library configuration are ready. The window and entry point are still pending.
Planned features include a Mica title bar, file opening, drag and drop, zoom and pan.

## Development setup

Use Visual Studio 2026 with Desktop development with C++ (v145) and the Windows 11 SDK.
Build D3D11ImageView first in the matching x64 configuration.

    Workspace/
    ├── Applications/HoloView/HoloView.slnx
    ├── Module/Core/ShapeType/Rect2.h (CoreIncludeDir = Module/Core)
    └── Module/D3D11ImageView/bin/x64/<Debug or Release>/
        ├── include/
        ├── D3D11ImageView.lib
        └── D3D11ImageView.dll

Select Debug or Release in HoloView.slnx. The build copies the DLL beside the executable.
For a custom layout, set ImageViewSdkDir to the directory containing include, LIB and DLL for that configuration.

## License

[MIT](LICENSE.txt)
