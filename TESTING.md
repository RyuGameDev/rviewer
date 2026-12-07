# RViewer verification report

**7 December 2026.** RViewer 1.3.0 was built for Windows x64 using MSVC 19.44.35230, the Windows 10.0.22621.0 SDK, CMake 3.31.8, Qt 6.8.3 and libmpv 0.42.0. Inno Setup 7.1.1 produced the x64 installer. The Windows build and its tests ran under Wine 11 on Debian 13.

## Windows binary verification

| Check | Observed result |
|---|---|
| Executables | Both the viewer and the installer have x86-64 Windows PE32+ GUI headers. |
| Tests | The Windows geometry, viewer and runtime inventory suites passed. The Explorer test opened separate selections and a two-item playlist, switched the active item and closed two windows while keeping the first file open. Linux passed its three suites. |
| Deployed viewer | Qt Test passed all 45 cases including setup and cleanup. The test directory matched all 202 production files and contained the extra test executable and Qt Test DLL. Screen pixels confirmed image and video rendering, including HEVC Main 10. All eight native resize hit codes passed. Audio selection used a virtual output device. |
| Manual window size | Repeated mixed-media navigation preserved the size chosen by mouse wheel or native edge drag. Tests covered portrait, landscape, square and extreme aspect ratios, exact dimensions with aspect lock disabled, move-only and cancelled drags, fullscreen navigation, minimizing during a file change and Ctrl+0 reset. |
| Photo zoom | Tests delivered Qt native pinch sequences and Windows Ctrl+wheel messages, including partial wheel deltas with no physical Ctrl key held. Pixel sampling verified magnification. Checks covered zoom around the pointer, minimum and maximum scale, zoom out, fullscreen, reset on photo changes, Ctrl+0 and ordinary wheel resizing. |
| Rendering environment | A private 1280 × 800 Xvfb display ran with MIT-SHM disabled across sandbox boundaries. The host used Mesa software rendering. No physical video decoder or speakers were present. |
| Runtime inventory | The deployed executable reported 10 image extensions, 13 video extensions, 477 decoder entries, 379 demuxer entries and zero missing requirements. FFmpeg reported git-2026-11-04-baa68e6. |
| Portable ZIP | The archive passed a CRC readback and contained the same 202 files as the staged runtime, including the app-local Microsoft C++ runtime. |
| Previous installer verification | Installed 1.1.0, upgraded to 1.2.0 and installed 1.2.0 again in the default per-user directory. All 202 installed files matched their staged hashes. Both shortcuts and all 23 file registrations were verified. Uninstall removed RViewer and its registrations and preserved an existing JPEG handler. |
| Window-size verification in 1.2.0 | Opened a Unicode JPEG and verified Ctrl+wheel zoom by sampling desktop pixels. Dragged the lower-right corner from 160 × 90 to 112 × 63, then opened an HEVC Main 10 video at 112 × 63. F11 filled the 1280 × 800 display. Opening a portrait PNG kept fullscreen. Leaving fullscreen produced a 63 × 112 window. Previous restored 112 × 63 for the landscape media and Ctrl+0 restored the JPEG to 160 × 90. |

## Earlier Linux checks

The Linux build used GCC 14.2, CMake 3.31.6, Qt 6.8.2, libmpv 0.40.0 and FFmpeg 7.1.5. Its tests opened the production QML scene in Xvfb using Mesa software OpenGL.

| Check | Observed result |
|---|---|
| Final CTest run | Geometry, viewer integration and runtime inventory all passed. Qt Test reported 40 passes, 0 failures and 0 skips, including its setup and cleanup cases. CTest elapsed time was 15.40 seconds on this host. |
| Paused-frame regression | Color bands exposed a vertically inverted frame, and repeated replacement exposed intermittent black paused output in the multipass configuration. The final rendering orientation and single-pass path passed pixel checks. Before expanding the suite, all three CTest entries passed five consecutive runs. |
| Images | JPEG, EXIF-oriented JPEG, alpha PNG, BMP, WebP, TIFF, SVG and multi-size ICO decoded at the expected display sizes. Animated GIF pixels changed between frames. A 15,000 × 400 JPEG kept its original display dimensions with a bounded preview. |
| Native-size geometry | The geometry suite exercised landscape, portrait, square, extreme aspect ratios, a negative-origin monitor, all eight hit regions and 100%, 125%, 150% and 200% scale factors. The window tests verified rotation, centering, mouse-wheel resizing, fitting and exact fullscreen restoration on X11. |
| Navigation | Numeric folder sorting placed image2 between image1 and image10. Mixed selections, wraparound, Unicode paths, spaces, and image and video paths longer than 280 characters passed. |
| Codec and container fixtures | AVC, HEVC, HEVC Main 10, VP8, VP9, AV1, MPEG-2 and MPEG-4 Part 2 decoded. Synthetic files opened across all 13 requested container extensions. Red-band checks sampled the displayed output. A rotated MOV and a 2:1 sample-aspect MP4 produced the expected window shapes. ffprobe identified the Main 10 sample as HEVC Main 10, yuv420p10le. |
| Video interaction | Click-to-seek, precise absolute seek, −10/+30 shortcuts, speed, mute, volume, resume position, play/pause, timed overlay hiding and pointer reveal passed. Hidden controls were disabled. The window geometry stayed fixed through overlay changes. |
| Tracks | Two embedded audio tracks and an embedded subtitle track were enumerated. Audio selection changed, and external SRT and ASS tracks were added. Audible output and subtitle typography were not assessed on this host. |
| Scaling and recovery | Fit, fill, stretch, solid background, preference validation, shortcut collision handling, missing files, invalid video data and 80 rapid replacement requests passed. |
| Hardware settings | Software, automatic copy-back and preferred D3D11 copy-back opened Main 10. The engine reported software decoding on this host. GPU acceleration remains a Windows hardware test. |
| Repeated decoding | In the final run, after 5 alternating Main 10 / large JPEG pairs the process used 240,460 KiB RSS and 20 open descriptors. After 30 pairs it used 255,184 KiB and 20 descriptors. The measurement includes allocator, Qt, mpv and Mesa caches. A long-running Windows leak profile remains open. |
| Shell-style launch on Linux | Two concurrent launches opened separate viewers. The second opened a portrait PNG and a Main 10 MKV as one playlist. Page Down switched to the MKV. Closing the second window left the first JPEG open. Both processes exited with code 0. |
| Windows dependency inputs | Verified the SHA-256 of the official x64 LGPL libmpv archive, read its headers and PE import table, and checked the official Qt 6.8.3 repository metadata for the MSVC base and image-format components. Three translation units also compiled in syntax-only mode against the official libmpv 0.42.0 headers. |
| Packaging source | PowerShell 7.4.13 parsed all scripts. The association generator ran against the runtime report. All 23 extensions had a named OpenWithProgids value, a capability mapping and a correctly quoted open command. |

## Verification on native Windows hardware

Native Windows 10 and 11 desktop tests remain open for physical touchpads, DWM appearance, mixed-DPI monitors, real GPU acceleration and Explorer’s default-app chooser. To check pinch on a laptop, open a photo, place the pointer near a detail and spread two fingers. Pinch inward, repeat in fullscreen and use Ctrl+0 to restore the fitted view. The window bounds should stay fixed throughout the pinch.

| Acceptance items | Windows procedure and expected result |
|---|---|
| 1–4, 10–11, 33–34 | Open the supplied JPEG and portrait PNG. Check square corners and edge-to-edge content on contrasting desktop backgrounds. Rotate in both directions. Verify the file hash before and after. Examine transparent backgrounds, menus, the empty state and error recovery. |
| 5–9, 23–24 | Drag all edges and corners on monitors at 100%, 125%, 150% and 200%, including a monitor left of the primary. Verify native resize cursors, stable opposite anchors, unlocked free resizing, drag-to-move, taskbar placement and work-area fitting. The Windows build of viewer_test also sends WM_NCHITTEST at each edge/corner. |
| 12–16, 20–22 | Play the AVC, HEVC and Main 10 fixtures on clean Windows 10 and 11 without HEVC extensions. Try software, automatic and D3D11 copy-back on Intel, AMD and NVIDIA hardware. Check Media information for the decoder used. Play longer samples, resize during playback, enter and leave fullscreen, and check overlay placement on narrow media. |
| 17–19, 25 | Scrub the timeline, change volume, select audio, add subtitles and navigate mixed files. Drag the timeline past its ends. Open long Unicode paths from Explorer, drag-and-drop, the native picker and a quoted command line. Verify selections containing multiple files. |
| 26–31 | Build and package from PowerShell using the README commands. Run verify-windows.ps1 with the installer in a clean account, then test the all-users scope in a disposable VM. Manually choose RViewer under Open with → Always, double-click a file, and inspect Default apps. Check Start Menu, optional desktop shortcut, Installed Apps, upgrade and uninstall. Defaults and other applications' Open With entries must survive installation and uninstall as managed by Windows. |
| 32 | Repeat navigation and fullscreen toggles for an extended session. Track Windows process handles, private bytes and GPU allocation after warm-up and after closing the viewer. |

The release scripts run CTest before deployment and then run the production-scene test executable again against only the staged runtime. Tests require an unlocked graphical session. The fixture generator is optional because the sample media is included.
