# Third-party notices and distribution

RViewer uses shared Qt libraries and the shared libmpv client library. The playback symbols are linked through the DLL's public C ABI. This source package includes RViewer sources, synthetic test media, and license material. Dependency setup retrieves the Windows development binaries separately.

## Qt 6.8.3

The build uses Qt Base, Declarative, SVG, and Image Formats. The matching notice archives in this directory contain upstream license texts, component attribution records and referenced license files from those four **v6.8.3** source trees. The records identify separately licensed code such as libjpeg-turbo, libpng, libtiff, libwebp, text shaping and the SVG implementation. Some records cover optional components in the same modules. Qt modules and tools can have different licenses. The open-source shared-library distribution here uses the LGPL terms available for the deployed modules.

The matching source is available in Qt's release archive. An application distributor using the LGPL must provide the applicable license texts and notices, permit replacement and debugging of modified libraries, supply the corresponding library source through an allowed distribution mechanism, and provide installation information where required. Keep DLLs replaceable in the installed layout. [Qt licensing](https://doc.qt.io/qt-6/licensing.html) · [Qt 6.8.3 module source archives](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/)

## libmpv, FFmpeg and the Windows media DLL

The pinned archive is **libmpv-v0.42.0-x86_64-w64-mingw32-lgpl.zip**. Its SHA-256 is **8e5f77430efc53ef175804ba6618527e3af0448a0dcabf04d3cc72659d1a6fce**. The official release identifies this Windows variant as **LGPLv3**. The mpv source tree also describes GPL and LGPL build choices. The archive's own LGPL text and the upstream Copyright file are included here. [Official v0.42.0 release](https://github.com/mpv-player/mpv/releases/tag/v0.42.0) · [mpv copyright](https://github.com/mpv-player/mpv/blob/v0.42.0/Copyright)

The DLL contains FFmpeg and additional statically linked components. Its embedded FFmpeg version identifies commit **baa68e6**. The actual FFmpeg configuration string extracted from that DLL is in **ffmpeg-configuration.txt**. It includes **--enable-version3**, software video decoders, dav1d, libvpx, libass and Windows graphics support. The generator tools used to encode the test fixtures do not ship in the installer. [FFmpeg source](https://github.com/FFmpeg/FFmpeg/tree/baa68e6) · [FFmpeg legal information](https://ffmpeg.org/legal.html) · [mpv Windows build recipe](https://github.com/mpv-player/mpv/blob/v0.42.0/ci/build-mingw64-full.sh)

**media-dependency-notices.zip** contains attribution and license material for 77 media dependency references. Its index records the upstream, revision or branch, included files, and supplemental notice sources where applicable. The reference list uses the FFmpeg-Builds recipes available on the Windows release build date. The release workflow used a moving build-container tag and some branch checkouts. A few supplemental copyright files come from Debian source-package documentation or another published upstream revision. The index therefore documents notice provenance and has limits as an exact binary bill of materials. [Release workflow](https://github.com/mpv-player/mpv/blob/v0.42.0/.github/workflows/build.yml) · [FFmpeg-Builds recipe snapshot](https://github.com/BtbN/FFmpeg-Builds/tree/c63bb308a1de656b425c132a8102f8fd5389afc5)

For public binary distribution, retain the exact corresponding sources, build inputs and license notices for the specific DLL and its statically incorporated dependencies. Provide those sources alongside the binaries or through another mechanism allowed by the licenses. A replacement libmpv DLL can be used without rebuilding the viewer. Relinking or rebuilding the components inside that DLL also requires their corresponding sources and build information. The exact transitive source archive and the final distributor's source delivery arrangements have not been verified here. Patent licensing for particular codecs depends on the distributor and jurisdiction.

## Windows runtime and assets

The deployment script copies the release CRT DLLs from the licensed Visual Studio x64 **Redist** directory. Microsoft's Visual Studio redistribution terms govern those files. MSVC tools, Qt deployment tools, Python, aqtinstall and the installer compiler stay on the build machine. [Microsoft Visual C++ redistribution](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files) · [Inno Setup license](https://jrsoftware.org/files/is/license.txt)

The RViewer mark, toolbar glyphs and geometric test media were authored for this project. The logo and control glyphs are included as editable source. The test generator uses synthetic color bands, a tone and short subtitle text.
