#include "MpvSurface.h"
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QQuickOpenGLUtils>
#include <mpv/render_gl.h>

namespace {
void *resolve(void *,const char *name) {
    return reinterpret_cast<void *>(QOpenGLContext::currentContext()->getProcAddress(name));
}
class VideoRenderer final : public QQuickFramebufferObject::Renderer {
public:
    ~VideoRenderer() override {
        if (!context) return;
        mpv_render_context_set_update_callback(context,nullptr,nullptr);
        mpv_render_context_free(context);
        QMetaObject::invokeMethod(owner,[o=owner,id=acknowledged]{o->renderReady(id,false);},Qt::QueuedConnection);
    }
    void synchronize(QQuickFramebufferObject *item) override {
        // Qt blocks the GUI thread here. Session owns the client until scene graph teardown completes.
        owner=static_cast<MpvSurface *>(item)->source();
        handle=owner?owner->handle():nullptr;
        epoch=owner?owner->renderEpoch():0;
    }
    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override {
        QOpenGLFramebufferObjectFormat format;
        format.setInternalTextureFormat(GL_RGBA8);
        return new QOpenGLFramebufferObject(size,format);
    }
    void render() override {
        if (!handle || !epoch) return;
        // Qt has entered external commands, reset GL state, and bound its framebuffer on this thread.
        if (!context && failedEpoch!=epoch) {
            mpv_opengl_init_params gl{resolve,nullptr};
            mpv_render_param init[]={{MPV_RENDER_PARAM_API_TYPE,const_cast<char *>(MPV_RENDER_API_TYPE_OPENGL)},
                {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS,&gl},{MPV_RENDER_PARAM_INVALID,nullptr}};
            const int rc=mpv_render_context_create(&context,handle,init);
            if (rc<0) fail(QString("OpenGL video initialization: ")+mpv_error_string(rc));
            else mpv_render_context_set_update_callback(context,[](void *o){static_cast<MpvController *>(o)->requestFrame();},owner);
        }
        if (context && failedEpoch!=epoch) {
            if (acknowledged!=epoch) {
                acknowledged=epoch;
                QMetaObject::invokeMethod(owner,[o=owner,id=epoch]{o->renderReady(id,true);},Qt::QueuedConnection);
            }
            mpv_render_context_update(context);
            auto *fbo=framebufferObject();
            mpv_opengl_fbo destination{int(fbo->handle()),fbo->width(),fbo->height(),GL_RGBA8};
            int flip=0,block=0;
            mpv_render_param frame[]={{MPV_RENDER_PARAM_OPENGL_FBO,&destination},{MPV_RENDER_PARAM_FLIP_Y,&flip},
                {MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME,&block},{MPV_RENDER_PARAM_INVALID,nullptr}};
            const int rc=mpv_render_context_render(context,frame);
            if (rc<0) fail(QString("Video rendering failed: ")+mpv_error_string(rc));
        }
        QQuickOpenGLUtils::resetOpenGLState();
    }
private:
    void fail(QString message) {
        failedEpoch=epoch;
        QMetaObject::invokeMethod(owner,[o=owner,id=epoch,message]{o->renderFailed(id,message);},Qt::QueuedConnection);
    }
    MpvController *owner=nullptr;
    mpv_handle *handle=nullptr;
    mpv_render_context *context=nullptr;
    quint64 epoch=0,acknowledged=0,failedEpoch=0;
};
}
MpvSurface::MpvSurface(QQuickItem *parent) : QQuickFramebufferObject(parent) {}
void MpvSurface::setSource(MpvController *source) {
    if (m_source==source) return;
    if (m_source) disconnect(m_source,nullptr,this,nullptr);
    m_source=source;
    if (source) connect(source,&MpvController::frameRequested,this,&QQuickFramebufferObject::update);
    emit sourceChanged(); update();
}
QQuickFramebufferObject::Renderer *MpvSurface::createRenderer() const { return new VideoRenderer; }
