#include "RuntimeReport.h"
#include "core/Playlist.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QSaveFile>
#include <mpv/client.h>
#include <cstring>

namespace {
QString value(mpv_handle *mpv,const char *name) {
    char *str=mpv_get_property_string(mpv,name);
    const auto result=QString::fromUtf8(str?str:""); mpv_free(str); return result;
}
QStringList entries(mpv_handle *mpv,const char *property,const char *key=nullptr) {
    mpv_node n{}; QStringList result;
    if (mpv_get_property(mpv,property,MPV_FORMAT_NODE,&n)<0) return result;
    if (n.format==MPV_FORMAT_NODE_ARRAY)
        for (int i=0;i<n.u.list->num;++i) {
            const auto &entry=n.u.list->values[i];
            if (!key && entry.format==MPV_FORMAT_STRING) result.append(QString::fromUtf8(entry.u.string).split(','));
            if (key && entry.format==MPV_FORMAT_NODE_MAP)
                for (int j=0;j<entry.u.list->num;++j)
                    if (std::strcmp(key,entry.u.list->keys[j])==0 && entry.u.list->values[j].format==MPV_FORMAT_STRING)
                        result.append(QString::fromUtf8(entry.u.list->values[j].u.string));
        }
    mpv_free_node_contents(&n); result.removeDuplicates(); result.sort(); return result;
}
}
int writeRuntimeReport(const QString &path) {
    auto *mpv=mpv_create();
    if (!mpv) return 2;
    mpv_set_option_string(mpv,"config","no"); mpv_set_option_string(mpv,"load-scripts","no");
    if (mpv_initialize(mpv)<0) { mpv_terminate_destroy(mpv); return 2; }
    const auto codecs=entries(mpv,"decoder-list","codec"), demux=entries(mpv,"demuxer-lavf-list");
    QStringList missing;
    const auto images=Playlist::imageTypes();
    for (const char *ext:{"jpg","jpeg","png","webp","gif","bmp","tif","tiff","ico","svg"})
        if (!images.contains(ext)) missing.append(ext);
    for (const char *codec:{"h264","hevc","vp8","vp9","av1","mpeg2video","mpeg4"})
        if (!codecs.contains(codec)) missing.append(codec);
    for (const char *format:{"mov","matroska","avi","mpeg","flv","asf","mpegts"})
        if (!demux.contains(format)) missing.append(format);
    QJsonObject report{{"qt",qVersion()},{"mpv",value(mpv,"mpv-version")},{"ffmpeg",value(mpv,"ffmpeg-version")},
        {"images",QJsonArray::fromStringList(images)},{"videos",QJsonArray::fromStringList(Playlist::videoTypes())},
        {"decoders",QJsonArray::fromStringList(codecs)},{"demuxers",QJsonArray::fromStringList(demux)},
        {"missing",QJsonArray::fromStringList(missing)}};
    mpv_terminate_destroy(mpv);
    QSaveFile out(path); const auto bytes=QJsonDocument(report).toJson();
    if (!out.open(QIODevice::WriteOnly) || out.write(bytes)!=bytes.size() || !out.commit()) return 3;
    return missing.isEmpty()?0:4;
}
