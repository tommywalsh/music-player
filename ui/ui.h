#pragma once

#include <experimental/propagate_const>
#include <memory>

#include "audio/audio.h"

class UIController {
    private:
        struct Impl;
        std::experimental::propagate_const<std::unique_ptr<Impl>> impl;

    public:
        class API : public AudioListener {
            public:
                void on_song_change(const SongInfo& songInfo);
                void on_mode_change(std::string modeInfo);
                void on_play_state_change(bool isPlaying);
        };

        UIController(std::shared_ptr<AudioController::API> audioApi);
        ~UIController();
        void main_loop();
        void end_main_loop();

        std::shared_ptr<API> get_api();
};
