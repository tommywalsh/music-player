#pragma once

#include "generated/mcotp.h"
#include "generated/mpris.h"

#include "audio/audio.h"
#include "collection/collection.h"

#include "glib.h"

struct DBusData {
    GMainLoop* mainLoop;
};

class DBusServerImpl {
    public:
        DBusData busData;
        std::mutex setupTeardownMutex;
        std::shared_ptr<AudioController::API> audioApi;
        std::shared_ptr<MusicCollection> collection;
        MediaPlayer2* mprisBase = nullptr;
        MediaPlayer2Player* mprisPlayer = nullptr;
        MusicPlayer* mcotpPlayer = nullptr;
        Collection* collectionInt = nullptr;
};
