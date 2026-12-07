#pragma once
#include <QQuickImageProvider>

class HistoryThumbnail final : public QQuickImageProvider {
public:
    explicit HistoryThumbnail(QString databasePath);
    QImage requestImage(const QString &visit, QSize *size, const QSize &requestedSize) override;
private:
    QString m_databasePath;
};
