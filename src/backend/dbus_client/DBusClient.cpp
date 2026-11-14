#include "dbus_client.h"

#include "DBusClientImpl.h"
#include "DBusCollection.h"
#include "DBusPlayer.h"

#include "common/dbus_shared/generated/mcotp.h"

#include "glib.h"
#include "gio/gio.h"

#include <mutex>




DBusClient::DBusClient() : impl(std::make_unique<DBusClientImpl>()) {
    impl->collectionApi = std::make_shared<DBusCollection>(nullptr);
    impl->playerApi = std::make_shared<DBusPlayer>(nullptr);
}

DBusClient::~DBusClient() = default;



void connect_to_dbus_server(DBusClientImpl* impl) {
    GError* errorPtr = nullptr;
    auto collection = collection_proxy_new_for_bus_sync(G_BUS_TYPE_SESSION,
                                                        G_DBUS_PROXY_FLAGS_NONE,
                                                        "su.thepeople.mcotp",
                                                        "/su/thepeople/mcotp/Mcotp",
                                                        nullptr,
                                                        &errorPtr);

    auto player = music_player_proxy_new_for_bus_sync(G_BUS_TYPE_SESSION,
                                                      G_DBUS_PROXY_FLAGS_NONE,
                                                      "su.thepeople.mcotp",
                                                      "/su/thepeople/mcotp/Mcotp",
                                                      nullptr,
                                                      &errorPtr);

    if (collection && player) {
        impl->set_apis(collection, player);
    }
}

void on_name_appeared(GDBusConnection* cx, const gchar* name, const gchar* name_owner, gpointer userdata) {
    auto impl = static_cast<DBusClientImpl*>(userdata);
    connect_to_dbus_server(impl);
}

void on_name_vanished(GDBusConnection* cx, const gchar* name, gpointer userdata) {
    auto impl = static_cast<DBusClientImpl*>(userdata);
    impl->set_apis(nullptr, nullptr);
}

void DBusClient::run_main_loop() {
    auto loop = g_main_loop_new(nullptr, false);
    auto watchId = g_bus_watch_name(G_BUS_TYPE_SESSION, "su.thepeople.mcotp", G_BUS_NAME_WATCHER_FLAGS_NONE,
            on_name_appeared, on_name_vanished, impl.get(), nullptr);
    {
        std::lock_guard lock{impl->setupTeardownMutex};
        impl->loop = loop;
        impl->watchId = watchId;
    }
    g_main_loop_run(loop);
    {
        std::lock_guard lock{impl->setupTeardownMutex};
        impl->loop = nullptr;
        impl->dbCollection = nullptr;
        impl->dbPlayer = nullptr;
    }
}

void DBusClient::request_quit_main_loop() {

    GMainLoop* loop = nullptr;
    guint watchId = 0;
    {
        std::lock_guard lock{impl->setupTeardownMutex};
        loop = impl->loop;
        watchId = impl->watchId;
    }
    if (loop) {
        g_bus_unwatch_name(watchId);
        g_main_loop_quit(loop);
    }
}

std::shared_ptr<AudioApi> DBusClient::audio_api() {
    return impl->playerApi;
}
std::shared_ptr<CollectionApi> DBusClient::collection_api() {
    return impl->collectionApi;
}
