#include "McotpMethods.h"
#include "DBusServer.h"
#include "Serialization.h"

#include "generated/mcotp.h"



gboolean on_handle_next_song(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->next_song();
    music_player_complete_next_song(skeleton, invocation);
    return true;
}

gboolean on_handle_play_pause(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->toggle_play_pause();
    music_player_complete_toggle_play_pause(skeleton, invocation);
    return true;
}

gboolean on_handle_restart_current(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->restart_current_song();
    music_player_complete_restart_current_song(skeleton, invocation);
    return true;
}

gboolean on_handle_restart_selection(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->restart_selection();
    music_player_complete_restart_selection(skeleton, invocation);
    return true;
}

gboolean on_handle_toggle_strategy(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->toggle_selection_strategy();
    music_player_complete_toggle_selection_strategy(skeleton, invocation);
    return true;
}

gboolean on_handle_toggle_band(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->toggle_band_lock();
    music_player_complete_toggle_band_lock(skeleton, invocation);
    return true;
}

gboolean on_handle_toggle_album(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->toggle_album_lock();
    music_player_complete_toggle_album_lock(skeleton, invocation);
    return true;
}

gboolean on_handle_toggle_song(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->toggle_song_lock();
    music_player_complete_toggle_song_lock(skeleton, invocation);
    return true;
}

gboolean on_handle_toggle_year(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->toggle_year_lock();
    music_player_complete_toggle_year_lock(skeleton, invocation);
    return true;
}

gboolean on_handle_toggle_location(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->toggle_location_lock();
    music_player_complete_toggle_location_lock(skeleton, invocation);
    return true;
}


gboolean on_handle_play_band(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gint64 bandId, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->play_band(bandId);
    music_player_complete_play_band(skeleton, invocation);
    return true;
}

gboolean on_handle_play_album(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gint64 albumId, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->play_album(albumId);
    music_player_complete_play_album(skeleton, invocation);
    return true;
}
gboolean on_handle_play_song(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gint64 songId, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->play_song(songId);
    music_player_complete_play_song(skeleton, invocation);
    return true;
}
gboolean on_handle_play_year(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gint64 yearId, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->play_year(yearId);
    music_player_complete_play_year(skeleton, invocation);
    return true;
}
gboolean on_handle_play_location(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gint64 locationId, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->play_location(locationId);
    music_player_complete_play_location(skeleton, invocation);
    return true;
}


gboolean on_handle_play_shuffle(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->play_full_shuffle();
    music_player_complete_play_full_shuffle(skeleton, invocation);
    return true;
}

gboolean on_handle_play_double_shot(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->enter_double_shot();
    music_player_complete_play_double_shot(skeleton, invocation);
    return true;
}

gboolean on_handle_play_block_party(MusicPlayer* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    impl->audioApi->enter_block_party();
    music_player_complete_play_block_party(skeleton, invocation);
    return true;
}






gboolean on_handle_get_all_bands(Collection* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    collection_complete_get_all_bands(skeleton, invocation, from_pv_list(impl->collection->get_all_bands()));
    return true;
}

gboolean on_handle_get_location_bands(Collection* skeleton, GDBusMethodInvocation* invocation, int locationId, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    collection_complete_get_bands_for_location(skeleton, invocation, from_pv_list(impl->collection->get_bands_for_location(locationId)));
    return true;
}

gboolean on_handle_get_band_loose_songs(Collection* skeleton, GDBusMethodInvocation* invocation, int bandId, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    collection_complete_get_loose_songs_for_band(skeleton, invocation, from_song_info_list(impl->collection->get_loose_songs_for_band(bandId)));
    return true;
}

gboolean on_handle_get_band_albums(Collection* skeleton, GDBusMethodInvocation* invocation, int bandId, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    collection_complete_get_albums_for_band(skeleton, invocation, from_pv_list(impl->collection->get_ordered_albums_for_band(bandId)));
    return true;
}

gboolean on_handle_get_album_songs(Collection* skeleton, GDBusMethodInvocation* invocation, int albumId, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    collection_complete_get_songs_for_album(skeleton, invocation, from_song_info_list(impl->collection->get_ordered_songs_for_album(albumId)));
    return true;
}

gboolean on_handle_get_all_years(Collection* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    collection_complete_get_all_years(skeleton, invocation, from_pv_list(impl->collection->get_all_years()));
    return true;
}

gboolean on_handle_get_root_locations(Collection* skeleton, GDBusMethodInvocation* invocation, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    collection_complete_get_root_locations(skeleton, invocation, from_pv_list(impl->collection->get_root_locations()));
    return true;
}

gboolean on_handle_get_child_locations(Collection* skeleton, GDBusMethodInvocation* invocation, int parentId, gpointer user_data) {
    auto impl = static_cast<DBusServerImpl*>(user_data);
    collection_complete_get_child_locations(skeleton, invocation, from_pv_list(impl->collection->get_child_locations(parentId)));
    return true;
}



void register_mcotp_methods(DBusServerImpl* impl) {
    g_signal_connect(impl->mcotpPlayer, "handle-next-song", G_CALLBACK(on_handle_next_song), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-toggle-play-pause", G_CALLBACK(on_handle_play_pause), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-restart-current-song", G_CALLBACK(on_handle_restart_current), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-restart-selection", G_CALLBACK(on_handle_restart_selection), impl);

    g_signal_connect(impl->mcotpPlayer, "handle-toggle-selection-strategy", G_CALLBACK(on_handle_toggle_strategy), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-toggle-band-lock", G_CALLBACK(on_handle_toggle_band), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-toggle-album-lock", G_CALLBACK(on_handle_toggle_album), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-toggle-song-lock", G_CALLBACK(on_handle_toggle_song), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-toggle-year-lock", G_CALLBACK(on_handle_toggle_year), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-toggle-location-lock", G_CALLBACK(on_handle_toggle_location), impl);

    g_signal_connect(impl->mcotpPlayer, "handle-play-band", G_CALLBACK(on_handle_play_band), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-play-album", G_CALLBACK(on_handle_play_album), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-play-song", G_CALLBACK(on_handle_play_song), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-play-year", G_CALLBACK(on_handle_play_year), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-play-location", G_CALLBACK(on_handle_play_location), impl);

    g_signal_connect(impl->mcotpPlayer, "handle-play-full-shuffle", G_CALLBACK(on_handle_play_shuffle), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-play-double-shot", G_CALLBACK(on_handle_play_double_shot), impl);
    g_signal_connect(impl->mcotpPlayer, "handle-play-block-party", G_CALLBACK(on_handle_play_block_party), impl);


    g_signal_connect(impl->collectionInt, "handle-get-all-bands", G_CALLBACK(on_handle_get_all_bands), impl);
    g_signal_connect(impl->collectionInt, "handle-get-bands-for-location", G_CALLBACK(on_handle_get_location_bands), impl);
    g_signal_connect(impl->collectionInt, "handle-get-loose-songs-for-band", G_CALLBACK(on_handle_get_band_loose_songs), impl);
    g_signal_connect(impl->collectionInt, "handle-get-albums-for-band", G_CALLBACK(on_handle_get_band_albums), impl);
    g_signal_connect(impl->collectionInt, "handle-get-songs-for-album", G_CALLBACK(on_handle_get_album_songs), impl);

    g_signal_connect(impl->collectionInt, "handle-get-all-years", G_CALLBACK(on_handle_get_all_years), impl);

    g_signal_connect(impl->collectionInt, "handle-get-root-locations", G_CALLBACK(on_handle_get_root_locations), impl);
    g_signal_connect(impl->collectionInt, "handle-get-child-locations", G_CALLBACK(on_handle_get_child_locations), impl);

}
