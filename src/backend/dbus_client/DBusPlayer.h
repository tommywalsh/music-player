#pragma once

#include "backend/backend.h"
#include "common/dbus_shared/generated/mcotp.h"

#include <atomic>
#include <set>

class DBusPlayer: public AudioApi {
        std::atomic<MusicPlayer*> player;
        std::set<std::shared_ptr<AudioListener>> listeners;

    public:
        DBusPlayer(MusicPlayer* player): player(player) {}
        void set_player(MusicPlayer* player);

        void play_band(int bandId) override;
        void play_album(int albumId) override;
        void play_song(int songId) override;
        void play_year(int yearId) override;
        void play_location(int locationId) override;
        void play_full_shuffle() override;

        void toggle_band_lock() override;
        void toggle_album_lock() override;
        void toggle_song_lock() override;
        void toggle_year_lock() override;
        void toggle_location_lock() override;

        void toggle_selection_strategy() override;

        void enter_double_shot() override;
        void enter_block_party() override;

        void toggle_play_pause() override;
        void next_song() override;
        void restart_current_song() override;
        void restart_selection() override;

        AudioStatus get_status() override;

        void announce_play_mode(const PlayMode& newMode);
        void announce_playback_mode(bool isPlaying);
        void announce_song(const SongInfo& newSong);

        void register_announcer(std::shared_ptr<AudioListener> announcer) override;
        void unregister_announcer(std::shared_ptr<AudioListener> announcer) override;

};
