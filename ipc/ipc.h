#pragma once

#include "audio/audio.h"

#include <experimental/propagate_const>
#include <memory>



class IPCControllerImpl;
class IPCController {
    private:

    private:
        std::experimental::propagate_const<std::unique_ptr<IPCControllerImpl>> impl;

    public:
        // API that may be safely called from other threads
        class API : public AudioListener {
            public:
                virtual void end_main_loop() = 0;

                virtual void on_song_change(const SongInfo& songInfo) = 0;
                virtual void on_mode_change(std::string modeInfo) = 0;
                virtual void on_play_state_change(bool isPlaying) = 0;
        };

        // Object which can be used to access that threadsafe API
        std::shared_ptr<API> get_api();


        IPCController(std::shared_ptr<AudioController::API> audioApi);
        ~IPCController();

        // This function should be run on its own thread
        void main_loop();
};
