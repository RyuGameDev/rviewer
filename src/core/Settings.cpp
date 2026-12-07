#include "Settings.h"
#include <QCryptographicHash>
#include <QFileInfo>
#include <QDateTime>
#include <QSet>
#include <QKeySequence>
#include <algorithm>
#include <cmath>

namespace {
struct Option { const char *name; QVariant initial; double low = 0, high = 0; QStringList choices; };
const QList<Option> options = {
    {"initialFit",85,25,100}, {"lockAspect",true}, {"edgeWidth",7,3,16},
    {"wheelStep",10,1,40}, {"hideDelay",2000,400,10000}, {"autoplay",true},
    {"rememberPosition",false}, {"hwdec","auto-copy",0,0,{"auto-copy","no","d3d11va-copy"}},
    {"volume",75,0,100}, {"speed",1.0,0.25,4}, {"onTop",false},
    {"background","transparent",0,0,{"transparent","solid","checkerboard"}},
    {"position","current",0,0,{"current","monitor","remember"}},
    {"scaling","fit",0,0,{"fit","fill","stretch"}}, {"fullscreenScaling","fit",0,0,{"fit","fill"}}
};
struct Binding { const char *id, *label, *key; };
constexpr Binding bindings[] = {
    {"rotateLeft","Rotate left","Alt+Left"},{"rotateRight","Rotate right","Alt+Right"},{"rotateReset","Reset rotation","Alt+Up"},
    {"left","Previous image / back 10 s","Left"},{"right","Next image / forward 30 s","Right"},
    {"previous","Previous media","PgUp"},{"next","Next media","PgDown"},{"pause","Play / pause","Space"},
    {"louder","Volume up","Up"},{"quieter","Volume down","Down"},{"mute","Mute","M"},
    {"fullscreen","Fullscreen","F11"},{"escape","Exit fullscreen / close","Esc"},{"open","Open files","Ctrl+O"},
    {"onTop","Always on top","Ctrl+T"},{"fit","Fit window","Ctrl+0"},{"original","Original size","Ctrl+1"},
    {"minimize","Minimize","Ctrl+M"},{"lock","Lock aspect ratio","Ctrl+L"},{"close","Close","Alt+F4"}
};
QVariant normalize(const Option &o, const QVariant &v) {
    if (!o.choices.isEmpty()) return o.choices.contains(v.toString()) ? v : o.initial;
    if (o.initial.typeId() == QMetaType::Bool) {
        if (v.toString() == "true" || v.toString() == "1") return true;
        if (v.toString() == "false" || v.toString() == "0") return false;
        return o.initial;
    }
    bool ok = false;
    const double n = v.toDouble(&ok);
    if (!ok || !std::isfinite(n)) return o.initial;
    const double bounded = std::clamp(n, o.low, o.high);
    return o.initial.typeId() == QMetaType::Int ? QVariant(qRound(bounded)) : QVariant(bounded);
}
QString positionKey(const QString &path) {
    const QFileInfo file(path);
    QByteArray id = file.absoluteFilePath().toUtf8() + '\0' + QByteArray::number(file.size()) + '/'
        + QByteArray::number(file.lastModified().toMSecsSinceEpoch());
    return "resume/" + QString::fromLatin1(QCryptographicHash::hash(id, QCryptographicHash::Sha256).toHex());
}
}

Settings::Settings(QObject *parent) : QObject(parent) {
    for (const auto &o : options) m_values[o.name] = normalize(o, m_store.value("preferences/" + QString(o.name), o.initial));
    for (const auto &b : bindings) m_keys[b.id] = b.key;
    // Apply stored keys together so exchanging two shortcuts survives a restart.
    QVariantMap restored;
    QSet<QString> used;
    for (const auto &b : bindings) {
        const QString raw = m_store.value("shortcuts/" + QString(b.id), b.key).toString();
        const QKeySequence key = QKeySequence::fromString(raw, QKeySequence::PortableText);
        const QString canonical = key.toString(QKeySequence::PortableText);
        if (canonical.isEmpty() || key.count() != 1 || used.contains(canonical)) return;
        used.insert(canonical);
        restored[b.id] = canonical;
    }
    m_keys = restored;
}

void Settings::set(const QString &key, const QVariant &v) {
    for (const auto &o : options) if (key == o.name) {
        const auto next = normalize(o, v);
        if (next == m_values[key]) return;
        m_values[key] = next;
        m_store.setValue("preferences/" + key, next);
        emit changed(); emit updated(key);
        return;
    }
}

QVariantList Settings::shortcuts() const {
    QVariantList result;
    for (const auto &b : bindings) result.append(QVariantMap{{"id",b.id},{"label",b.label},{"key",m_keys[b.id]}});
    return result;
}

QString Settings::setShortcut(const QString &id, const QString &text) {
    const auto seq = QKeySequence::fromString(text.trimmed(), QKeySequence::PortableText);
    const auto key = seq.toString(QKeySequence::PortableText);
    if (key.isEmpty() || seq.count() != 1 || !m_keys.contains(id)) return "Enter one shortcut, for example Ctrl+J.";
    if (id == "close" || (key == "Alt+F4" && id != "close")) return "Windows reserves Alt+F4 for Close.";
    for (auto it = m_keys.cbegin(); it != m_keys.cend(); ++it)
        if (it.key() != id && it.value() == key) return "That shortcut is already assigned.";
    m_keys[id] = key;
    m_store.setValue("shortcuts/" + id, key);
    emit shortcutsChanged();
    return {};
}

void Settings::restoreDefaults() {
    for (const auto &o : options) set(o.name, o.initial);
    m_store.remove("shortcuts"); m_store.remove("resume"); m_store.remove("windowCenter");
    for (const auto &b : bindings) m_keys[b.id] = b.key;
    emit shortcutsChanged();
}
QPoint Settings::savedCenter(QPoint fallback) const { return m_store.value("windowCenter", fallback).toPoint(); }
void Settings::saveCenter(QPoint center) { m_store.setValue("windowCenter", center); }
double Settings::position(const QString &path) const {
    return value("rememberPosition").toBool() ? m_store.value(positionKey(path), 0).toDouble() : 0;
}
void Settings::savePosition(const QString &path, double time, double duration) {
    if (path.isEmpty() || !value("rememberPosition").toBool() || duration <= 0) return;
    const auto key = positionKey(path);
    if (time < 2 || duration - time < 3) m_store.remove(key);
    else m_store.setValue(key, time);
}
