#include "MprisMethods.h"
#include "generated/mpris.h"

gboolean on_handle_raise(MediaPlayer2* mprisBase, GDBusMethodInvocation* invocation, gpointer user_data) {
    // do nothing
    media_player2_complete_raise(mprisBase, invocation);
    return true;
}

gboolean on_handle_quit(MediaPlayer2* mprisBase, GDBusMethodInvocation* invocation, gpointer user_data) {
    // do nothing
    media_player2_complete_quit(mprisBase, invocation);
    return true;
}

gboolean on_handle_next(MediaPlayer2Player* player, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->next_song();
    media_player2_player_complete_next(player, invocation);
    return true;
}

gboolean on_handle_previous(MediaPlayer2Player* player, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->restart_current_song();
    media_player2_player_complete_previous(player, invocation);
    return true;
}

gboolean on_handle_pause(MediaPlayer2Player* player, GDBusMethodInvocation* invocation, gpointer user_data) {
    // do nothing
    media_player2_player_complete_next(player, invocation);
    return true;
}

gboolean on_handle_play_pause(MediaPlayer2Player* player, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->toggle_play_pause();
    media_player2_player_complete_play_pause(player, invocation);
    return true;
}

gboolean on_handle_stop(MediaPlayer2Player* player, GDBusMethodInvocation* invocation, gpointer user_data) {
    // do nothing
    media_player2_player_complete_stop(player, invocation);
    return true;
}

gboolean on_handle_play(MediaPlayer2Player* player, GDBusMethodInvocation* invocation, gpointer user_data) {
    // do nothing
    media_player2_player_complete_play(player, invocation);
    return true;
}

gboolean on_handle_seek(MediaPlayer2Player* player, GDBusMethodInvocation* invocation, gint64 offset, gpointer user_data) {
    // do nothing
    media_player2_player_complete_seek(player, invocation);
    return true;
}

gboolean on_handle_set_position(MediaPlayer2Player* player, GDBusMethodInvocation* invocation, const gchar* trackId, gint64 position, gpointer user_data) {
    // do nothing
    media_player2_player_complete_set_position(player, invocation);
    return true;
}

gboolean on_handle_open_uri(MediaPlayer2Player* player, GDBusMethodInvocation* invocation, gint64 offset, const gchar* uri, gpointer user_data) {
    // do nothing
    media_player2_player_complete_open_uri(player, invocation);
    return true;
}



void register_mpris_methods(DBusServerImpl* impl) {
    g_signal_connect(impl->mprisBase, "handle-raise", G_CALLBACK(on_handle_raise), impl);
    g_signal_connect(impl->mprisBase, "handle-quit", G_CALLBACK(on_handle_quit), impl);

    g_signal_connect(impl->mprisPlayer, "handle-next", G_CALLBACK(on_handle_next), impl);
    g_signal_connect(impl->mprisPlayer, "handle-previous", G_CALLBACK(on_handle_previous), impl);
    g_signal_connect(impl->mprisPlayer, "handle-pause", G_CALLBACK(on_handle_pause), impl);
    g_signal_connect(impl->mprisPlayer, "handle-play-pause", G_CALLBACK(on_handle_play_pause), impl);
    g_signal_connect(impl->mprisPlayer, "handle-stop", G_CALLBACK(on_handle_stop), impl);
    g_signal_connect(impl->mprisPlayer, "handle-play", G_CALLBACK(on_handle_play), impl);
    g_signal_connect(impl->mprisPlayer, "handle-seek", G_CALLBACK(on_handle_seek), impl);
    g_signal_connect(impl->mprisPlayer, "handle-set-position", G_CALLBACK(on_handle_set_position), impl);
    g_signal_connect(impl->mprisPlayer, "handle-open-uri", G_CALLBACK(on_handle_open_uri), impl);

}
