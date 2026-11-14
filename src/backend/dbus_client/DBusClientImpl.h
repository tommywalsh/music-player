#pragma once

#include "DBusCollection.h"
#include "DBusPlayer.h"
#include "common/dbus_shared/generated/mcotp.h"

#include "glib.h"


#include <mutex>

class DBusClientImpl {
    private:
        GMainLoop* loop = nullptr;
        guint watchId = 0;
        Collection* dbCollection = nullptr;
        MusicPlayer* dbPlayer = nullptr;
        std::mutex setupTeardownMutex;
        std::shared_ptr<DBusCollection> collectionApi;
        std::shared_ptr<DBusPlayer> playerApi;
    public:
        Collection* get_collection() {
            std::lock_guard lock{setupTeardownMutex};
            return dbCollection;
        }

        MusicPlayer* get_player() {
            std::lock_guard lock{setupTeardownMutex};
            return dbPlayer;
        }

        void set_apis(Collection* collection, MusicPlayer* player) {
            {
                std::lock_guard lock{setupTeardownMutex};
                dbCollection = collection;
                dbPlayer = player;
            }
            collectionApi->set_collection(collection);
            playerApi->set_player(player);
        }

        friend class DBusClient;
};
