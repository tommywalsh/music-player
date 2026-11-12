#pragma once
#include "audio/audio.h"
#include "collection/collection.h"
#include <memory>

class DBusServerImpl;

class DBusAudioListener: public AudioListener {
    std::shared_ptr<DBusServerImpl> impl;
  public:
    DBusAudioListener(std::shared_ptr<DBusServerImpl> impl): impl(impl) {}
    virtual void on_song_change(const SongInfo& songInfo) override;
    virtual void on_mode_change(ProviderMode mode) override;
    virtual void on_play_state_change(bool isPlaying) override;
};

class DBusServer {
    std::shared_ptr<DBusServerImpl> impl;
    std::shared_ptr<DBusAudioListener> audioListener;
    public:
        DBusServer(std::shared_ptr<AudioController::API> audioApi, std::shared_ptr<MusicCollection> collection);
        ~DBusServer();

        void run_main_loop();

        void request_end_main_loop();
};
