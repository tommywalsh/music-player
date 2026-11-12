#pragma once

#include <memory>

#include "backend/backend.h"


class UIController: public Component {
    private:
        struct Impl;
        std::unique_ptr<Impl> impl;

    public:
        class API : public AudioListener {
            public:
                void on_song_change(const SongInfo& songInfo);
                void on_mode_change(PlayMode mode);
                void on_play_state_change(bool isPlaying);
        };

        UIController(std::shared_ptr<AudioApi> audioApi, std::shared_ptr<CollectionApi> collection);
        ~UIController();

        void run_main_loop() override;
        void request_quit_main_loop() override;

        std::shared_ptr<API> get_api();
};
