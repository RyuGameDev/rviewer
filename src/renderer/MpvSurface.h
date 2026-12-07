#pragma once
#include <QQuickFramebufferObject>
#include "MpvController.h"

class MpvSurface : public QQuickFramebufferObject {
    Q_OBJECT
    Q_PROPERTY(MpvController *source READ source WRITE setSource NOTIFY sourceChanged)
public:
    explicit MpvSurface(QQuickItem *parent = nullptr);
    MpvController *source() const { return m_source; }
    void setSource(MpvController *value);
    Renderer *createRenderer() const override;
signals:
    void sourceChanged();
private:
    MpvController *m_source = nullptr;
};
