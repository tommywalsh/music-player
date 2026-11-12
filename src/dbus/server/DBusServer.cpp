#include "server.h"

#include "DBusServer.h"
#include "McotpMethods.h"
#include "MprisMethods.h"
#include "Serialization.h"

#include "audio/audio.h"
#include "generated/mcotp.h"
#include "generated/mpris.h"

#include "glib.h"
#include "gio/gio.h"

#include <mutex>



DBusServer::DBusServer(std::shared_ptr<AudioController::API> audioApi, std::shared_ptr<MusicCollection> collection):
    impl(std::make_shared<DBusServerImpl>()),
    audioListener(std::make_shared<DBusAudioListener>(impl)) {

        impl->audioApi = audioApi;
        impl->collection = collection;
}

DBusServer::~DBusServer() {
    impl->audioApi->unregister_announcer(audioListener);
}


void on_mcotp_name_acquired(GDBusConnection* cx, const gchar* name, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);

    auto mp = music_player_skeleton_new();
    auto ci = collection_skeleton_new();

    {
        std::lock_guard lock(impl->setupTeardownMutex);
        impl->mcotpPlayer = mp;
        impl->collectionInt = ci;
    }

    register_mcotp_methods(impl);

    auto audioApi = impl->audioApi;
    if (audioApi) {
        auto status = audioApi->get_status();
        music_player_set_current_playback_status(mp, from_playback_status(status.isPlaying));
        music_player_set_current_play_mode(mp, from_playmode(status.providerMode));
        music_player_set_current_song_info(mp, from_song_info(status.currentSong));
    }

    g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(mp), cx, "/su/thepeople/mcotp/Mcotp", nullptr);
    g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(ci), cx, "/su/thepeople/mcotp/Mcotp", nullptr);
}

void on_mpris_name_acquired(GDBusConnection* cx, const gchar* name, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);

    auto mb = media_player2_skeleton_new();
    auto mp = media_player2_player_skeleton_new();

    {
        std::lock_guard lock{impl->setupTeardownMutex};
        impl->mprisBase = mb;
        impl->mprisPlayer = mp;
    }

    register_mpris_methods(impl);

    media_player2_set_can_quit(mb, false);
    media_player2_set_fullscreen(mb, false);
    media_player2_set_can_set_fullscreen(mb, false);
    media_player2_set_can_raise(mb, false);
    media_player2_set_has_track_list(mb, false);
    media_player2_set_identity(mb, "Music Player of The People");
    media_player2_set_desktop_entry(mb, "");
    media_player2_set_supported_mime_types(mb, nullptr);
    media_player2_set_supported_uri_schemes(mb, nullptr);

    media_player2_player_set_loop_status(mp, "None");
    media_player2_player_set_rate(mp, 1.0);
    media_player2_player_set_minimum_rate(mp, 1.0);
    media_player2_player_set_maximum_rate(mp, 1.0);
    media_player2_player_set_volume(mp, 1.0);
    media_player2_player_set_position(mp, 0);
    media_player2_player_set_can_go_next(mp, true);
    media_player2_player_set_can_go_previous(mp, true);
    media_player2_player_set_can_play(mp, true);
    media_player2_player_set_can_pause(mp, true);
    media_player2_player_set_can_seek(mp, false);
    media_player2_player_set_can_control(mp, true);
    media_player2_player_set_metadata(mp, dummy_song_metadata());

    auto audioApi = impl->audioApi;
    if (audioApi) {
        auto status = audioApi->get_status();
        media_player2_player_set_playback_status(mp, status.isPlaying ? "Playing": "Paused");
        media_player2_player_set_shuffle(mp, status.providerMode.strategy == SHUFFLE);
    }

    g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(impl->mprisBase), cx, "/org/mpris/MediaPlayer/Mcotp", nullptr);
    g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(impl->mprisPlayer), cx, "/org/mpris/MediaPlayer/Mcotp", nullptr);

}





void DBusServer::run_main_loop() {
    auto mainLoop = g_main_loop_new(nullptr, false);
    {
        std::lock_guard lock(impl->setupTeardownMutex);
        impl->busData.mainLoop = mainLoop;
    }

    g_bus_own_name(G_BUS_TYPE_SESSION, "su.thepeople.mcotp", G_BUS_NAME_OWNER_FLAGS_NONE,
            nullptr, on_mcotp_name_acquired, nullptr,
            impl.get(), nullptr);

    g_bus_own_name(G_BUS_TYPE_SESSION, "org.mpris.MediaPlayer2.mcotp", G_BUS_NAME_OWNER_FLAGS_NONE,
            nullptr, on_mpris_name_acquired, nullptr,
            impl.get(), nullptr);

    impl->audioApi->register_announcer(audioListener);

    g_main_loop_run(impl->busData.mainLoop);
}

void DBusServer::request_end_main_loop() {
    GMainLoop* mainLoop = nullptr;
    {
        std::lock_guard lock{impl->setupTeardownMutex};
        mainLoop = impl->busData.mainLoop;
    }

    if (mainLoop) {
        g_main_loop_quit(mainLoop);
        {
            std::lock_guard lock{impl->setupTeardownMutex};
            impl->busData.mainLoop = nullptr;
        }
    }
}


void DBusAudioListener::on_song_change(const SongInfo& songInfo) {
    MusicPlayer* player = nullptr;
    {
        std::lock_guard lock(impl->setupTeardownMutex);
        player = impl->mcotpPlayer;
    }

    if (player) {
        music_player_set_current_song_info(player, from_song_info(songInfo));
        music_player_emit_song_change(player, from_song_info(songInfo));
    }
}

void DBusAudioListener::on_mode_change(ProviderMode mode) {
    MusicPlayer* mcotpPlayer = nullptr;
    MediaPlayer2Player* mprisPlayer = nullptr;
    {
        std::lock_guard lock(impl->setupTeardownMutex);
        mcotpPlayer = impl->mcotpPlayer;
        mprisPlayer = impl->mprisPlayer;
    }

    if (mcotpPlayer) {
        music_player_set_current_play_mode(mcotpPlayer, from_playmode(mode));
        music_player_emit_play_mode_change(mcotpPlayer, from_playmode(mode));
    }
    if (mprisPlayer) {
        media_player2_player_set_shuffle(mprisPlayer, mode.strategy == SHUFFLE);
    }

}

void DBusAudioListener::on_play_state_change(bool isPlaying) {
    MusicPlayer* mcotpPlayer = nullptr;
    MediaPlayer2Player* mprisPlayer = nullptr;
    {
        std::lock_guard lock(impl->setupTeardownMutex);
        mcotpPlayer = impl->mcotpPlayer;
        mprisPlayer = impl->mprisPlayer;
    }

    if (mcotpPlayer) {
        music_player_set_current_playback_status(mcotpPlayer, from_playback_status(isPlaying));
        music_player_emit_playback_status_change(mcotpPlayer, from_playback_status(isPlaying));
    }

    if (mprisPlayer) {
        media_player2_player_set_playback_status(mprisPlayer, isPlaying ? "Playing": "Paused");
    }
}
