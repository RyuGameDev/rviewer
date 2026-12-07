#pragma once
#include <guiddef.h>

class QApplication;
inline constexpr CLSID viewerOpenClsid{0x0977e7f1,0x0552,0x4f0a,{0xa2,0x39,0x02,0xc9,0xb6,0xfc,0x50,0x32}};

// Run the local COM server used by Explorer's Open verb on Windows.
int runExplorerServer(QApplication &app, const CLSID &classId = viewerOpenClsid);
