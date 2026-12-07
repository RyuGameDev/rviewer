# RViewer

**Just Media. Nothing Else.**

RViewer opens an image or video in a square-cornered Windows window sized to the media. Drag the media to move the window. Drag an edge or corner to resize. Video controls fade over the picture and appear again when the pointer moves.

After you resize with the mouse, the next photos and videos use that size as a reference for the rest of the session. With **Lock Aspect Ratio** on, the window follows each item's shape so the media fills it edge to edge. Switching from a landscape photo to its portrait counterpart swaps the width and height. Turn the lock off to keep both dimensions fixed. Browsing in fullscreen keeps the viewer fullscreen. **Ctrl+0** returns to automatic sizing.

For photos, spread two fingers on the touchpad to zoom in or pinch them together to zoom out. The photo scales around the pointer inside the current window, including in fullscreen. Ctrl+mouse wheel does the same. Ctrl+0 resets the photo to fit.

## Build the Windows release

The target is Windows 10 version 1809 or later and Windows 11, x64. Use an interactive x64 Windows session for the rendering tests. Install the following developer tools.

| Tool | Version or component |
|---|---|
| Visual Studio 2022 or Build Tools | MSVC v143, **Desktop development with C++**, Windows 10/11 SDK, CMake tools and Ninja |
| CMake | 3.24 or newer |
| Python | 3.10 or newer with the Windows Python launcher |
| Inno Setup | 7.1.1 x64 used for the distributed installer. The script also supports 6.4 and later 6.x releases. |

Run these commands in PowerShell from the extracted project directory. The scripts discover the VS 2022 x64 environment and keep project dependencies under `.deps`.

```powershell
.\scripts\setup-dependencies.ps1
.\scripts\build.ps1
.\scripts\package.ps1
```

The setup script uses a private Python environment and aqtinstall 3.3.0 to install the official Qt **6.8.3 msvc2022_64** distribution with Qt Image Formats. It downloads the official **libmpv 0.42.0 x64 LGPL** SDK, checks SHA-256 and generates an MSVC import library from the DLL's exported C symbols. Internet access is required during dependency setup.

The build script runs release compilation and CTest. Packaging calls `deploy.ps1`, runs `windeployqt --qmldir`, stages the redistributable x64 VC runtime app-locally, probes decoders and demuxers, then executes the viewer tests against the staged DLLs with development paths cleared. Test binaries are removed from the distributable. The installer registers the extensions validated by the staged probe. Build outputs are local to the checkout.

| Output | Path |
|---|---|
| Portable application and runtime | `out/stage/RViewer.exe` and the adjacent files |
| Runtime inventory | `out/stage/runtime-report.json` |
| Staged test output | `out/staged-tests.txt` |
| Installer | `out/RViewer-Setup-x64.exe` |

Use `.\scripts\deploy.ps1` for the portable directory alone. Use `.\scripts\package.ps1 -Iscc 'C:\path\to\ISCC.exe'` for a custom Inno installation. The public CMake preset is `windows-release`. From an initialized MSVC shell it accepts `QTDIR` for the Qt prefix and the libmpv SDK under `.deps/mpv`.

## Open and navigate

- Start RViewer, drop files onto it or press **Ctrl+O**. A single file creates a naturally sorted browsing list from its directory. Multiple selected files form their own list.
- Double-clicking another file in Explorer opens a separate viewer. To browse a particular set together, select the files and press **Enter** once. Each viewer has its own playlist, playback, zoom and window size. **Ctrl+O** opens files in the current viewer.
- From the command line, pass one or more quoted filenames, for example `RViewer.exe "D:\Media\photo 2.jpg" "D:\Media\clip.mkv"`.
- **Page Up** and **Page Down** move between files. **Alt+Left** and **Alt+Right** rotate images after EXIF orientation. **Ctrl+0** fits the current monitor and **Ctrl+1** displays original physical size.
- The video overlay supports accurate seeking, time previews, volume and fullscreen. Narrow windows rearrange the controls. Very small windows put secondary actions under **More**.
- Right-click for file location, path copying, window commands, settings, tracks, subtitles and speed. An external SRT or ASS file can also be dropped onto a playing video.
- After installation, select RViewer through Explorer's **Open with** or **Settings → Apps → Default apps**. The installer defaults to the current user. The all-users installation option requests elevation.

The complete keyboard reference is in [SHORTCUTS.md](SHORTCUTS.md).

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
