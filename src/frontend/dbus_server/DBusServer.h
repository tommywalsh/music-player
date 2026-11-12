#pragma once

#include "generated/mcotp.h"
#include "generated/mpris.h"

#include "backend/backend.h"

#include "glib.h"

struct DBusData {
    GMainLoop* mainLoop;
};

class DBusServerImpl {
    public:
        DBusData busData;
        std::mutex setupTeardownMutex;
        std::shared_ptr<AudioApi> audioApi;
        std::shared_ptr<CollectionApi> collection;
        MediaPlayer2* mprisBase = nullptr;
        MediaPlayer2Player* mprisPlayer = nullptr;
        MusicPlayer* mcotpPlayer = nullptr;
        Collection* collectionInt = nullptr;
};
