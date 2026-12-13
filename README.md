# RViewer

**Just Media. Nothing Else.**

RViewer opens an image or video in a square-cornered Windows window sized to the media. Drag the media to move the window. Drag an edge or corner to resize. Video controls fade over the picture and appear again when the pointer moves.

After you resize with the mouse, the next photos and videos use that size as a reference for the rest of the session. With **Lock Aspect Ratio** on, the window follows each item's shape so the media fills it edge to edge. Switching from a landscape photo to its portrait counterpart swaps the width and height. Turn the lock off to keep both dimensions fixed. Browsing in fullscreen keeps the viewer fullscreen. **Ctrl+0** returns to automatic sizing.

For photos, spread two fingers on the touchpad to zoom in or pinch them together to zoom out. The photo scales around the pointer inside the current window, including in fullscreen. Ctrl+mouse wheel does the same. Ctrl+0 resets the photo to fit.

## Build from source (Windows x64)

Prebuilt Qt and `libmpv` binaries are not committed to this repository (see `.gitignore`). Instead, the build scripts automatically download, verify, and configure every third-party dependency under `.deps/` before compiling.

The target is Windows 10 version 1809 or later and Windows 11, x64. Use an interactive x64 Windows session for the rendering tests. Install the following developer tools:

| Tool | Version or component |
|---|---|
| Visual Studio 2022 or Build Tools (v17.x) | MSVC v143 (`x86/x64` tools), **Desktop development with C++**, C++ x64 redistributable files (for `deploy.ps1`), Windows 10/11 SDK, CMake tools and Ninja |
| CMake | 3.24 or newer (with Ninja) |
| Python | 3.10 or newer with the Windows `py` launcher (`py -3`) |
| Inno Setup | 7.1.1 x64 used for the distributed installer (optional; only needed for `package.ps1`, also supports 6.4+) |

### Quick build (recommended)

Clone the repository and run these commands in PowerShell from the repository root (or extracted source directory). The scripts discover the VS 2022 x64 environment automatically via `vswhere.exe` and keep downloaded dependencies under `.deps/`:

```powershell
git clone https://github.com/RyuGameDev/rviewer.git
cd rviewer
.\scripts\setup-dependencies.ps1
.\scripts\build.ps1
.\scripts\deploy.ps1   # Optional: creates portable build under out\stage\
.\scripts\package.ps1  # Optional: builds portable stage + out\RViewer-Setup-x64.exe (requires Inno Setup)
```

### What `setup-dependencies.ps1` downloads and prepares

Internet access is required during dependency setup. No pre-installed Qt or `libmpv` is needed:

- **Qt 6.8.3 (`win64_msvc2022_64` + `qtimageformats`)**: Creates a private Python venv at `.deps/python`, installs `aqtinstall==3.3.0`, and downloads the official Qt distribution into `.deps/Qt6.8.3/msvc2022_64`.
- **libmpv 0.42.0 x64 LGPL**: Downloads `libmpv-v0.42.0-x86_64-w64-mingw32-lgpl.zip` from the official `mpv-player/mpv` v0.42.0 release, verifies its SHA-256 (`8e5f77430efc53ef175804ba6618527e3af0448a0dcabf04d3cc72659d1a6fce`), extracts it into `.deps/mpv/`, and generates an MSVC import library (`.deps/mpv/lib/mpv.lib`) from `libmpv-2.dll`'s C exports using `dumpbin` and `lib.exe`.

### Build, test, and package details

`.\scripts\build.ps1` verifies `.deps/mpv/lib/mpv.lib` exists, then runs `cmake --preset windows-release`, `cmake --build --preset windows-release`, and `ctest --preset windows-release`.

Packaging (`.\scripts\package.ps1`) calls `.\scripts\deploy.ps1`, runs `windeployqt --qmldir`, stages the redistributable x64 VC runtime app-locally, probes decoders and demuxers, then executes the viewer tests against the staged DLLs with development paths cleared. Test binaries are removed from the distributable. The installer registers the extensions validated by the staged probe. Build outputs are local to the checkout:

| Output | Path |
|---|---|
| Compiled binaries (CMake build dir) | `out/build/RViewer.exe` |
| Portable application and runtime | `out/stage/RViewer.exe` and adjacent DLLs |
| Runtime inventory | `out/stage/runtime-report.json` |
| Staged test output | `out/staged-tests.txt` |
| Installer | `out/RViewer-Setup-x64.exe` |

Use `.\scripts\package.ps1 -Iscc 'C:\path\to\ISCC.exe'` for a custom Inno Setup installation.

### Manual CMake build (using custom or pre-installed libraries)

If you provide Qt 6.8+ (`Core`, `Gui`, `Quick`, `Widgets`, `Concurrent`, `QuickControls2`, `OpenGL`, `Network`, `Sql` with the SQLite plugin, and `Test` when `BUILD_TESTING=ON`) and the `libmpv` SDK yourself, open an **x64 Native Tools Command Prompt for VS 2022** (or initialize MSVC x64 with `VsDevCmd.bat -arch=x64 -host_arch=x64`) and configure CMake directly:

- Using the `windows-release` preset (expects `QTDIR` and `.deps/mpv`):

  ```powershell
  $env:QTDIR = "$PWD\.deps\Qt6.8.3\msvc2022_64"
  $env:PATH = "$env:QTDIR\bin;$PWD\.deps\mpv;$env:PATH"
  cmake --preset windows-release
  cmake --build --preset windows-release
  ctest --preset windows-release
  ```

- Using custom library paths (`MPV_ROOT` must contain `include/mpv/client.h` and `lib/mpv.lib`, with `libmpv-2.dll` and Qt DLLs on `PATH` at runtime; pass `-DBUILD_TESTING=OFF` to skip test targets):

  ```powershell
  cmake -S . -B out/build -G Ninja -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_PREFIX_PATH="C:\Qt\6.8.3\msvc2022_64" `
    -DMPV_ROOT="C:\path\to\mpv-sdk" `
    -DBUILD_TESTING=ON
  cmake --build out/build
  ctest --test-dir out/build --output-on-failure
  ```

## Open and navigate

- Start RViewer, drop files onto it or press **Ctrl+O**. A single file creates a naturally sorted browsing list from its directory. Multiple selected files form their own list.
- Double-clicking another file in Explorer opens a separate viewer. To browse a particular set together, select the files and press **Enter** once. Each viewer has its own playlist, playback, zoom and window size. **Ctrl+O** opens files in the current viewer.
- From the command line, pass one or more quoted filenames, for example `RViewer.exe "D:\Media\photo 2.jpg" "D:\Media\clip.mkv"`.
- **Left / Right** or **Page Up / Page Down** move between images and videos. **Alt+Left / Alt+Right** rotate either media type in quarter turns. **Ctrl+0** fits the current monitor and **Ctrl+1** displays original physical size.
- The video overlay supports accurate seeking, time previews, volume and fullscreen. Narrow windows rearrange the controls. Very small windows put secondary actions under **More**.
- Right-click for file location, path copying, window commands, settings, tracks, subtitles and speed. An external SRT or ASS file can also be dropped onto a playing video.
- After installation, select RViewer through Explorer's **Open with** or **Settings → Apps → Default apps**. The installer defaults to the current user. The all-users installation option requests elevation.

The complete keyboard reference is in [SHORTCUTS.md](SHORTCUTS.md).

## Viewing history

Each window saves only the last photo or video it successfully displayed when you close it. Browsing through a folder leaves intermediate files out of history. Each file has one entry, grouped by the local date you last closed it.

Choose **History** below **Open files…** on the start screen or in the upper-right corner while viewing media. In compact windows, look for the clock with a backward arrow. In compact video windows it sits at the left of the playback controls.

- Select an entry to restore its window position, size and rotation. Use **×** to remove that entry.
- Beside a date, the overlapping windows icon opens that day's files in separate windows. The trash icon asks you to confirm clearing just that day's history.
- At the top, **Open all** and **Delete all…** apply to every date.

Removing history clears the selected records and their locally generated thumbnails. Your media files stay on disk.

## Media and preferences

Qt decodes JPEG, PNG, WebP, animated GIF, BMP, TIFF, ICO and SVG. An image worker applies EXIF orientation and decodes animated frames on demand. The viewer keeps original dimensions for geometry while bounding raster previews to 4,096 pixels per side and 16 megapixels. Qt's decoder allocation limit is 192 MiB. Some formats require a whole-image decode and can report a memory-limit error. Transparent, solid and checkerboard backgrounds are available.

libmpv embeds FFmpeg and draws into a Qt Quick OpenGL framebuffer. The video item fills the window independently of the overlay. Its single-pass OpenGL path keeps paused frames visible during resizing and file replacement. Video scaling is bilinear. The playback settings offer automatic copy-back, software decoding and D3D11 copy-back. **File → Media information** reports the hardware decoder actually reported by mpv. Software HEVC decoding uses the bundled engine.

The container list includes MP4, MKV, MOV, AVI, WebM, M4V, MPEG, MPG, FLV, WMV, TS, M2TS and 3GP. The release inventory requires H.264, HEVC, VP8, VP9, AV1, MPEG-2 and MPEG-4 Part 2 decoders. Content within a container determines which streams can play.

Preferences use QSettings. The default fit is 85% of the current monitor work area with aspect lock enabled. Playback-position persistence is opt-in. The resume key includes the path, file size and modification time. Viewing and rotating leave the original file intact.

## Verify a Windows installation

On a clean Windows test account, this command installs the per-user package, reruns it as an upgrade, checks the runtime and associations, opens a Unicode filename, and verifies uninstallation.

```powershell
.\scripts\verify-windows.ps1 -Installer .\out\RViewer-Setup-x64.exe
```

For an existing installation, use `-InstalledPath` with its installation directory. Live Explorer default selection, monitor transitions and GPU checks are described in [TESTING.md](TESTING.md).

## Implementation references

- Explorer delivers the selected shell items together through the registered Open verb. RViewer creates a viewer for each invocation and also accepts direct command-line launches. [Microsoft DropTarget verb sample](https://learn.microsoft.com/en-us/windows/win32/shell/samples-droptargetverb) · [Microsoft verb selection model](https://learn.microsoft.com/en-us/windows/win32/shell/how-to-employ-the-verb-selection-model)
- Windows delivers compatible Precision Touchpad zoom gestures to desktop apps as wheel input. RViewer preserves the Ctrl flag carried in that message and also handles native Qt pinch scale deltas. [Microsoft Precision Touchpad input](https://learn.microsoft.com/en-us/windows/win32/input-precisiontouchpad/precision-touchpad-portal) · [Windows gesture commands](https://learn.microsoft.com/en-us/windows/win32/wintouch/windows-touch-gestures-overview) · [WM_MOUSEWHEEL](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-mousewheel) · [Qt 6.8 PinchHandler](https://doc.qt.io/qt-6.8/qml-qtquick-pinchhandler.html)
- The native handler returns all eight resize hit codes, reads signed screen coordinates and changes the proposed sizing rectangle in place. Qt applies the per-monitor DPI change. [WM_NCHITTEST](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-nchittest) · [WM_SIZING](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-sizing) · [WM_DPICHANGED](https://learn.microsoft.com/en-us/windows/win32/hidpi/wm-dpichanged)
- Windows reports completion of an interactive move or resize. RViewer remembers the final client dimensions in Qt's device-independent pixels after a resize. [WM_EXITSIZEMOVE](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-exitsizemove) · [Qt high DPI](https://doc.qt.io/qt-6/highdpi.html)
- DWM attributes request square corners and suppress the visible border on Windows versions that implement those attributes. [DWM window attributes](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ne-dwmapi-dwmwindowattribute)
- The renderer hands item state across Qt's synchronization phase, renders on the scene graph thread and uses queued callbacks for engine events. [Qt framebuffer renderer](https://doc.qt.io/qt-6/qquickframebufferobject-renderer.html) · [Qt 6.8.3 framebuffer implementation](https://github.com/qt/qtdeclarative/blob/v6.8.3/src/quick/items/qquickframebufferobject.cpp) · [mpv Render API](https://github.com/mpv-player/mpv/blob/v0.42.0/include/mpv/render.h) · [mpv OpenGL requirements](https://github.com/mpv-player/mpv/blob/v0.42.0/include/mpv/render_gl.h)
- Display sizes use transformed image dimensions or mpv's aspect-corrected output dimensions plus rotation. [QImageReader](https://doc.qt.io/qt-6/qimagereader.html) · [mpv properties](https://github.com/mpv-player/mpv/blob/v0.42.0/DOCS/man/input.rst)
- The installer writes application-owned ProgIDs and capabilities and adds named values to shared Open With keys. [Microsoft application registration](https://learn.microsoft.com/en-us/windows/win32/shell/default-programs) · [Qt for Windows deployment](https://doc.qt.io/qt-6/windows-deployment.html) · [Inno Setup registry entries](https://jrsoftware.org/ishelp/topic_registrysection.htm)

Third-party notices and redistribution details are included in [licenses/NOTICES.md](licenses/NOTICES.md).
