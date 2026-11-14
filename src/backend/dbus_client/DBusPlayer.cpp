#include "DBusPlayer.h"
#include "Deserialize.h"
#include "common/dbus_shared/generated/mcotp.h"
#include "glib-object.h"


void DBusPlayer::play_band(int bandId) {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_play_band_sync(mp, bandId, nullptr, nullptr);
    }
}

void DBusPlayer::play_album(int albumId) {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_play_album_sync(mp, albumId, nullptr, nullptr);
    }
}

void DBusPlayer::play_song(int songId) {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_play_song_sync(mp, songId, nullptr, nullptr);
    }
}

void DBusPlayer::play_year(int yearId) {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_play_year_sync(mp, yearId, nullptr, nullptr);
    }
}

void DBusPlayer::play_location(int locationId) {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_play_location_sync(mp, locationId, nullptr, nullptr);
    }
}

void DBusPlayer::play_full_shuffle() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_play_full_shuffle_sync(mp, nullptr, nullptr);
    }
}

void DBusPlayer::toggle_band_lock() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_toggle_band_lock_sync(mp, nullptr, nullptr);
    }
}

void DBusPlayer::toggle_album_lock() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_toggle_album_lock_sync(mp, nullptr, nullptr);
    }
}

void DBusPlayer::toggle_song_lock() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_toggle_song_lock_sync(mp, nullptr, nullptr);
    }
}

void DBusPlayer::toggle_year_lock() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_toggle_year_lock_sync(mp, nullptr, nullptr);
    }
}

void DBusPlayer::toggle_location_lock() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_toggle_location_lock_sync(mp, nullptr, nullptr);
    }
}

void DBusPlayer::toggle_selection_strategy() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_toggle_selection_strategy_sync(mp, nullptr, nullptr);
    }
}

void DBusPlayer::enter_double_shot() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_play_double_shot_sync(mp, nullptr, nullptr);
    }
}

void DBusPlayer::enter_block_party() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_play_block_party_sync(mp, nullptr, nullptr);
    }
}

void DBusPlayer::toggle_play_pause() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_toggle_play_pause_sync(mp, nullptr, nullptr);
    }
}

void DBusPlayer::next_song() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_next_song_sync(mp, nullptr, nullptr);
    }
}

void DBusPlayer::restart_current_song() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_restart_current_song_sync(mp, nullptr, nullptr);
    }
}

void DBusPlayer::restart_selection() {
    MusicPlayer* mp = player.load();
    if (mp) {
        music_player_call_restart_selection_sync(mp, nullptr, nullptr);
    }
}

AudioStatus DBusPlayer::get_status() {
    MusicPlayer* mp = player.load();
    if (mp) {
        AudioStatus as;
        as.providerMode = to_playmode(music_player_get_current_play_mode(mp));
        as.isPlaying = to_playback_status(music_player_get_current_playback_status(mp));
        as.currentSong = to_song_info(music_player_get_current_song_info(mp));
        return as;
    }
    return {};
}

void DBusPlayer::announce_play_mode(const PlayMode& newMode) {
    for (auto listener: listeners) {
        listener->on_mode_change(newMode);
    }
}

void DBusPlayer::announce_playback_mode(bool isPlaying) {
    for (auto listener: listeners) {
        listener->on_play_state_change(isPlaying);
    }
}

void DBusPlayer::announce_song(const SongInfo& newSong) {
    for (auto listener: listeners) {
        listener->on_song_change(newSong);
    }
}


void on_play_mode_change(MusicPlayer* player, GVariant* val, gpointer userdata) {
    auto busPlayer = static_cast<DBusPlayer*>(userdata);
    auto playmode = to_playmode(val);
    busPlayer->announce_play_mode(playmode);
}

void on_playback_change(MusicPlayer* player, GVariant* val, gpointer userdata) {
    auto busPlayer = static_cast<DBusPlayer*>(userdata);
    auto playback = to_playback_status(val);
    busPlayer->announce_playback_mode(playback);
}

void on_song_change(MusicPlayer* player, GVariant* val, gpointer userdata) {
    auto busPlayer = static_cast<DBusPlayer*>(userdata);
    auto songInfo = to_song_info(val);
    busPlayer->announce_song(songInfo);
}


void DBusPlayer::set_player(MusicPlayer* player) {
    this->player = player;
    if (player) {
        g_signal_connect(player, "play-mode-change", G_CALLBACK(on_play_mode_change), this);
        g_signal_connect(player, "playback-status-change", G_CALLBACK(on_playback_change), this);
        g_signal_connect(player, "song-change", G_CALLBACK(on_song_change), this);

        auto status = get_status();
        announce_play_mode(status.providerMode);
        announce_playback_mode(status.isPlaying);
        announce_song(status.currentSong);
    }
}


void DBusPlayer::register_announcer(std::shared_ptr<AudioListener> announcer) {
    listeners.insert(announcer);
}

void DBusPlayer::unregister_announcer(std::shared_ptr<AudioListener> announcer) {
    listeners.erase(announcer);
}
