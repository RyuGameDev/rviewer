#pragma once
#include "core/MediaController.h"
#include "core/Playlist.h"
#include "core/Settings.h"
#include "renderer/ImageLoader.h"
#include "renderer/MpvController.h"
#include "window/ViewerWindow.h"
#include <memory>

void configureGraphics();
void configureApplication();

class Session {
public:
    explicit Session(const QString &historyDirectory = {});
    ~Session();
    bool show();
    Settings settings;
    Playlist playlist;
    ImageLoader images;
    MpvController player;
    std::unique_ptr<ViewerWindow> window;
    History history;
    MediaController media;
};
