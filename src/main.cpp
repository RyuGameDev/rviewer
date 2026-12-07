#include "core/Session.h"
#include "platform/RuntimeReport.h"
#ifdef Q_OS_WIN
#include "platform/ExplorerOpen.h"
#endif
#include <QApplication>
#include <QMessageBox>
#include <clocale>

int main(int argc,char **argv) {
    configureGraphics();
    QApplication app(argc,argv);
    std::setlocale(LC_NUMERIC,"C"); // libmpv requires a dot decimal separator.
    configureApplication();
    auto args=app.arguments().mid(1);
    if (args.size()==2 && args.first()=="--runtime-report") return writeRuntimeReport(args.last());
#ifdef Q_OS_WIN
    if (args.value(0)=="--explorer-server") return runExplorerServer(app);
#endif
    if (args.value(0)=="--explorer") args.removeFirst();
    Session viewer;
    if (!viewer.show()) {
        QMessageBox::critical(nullptr,"RViewer","The viewer interface could not load. Reinstall RViewer to restore its Qt runtime.");
        return 1;
    }
    if (args.size()==2 && args.first()=="--from-history") viewer.media.openFromHistory(args.last());
    else if (!args.isEmpty()) viewer.playlist.open(args);
    return app.exec();
}
