# HoloView

**English** · [한국어](README.ko.md)

![Windows x64](https://img.shields.io/badge/Windows-x64-0078D4?style=flat-square)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square)
![Direct3D 11](https://img.shields.io/badge/Direct3D-11-128578?style=flat-square)
[![MIT](https://img.shields.io/badge/License-MIT-555?style=flat-square)](LICENSE.txt)

HoloView is a native Win32 image viewer with GPU-accelerated rendering powered by [D3D11ImageView](https://github.com/KommyButterCream/D3D11ImageView). Zoom around the pointer, check pixels at 1:1, then use the arrow keys to move between files.

![HoloView zooms into a fractal, pans to a gradual stop, zooms out, and advances to the next file](assets/holoview-demo.gif)

*Release x64 · Zoom in with the wheel, then drag with the right mouse button. The view coasts to a stop after release. Zoom back out and use the arrow keys to browse.*

## Exploring a 30,000 × 30,000 image

![HoloView zooms from a complete 900 MP wafer into the pattern inside a single chip, pans, and zooms back out](assets/holoview-wafer.gif)

This recording uses **one 900-megapixel PNG** of a synthetic wafer pattern. Watch the view move from the entire wafer down to the detail inside a chip, pan across it, and zoom back out. The title bar shows the original image dimensions.

## Getting started

Keep `HoloView.exe` and `D3D11ImageView.dll` in the same directory. Drop an image onto the window or press **Ctrl + O** to choose a file. If you drop several files, HoloView opens the first one.

You can also pass an image path on the command line.

```powershell
.\HoloView.exe "D:\Images\sample 01.png"
```

## Browsing images

- The title bar shows the filename, original pixel dimensions, and position in the folder.
- Natural sorting keeps numbered files in order, such as `sample1.png → sample2.png → sample10.png`.
- If a file fails to open, the current image stays visible. Press the same arrow key again to skip the failed file.
- Leaving full screen restores the previous window position and size or maximized state.

| Action | Control |
| --- | --- |
| Open / Save as | Ctrl + O / Ctrl + S |
| Paste a bitmap | Ctrl + V |
| Previous / next image | ← / → |
| First / last image | Home / End |
| Zoom around the pointer | Mouse wheel |
| Pan | Right-button drag |
| Fit to window / actual pixels | F / 1 |
| Hide or show the image | V |
| Toggle full screen / exit full screen | F11 / Esc |

### Formats and limits

| Operation | Support |
| --- | --- |
| Open and browse | PNG, JPEG, BMP, TIFF, GIF |
| Save | PNG, JPEG, BMP, TIFF |
| Clipboard | Bitmaps up to 512 MiB after conversion to 32 bits per pixel |

HoloView displays the first frame of GIFs and multipage TIFFs. For filename tracking and folder navigation, open files with Ctrl + O, drag and drop, or the command line. ImageView's built-in context menu does not pass the selected path back to the app.

## Build from source

Use Visual Studio 2026 with **Desktop development with C++**, MSVC v145, and the Windows 11 SDK. HoloView targets Windows x64 and C++20.

1. Place [Core](https://github.com/KommyButterCream/Core), [D3D11Engine](https://github.com/KommyButterCream/D3D11Engine), and [D3D11ImageView](https://github.com/KommyButterCream/D3D11ImageView) in the layout below.
2. Build the library in `D3D11ImageView.slnx` first.
3. Open [HoloView.slnx](HoloView.slnx) and build the matching **Debug x64** or **Release x64** configuration. The build copies the DLL next to the executable.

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

For a custom layout, set the MSBuild property `ImageViewSdkDir` to the configuration directory containing `include/`, the LIB, and the DLL. Set `CoreIncludeDir` to the Core root containing `ShapeType/`.

## Inside the viewer

- [Main.cpp](HoloView/Main.cpp) handles command-line arguments and the Win32 message loop.
- [ViewerWindow.cpp](HoloView/ViewerWindow.cpp) manages asynchronous file opening, folder navigation, and full-screen state.
- [WelcomeLayer.cpp](HoloView/WelcomeLayer.cpp) implements a custom ImageView layer. It draws the empty state with Direct2D and DirectWrite and posts dimension changes from the render thread to the UI thread.

## License

[MIT](LICENSE.txt) © 2026 RYLYNN
