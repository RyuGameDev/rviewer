# Development checklist

| Phase | Implementation | Verification status |
|---|---|---|
| 1 | Frameless window, DPI-scaled native edge handling, aspect geometry and image worker | Geometry, images and all eight WM_NCHITTEST resize regions passed. Physical multi-monitor tests remain open. |
| 2 | Folder scanning, image rotation, touchpad zoom, shortcuts, session window size, fullscreen and multi-file selection | Native resize and pinch handling, displayed zoom pixels, mixed-media navigation and fullscreen restoration passed. A physical touchpad remains to be checked. |
| 3 | In-process libmpv Render API, FFmpeg, hardware settings and track events | Software-decoded fixtures passed. Physical GPU tests remain open. |
| 4 | Transparent responsive overlay, timeline, volume and idle behavior | Displayed pixel, seek, geometry and visibility tests passed. |
| 5 | Preferences, context menu, compact dialogs, error handling and resource cleanup | Automated settings, media error and replacement tests passed. |
| 6 | Explorer registration, Qt deployment, app-local CRT and Inno Setup | In Wine, the installer registered all 23 extensions and uninstall preserved another JPEG handler. The 1.0.0 package also passed machine-wide install and uninstall checks. |
| 7 | Release build, repeated tests, documentation and packaging scripts | MSVC x64 and Linux Release builds passed CTest. The Windows portable ZIP and Inno Setup installer were built. |

Detailed observations and the target-platform acceptance matrix are in [TESTING.md](TESTING.md).
