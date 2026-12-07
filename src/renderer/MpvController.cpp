#include "MpvController.h"
#include "core/Settings.h"
#include <QDir>
#include <QFileInfo>
#include <cmath>
#include <cstring>

namespace {
enum Property { Time=1, Duration, Paused, Muted, Volume, Speed, Decoder, Codec, Tracks, Params, Eof };
struct Observe { Property id; const char *name; mpv_format format; };
constexpr Observe observed[] = {
    {Time,"time-pos",MPV_FORMAT_DOUBLE},{Duration,"duration",MPV_FORMAT_DOUBLE},
    {Paused,"pause",MPV_FORMAT_FLAG},{Muted,"mute",MPV_FORMAT_FLAG},{Volume,"volume",MPV_FORMAT_DOUBLE},
    {Speed,"speed",MPV_FORMAT_DOUBLE},{Decoder,"hwdec-current",MPV_FORMAT_STRING},
    {Codec,"video-codec",MPV_FORMAT_STRING},{Tracks,"track-list",MPV_FORMAT_NODE},
    {Params,"video-out-params",MPV_FORMAT_NODE},{Eof,"eof-reached",MPV_FORMAT_FLAG}
};
const mpv_node *field(const mpv_node &node, const char *key) {
    if (node.format == MPV_FORMAT_NODE_MAP)
        for (int i=0; i<node.u.list->num; ++i)
            if (!std::strcmp(node.u.list->keys[i],key)) return &node.u.list->values[i];
    return nullptr;
}
int number(const mpv_node &n, const char *key) {
    const auto *v=field(n,key);
    return v && v->format==MPV_FORMAT_INT64 ? int(v->u.int64) : 0;
}
QString textField(const mpv_node &n,const char *key) {
    const auto *v=field(n,key);
    return v && v->format==MPV_FORMAT_STRING ? QString::fromUtf8(v->u.string) : QString{};
}
QByteArray localPath(QString path) {
#ifdef Q_OS_WIN
    path = QDir::toNativeSeparators(QFileInfo(path).absoluteFilePath());
    if (path.size() >= 248 && !path.startsWith("\\\\?\\")) {
        path = path.startsWith("\\\\") ? "\\\\?\\UNC\\"+path.mid(2) : "\\\\?\\"+path;
    }
#endif
    return path.toUtf8();
}
}

MpvController::MpvController(Settings &settings) : m_settings(settings) {
    connect(&settings,&Settings::updated,this,[this](const QString &key) {
        if (!m_handle) return;
        if (key=="volume") setVolume(m_settings.value(key).toDouble());
        if (key=="speed") setSpeed(m_settings.value(key).toDouble());
        if (key=="hwdec") command({"set","hwdec",m_settings.value(key).toByteArray()});
    });
}
MpvController::~MpvController() {
    if (m_handle) { mpv_set_wakeup_callback(m_handle,nullptr,nullptr); mpv_terminate_destroy(m_handle); }
}
bool MpvController::initialize() {
    if (m_handle) return true;
    m_handle=mpv_create();
    if (!m_handle) { emit failed("The bundled playback engine could not start."); return false; }
    for (const auto &[key,value] : QList<QPair<QByteArray,QByteArray>>{
        {"config","no"},{"gpu-dumb-mode","yes"},{"vo","libmpv"},{"idle","yes"},{"keep-open","yes"},{"terminal","no"},
        {"input-default-bindings","no"},{"osc","no"},{"ytdl","no"},{"load-scripts","no"},
        {"autoload-files","no"},{"audio-file-auto","no"},{"sub-auto","no"},
        {"hwdec",m_settings.value("hwdec").toByteArray()},
        {"volume",m_settings.value("volume").toByteArray()},{"speed",m_settings.value("speed").toByteArray()}
    }) {
        // autoload-files is available in recent mpv; the individual file discovery options cover older versions.
        const int rc=mpv_set_option_string(m_handle,key.constData(),value.constData());
        if (rc<0 && key!="autoload-files") {
            mpv_terminate_destroy(m_handle); m_handle=nullptr;
            emit failed("Playback option "+key+": "+mpv_error_string(rc)); return false;
        }
    }
    const int rc=mpv_initialize(m_handle);
    if (rc<0) { mpv_terminate_destroy(m_handle); m_handle=nullptr; emit failed(QString("Playback initialization: ")+mpv_error_string(rc)); return false; }
    for (const auto &p : observed) mpv_observe_property(m_handle,p.id,p.name,p.format);
    mpv_set_wakeup_callback(m_handle,&MpvController::wakeup,this);
    scaling(m_scale);
    return true;
}
void MpvController::wakeup(void *data) {
    auto *self=static_cast<MpvController *>(data);
    if (!self->m_eventsQueued.exchange(true))
        QMetaObject::invokeMethod(self,[self]{self->m_eventsQueued=false; self->drain();},Qt::QueuedConnection);
}
void MpvController::requestFrame() {
    if (!m_frameQueued.exchange(true))
        QMetaObject::invokeMethod(this,[this]{m_frameQueued=false; emit frameRequested();},Qt::QueuedConnection);
}
void MpvController::command(const QList<QByteArray> &args, quint64 id) {
    if (!m_handle) return;
    QList<const char *> raw;
    for (const auto &arg:args) raw.append(arg.constData());
    raw.append(nullptr);
    const int rc=mpv_command_async(m_handle,id,raw.data());
    if (rc<0) {
        if (id==1) { m_busy=false; emit failed(QString("Cannot open video: ")+mpv_error_string(rc)); }
        else emit notice(QString::fromUtf8(mpv_error_string(rc)));
    }
}
void MpvController::open(const QString &path) {
    savePosition();
    ++m_wanted; m_path=path; m_loaded=false; m_position=0; m_duration=0; m_lastSave=0;
    m_decoder.clear(); m_codec.clear(); m_tracks.clear(); m_size={}; m_atEnd=false;
    emit positionChanged(); emit stateChanged(); emit tracksChanged();
    if (initialize()) { emit frameRequested(); pump(); }
}
void MpvController::stop() {
    savePosition(); ++m_wanted; m_path.clear(); m_loaded=false;
    pump(); emit stateChanged();
}
void MpvController::savePosition() {
    if (m_loaded && m_playing==m_wanted) m_settings.savePosition(m_path,m_position,m_duration);
}
void MpvController::renderReady(quint64 epoch,bool ready) {
    if (epoch!=m_renderEpoch) return;
    m_ready=ready; if (ready) pump();
}
void MpvController::renderFailed(quint64 epoch,QString message) {
    if (epoch!=m_wanted) return;
    m_ready=false; if (!m_path.isEmpty()) emit failed(std::move(message));
}
void MpvController::pump() {
    if (m_busy) {
        if (m_playing!=m_wanted && m_started && !m_stopping) { m_stopping=true; command({"stop"}); }
        return;
    }
    if (!m_handle || m_path.isEmpty() || m_playing==m_wanted) return;
    if (m_renderEpoch!=m_wanted) {
        // Wait for the render thread to acknowledge the active item before issuing loadfile.
        m_renderEpoch=m_wanted; m_ready=false; emit frameRequested(); return;
    }
    if (!m_ready) return;
    m_busy=true; m_started=false; m_stopping=false; m_playing=m_wanted;
    // File-local options take effect before playback starts, including a remembered seek position.
    QByteArray options=QByteArray("pause=")+(m_settings.value("autoplay").toBool()?"no":"yes");
    const double resume=m_settings.position(m_path);
    if (resume>0) options+=",start="+QByteArray::number(resume,'f',3);
    command({"loadfile",localPath(m_path),"replace","-1",options},1);
}
void MpvController::drain() {
    for (;;) {
        mpv_event *event=mpv_wait_event(m_handle,0);
        if (event->event_id==MPV_EVENT_NONE) break;
        switch (event->event_id) {
        case MPV_EVENT_START_FILE: m_started=true; pump(); break;
        case MPV_EVENT_FILE_LOADED:
            if (m_playing==m_wanted) {
                // A synchronous property request can block the GUI while mpv waits for its first render.
                mpv_get_property_async(m_handle,(m_playing<<8)|240,"vid",MPV_FORMAT_INT64);
                for (const auto &p:observed)
                    mpv_get_property_async(m_handle,(m_playing<<8)|p.id,p.name,p.format);
            }
            break;
        case MPV_EVENT_GET_PROPERTY_REPLY: {
            if ((event->reply_userdata>>8)!=m_wanted || m_path.isEmpty()) break;
            const auto *p=static_cast<mpv_event_property *>(event->data);
            if ((event->reply_userdata&255)==240) {
                if (event->error<0 || !p->data || *static_cast<int64_t *>(p->data)<=0)
                    emit failed("This file contains no decodable video track.");
                else { m_loaded=true; emit stateChanged(); }
            } else if (event->error>=0) property(*p);
            break;
        }
        case MPV_EVENT_END_FILE: {
            const auto *end=static_cast<mpv_event_end_file *>(event->data);
            m_busy=false; m_started=false; m_stopping=false;
            if (m_playing==m_wanted && end->reason==MPV_END_FILE_REASON_ERROR) {
                m_loaded=false; emit stateChanged();
                emit failed(QString("Cannot decode video: ")+mpv_error_string(end->error));
            }
            pump(); break;
        }
        case MPV_EVENT_COMMAND_REPLY:
            if (event->error<0) {
                if (event->reply_userdata==1) {
                    m_busy=false; m_started=false;
                    if (m_playing==m_wanted) emit failed(QString("Cannot open video: ")+mpv_error_string(event->error));
                    pump();
                } else if (event->reply_userdata==2) emit notice(QString("Playback command: ")+mpv_error_string(event->error));
            }
            break;
        case MPV_EVENT_PROPERTY_CHANGE:
            if (m_playing==m_wanted && !m_path.isEmpty())
                property(*static_cast<mpv_event_property *>(event->data));
            break;
        default: break;
        }
    }
}
void MpvController::property(const mpv_event_property &e) {
    if (!e.data) return;
    const QByteArray name(e.name);
    if (name=="time-pos") {
        m_position=*static_cast<double *>(e.data); emit positionChanged();
        if (std::abs(m_position-m_lastSave)>=10) { savePosition(); m_lastSave=m_position; }
        return;
    }
    if (name=="video-out-params") {
        const auto &node=*static_cast<mpv_node *>(e.data);
        QSize size(number(node,"dw"),number(node,"dh"));
        if (number(node,"rotate")%180!=0) size.transpose();
        if (!size.isEmpty() && m_size!=size) { m_size=size; emit videoSize(size); }
        return;
    }
    if (name=="track-list") {
        const auto &node=*static_cast<mpv_node *>(e.data);
        m_tracks.clear();
        if (node.format==MPV_FORMAT_NODE_ARRAY) for (int i=0;i<node.u.list->num;++i) {
            const auto &n=node.u.list->values[i];
            const auto type=textField(n,"type");
            if (type!="audio" && type!="sub") continue;
            const int id=number(n,"id");
            const auto *selected=field(n,"selected");
            QStringList label;
            for (const char *key : {"title","lang","codec"}) {
                const auto part=textField(n,key); if (!part.isEmpty()) label.append(part);
            }
            m_tracks.append(QVariantMap{{"type",type},{"id",id},{"label",QString::number(id)+"  "+label.join(" · ")},
                {"selected",selected && selected->format==MPV_FORMAT_FLAG && selected->u.flag}});
        }
        emit tracksChanged(); return;
    }
    if (name=="duration") m_duration=*static_cast<double *>(e.data);
    else if (name=="pause") m_paused=*static_cast<int *>(e.data)!=0;
    else if (name=="mute") m_muted=*static_cast<int *>(e.data)!=0;
    else if (name=="volume") m_volume=*static_cast<double *>(e.data);
    else if (name=="speed") m_speed=*static_cast<double *>(e.data);
    else if (name=="eof-reached") m_atEnd=*static_cast<int *>(e.data)!=0;
    else if (name=="hwdec-current") m_decoder=QString::fromUtf8(*static_cast<char **>(e.data));
    else if (name=="video-codec") m_codec=QString::fromUtf8(*static_cast<char **>(e.data));
    emit stateChanged();
}
void MpvController::setNumber(const char *key,double value) { if (m_handle) mpv_set_property_async(m_handle,0,key,MPV_FORMAT_DOUBLE,&value); }
void MpvController::togglePause() {
    if (!m_loaded) return;
    if (m_atEnd) { seek(0,false); command({"set","pause","no"}); }
    else command({"cycle","pause"});
}
void MpvController::toggleMute() { command({"cycle","mute"}); }
void MpvController::seek(double t,bool relative) {
    if (m_loaded && std::isfinite(t)) command({"seek",QByteArray::number(t,'f',4),relative?"relative+exact":"absolute+exact"},2);
}
void MpvController::setVolume(double v) { setNumber("volume",std::clamp(v,0.,100.)); }
void MpvController::setSpeed(double v) { setNumber("speed",std::clamp(v,.25,4.)); }
void MpvController::selectTrack(const QString &type,int id) {
    if (type=="audio" || type=="sub") command({"set",type=="audio"?"aid":"sid",id<0?QByteArray("no"):QByteArray::number(id)},2);
}
void MpvController::addSubtitle(const QString &path) { if (m_loaded) command({"sub-add",localPath(path),"select"},2); }
void MpvController::scaling(QString mode) {
    m_scale=mode;
    command({"set","keepaspect",mode=="stretch"?"no":"yes"});
    command({"set","panscan",mode=="fill"?"1":"0"});
}
